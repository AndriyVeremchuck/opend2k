#include "render/sandworm_2d.hpp"

#include "render/art_pack.hpp"
#include "render/effects.hpp"
#include "render/map_renderer.hpp"
#include "render/machinery_sheet.hpp"
#include "render/side_colour.hpp"
#include "render/sprites.hpp"

#include <algorithm>
#include <cmath>
#include <cstring>

namespace d2k::render {
namespace {
namespace sw = render3d::sandworm;
using render3d::Vec3;
using Batch = std::vector<SDL_Vertex>;
constexpr float kRad = 0.017453293f;

float sat(float v) { return std::clamp(v, 0.f, 1.f); }

struct View {
    float x, y, zoom;
    SDL_FPoint point(float u, float v) const { return {x + u * zoom, y + v * zoom}; }
    SDL_FRect rect(float u, float v, float w, float h) const { return {x + u * zoom, y + v * zoom, w * zoom, h * zoom}; }
};

void flush(SDL_Renderer* r, SDL_Texture* texture, Batch& batch, SDL_BlendMode mode = SDL_BLENDMODE_BLEND) {
    if (texture && !batch.empty()) {
        SDL_BlendMode save = SDL_BLENDMODE_BLEND;
        SDL_GetTextureBlendMode(texture, &save);
        if (save != mode) SDL_SetTextureBlendMode(texture, mode);
        SDL_RenderGeometry(r, texture, batch.data(), int(batch.size()), nullptr, 0);
        if (save != mode) SDL_SetTextureBlendMode(texture, save);
    }
    batch.clear();
}

void quad(Batch& batch, const View& view, Vec3 p, float w, float h, float angle, SDL_FColor c,
          Effects::Tex texture, int cloud = -1) {
    if (c.a < 0.003f) return;
    float u0, v0, u1, v1;
    if (cloud < 0) {
        Effects::texRect(texture, u0, v0, u1, v1);
    } else {
        const float pad = 0.5f / sw::kCloudSide;
        u0 = (cloud + pad) / sw::kCloudCount;
        u1 = (cloud + 1 - pad) / sw::kCloudCount;
        v0 = pad;
        v1 = 1 - pad;
    }
    const float co = std::cos(angle) * 0.5f, si = std::sin(angle) * 0.5f;
    const auto vertex = [&](float dx, float dy, float u, float v) {
        return SDL_Vertex{view.point(p.x + dx * co - dy * si, p.y + dx * si + dy * co), c, {u, v}};
    };
    const auto a = vertex(-w, -h, u0, v0), b = vertex(w, -h, u1, v0);
    const auto d = vertex(-w, h, u0, v1), e = vertex(w, h, u1, v1);
    batch.insert(batch.end(), {a, b, e, a, e, d});
}

// The raised vehicle has left the normal ground-light pass. Its lamps,
// beams and the pool on the far lip must all follow the same tumbling pose.
void lamp(Batch& rays, Batch& beams, const View& view, const BreachRaster& raster,
          Vec3 p, Vec3 dir, float size, float power, bool head) {
    if (raster.depthAt(p.x, p.y) > p.z + 0.75f) return;
    const SDL_FColor tint{1, head ? .9f : .07f, head ? .68f : .02f, power};
    const float halo = (head ? 14.f : 7.f) * std::clamp(size, .6f, 1.6f);
    quad(rays, view, p, halo, halo, 0, tint, Effects::kGlow);
    quad(rays, view, p, 4.f, 4.f, 0, tint, Effects::kGlow);
    if (!head) return;
    const float projected = std::hypot(dir.x, dir.y);
    if (projected < .05f) return;
    // The projected direction already contains foreshortening. Preserve
    // it along the beam and widen it in the perpendicular direction.
    const Vec3 right{-dir.y / projected, dir.x / projected, 0};
    // Once airborne only a short shaft scatters in the sand suspended
    // around the mouth. The long, bright ground cone falls away below it.
    const float lift = sat((p.z - p.y - 11.f) / 39.f);
    const float reach = 121.f - 81.f * lift;
    const float hit = raster.beamLength(p, dir, reach);
    if (hit < 1.f) return;
    const auto vertex = [&](float t, float side) {
        const float d = hit * t;
        const auto q = p + dir * d + right * (side * (1.3f + (.44f - .18f * lift) * d));
        const float a = power * (.85f - .54f * lift) * (1 - d / reach) *
                        (1 - t * t * .6f) * sat(projected * 2);
        return SDL_Vertex{view.point(q.x, q.y), {1.f, .88f, .68f, a}, {d / reach, .5f + side * .5f}};
    };
    auto l = vertex(0, -1), r = vertex(0, 1);
    for (int k = 1; k <= 6; ++k) {
        const auto a = vertex(k / 6.f, -1), b = vertex(k / 6.f, 1);
        beams.insert(beams.end(), {l, r, a, r, b, a});
        l = a;
        r = b;
    }
    const float pool = 12.f + .39f * hit;
    quad(rays, view, p + dir * hit, pool, pool, 0,
         {1, .72f, .42f, power * .46f * (1 - hit / reach)}, Effects::kGlow);
}

// An animated vehicle keeps its own pitch, roll, crush and live lamp
// anchors. Only the body half of this premultiplied sheet is airborne.
void carriedModel(SDL_Renderer* renderer, const game::World& world, const View& view, Vec3 p,
                  const MachinerySheet& sheet, const MachinerySheet::Slot& slot, float power,
                  const EffectAnchors* anchors, const game::WormMeal& meal, int index,
                  const BreachRaster& raster, Batch& rays, Batch& beams) {
    const auto xy = sheet.source(slot.tile, false);
    const SDL_FRect src{float(xy.x), float(xy.y), float(sheet.pitch), float(sheet.pitch)};
    const auto dst = view.rect(p.x - sheet.cellSpan * .5f, p.y - sheet.cellSpan * .5f, sheet.cellSpan, sheet.cellSpan);
    SDL_SetTextureColorModFloat(sheet.texture, slot.alpha, slot.alpha, slot.alpha);
    SDL_SetTextureAlphaModFloat(sheet.texture, slot.alpha);
    SDL_RenderTexture(renderer, sheet.texture, &src, &dst);
    SDL_SetTextureAlphaMod(sheet.texture, 255);
    SDL_SetTextureColorMod(sheet.texture, 255, 255, 255);
    if (!anchors || power <= 0.001f) return;
    std::vector<EffectAnchor> points;
    for (bool head : {true, false}) {
        if (!anchors->unitAnchors(world, MachinerySheet::kPrey, index, head ? "fx_light_head" : "fx_light_tail", points)) continue;
        for (const auto& a : points) {
            const Vec3 v{a.x - meal.x, a.y - meal.y - a.z, a.y - meal.y + a.z};
            const Vec3 dir{a.fx, a.fy - a.fz, a.fy + a.fz};
            lamp(rays, beams, view, raster, v, dir, a.size, power, head);
        }
    }
}

// The carried frame is the house-coloured vehicle (including its own turret) or
// infantry in the player's art pack. Use a single pivot, so the layers cannot
// drift apart under the fall, and the original ground anchor on the first frame.
void victim(SDL_Renderer* r, const View& view, const game::World& w, const formats::Templates& t,
            const sw::Strike& strike, const sw::Pose& pose, Vec3 at, float height, float scale,
            SpriteCache& sprites, float lamps, const BreachRaster& raster, Batch& rays, Batch& beams) {
    const auto& u = strike.meal.victim;
    const auto& tp = w.unitTemplate(u);
    if (tp.unitArt < 0 || tp.unitArt >= formats::kMaxUnitArt) return;
    const int colour = sideColour(w, u.side);
    const float turn = sat((pose.age - 0.60f) * 2.45f);
    const float bank = -strike.dir.x * (0.25f * pose.lift + (0.74f + pose.twist) * turn * turn + 1.15f * pose.swallow);
    const float shrink = (1 - 0.31f * pose.crush) * (1 - 0.57f * pose.swallow);
    const float sx = scale * shrink, sy = sx * (1 - 0.21f * turn - 0.24f * pose.crush);
    const float half = (u.flags & game::unit_flags::kCloaked) || u.stealthTimer ? 0.5f : 1;
    const float opacity = half * (1 - pose.swallow);
    const auto centre = view.point(at.x, at.y);
    const auto* pack = sprites.artPack();
    const float foot = tp.isInfantry ? MapRenderer::kInfantryFootY * (1 - scale) : 0;
    auto layer = [&](int frame) {
        if (pack && !tp.isInfantry) frame = pack->vehicleFrame(frame, w.sides()[u.side].house, t.bin.unitNames[u.type]);
        const auto* sp = sprites.get(frame, colour);
        if (!sp) return;
        auto* tex = sp->level(view.zoom * sx).texture;
        if (!tex) return;
        const SDL_FPoint anchor{float(sp->frame->x) * sx * view.zoom,
                               (float(sp->frame->y) * sy - foot - height * 0.707107f * shrink) * view.zoom};
        const SDL_FRect rect{centre.x - anchor.x, centre.y - anchor.y,
                             sp->drawW * view.zoom * sx, sp->drawH * view.zoom * sy};
        SDL_SetTextureAlphaModFloat(tex, opacity);
        SDL_RenderTextureRotated(r, tex, nullptr, &rect, bank / kRad, &anchor, SDL_FLIP_NONE);
        SDL_SetTextureAlphaMod(tex, 255);
    };
    const int direction = u.animType > 8 ? u.animType - 9 : tp.directionFrames[u.facing & 31];
    layer(t.unitArtFirstFrame[tp.unitArt] + u.animFrame * t.bin.unitArtDirectionFrames[tp.unitArt] + direction);
    if (tp.barrelArt >= 0 && tp.barrelArt < formats::kMaxUnitArt)
        layer(t.unitArtFirstFrame[tp.barrelArt] + tp.directionFrames[u.facingTurret & 31]);
    const float power = tp.isInfantry ? 0 : lamps * pose.lampPower(u);
    if (power < 0.001f) return;
    const float yaw = (u.facing & 31) * 11.25f * kRad;
    const float sn = std::sin(yaw), cs = std::cos(yaw);
    const float nose = tp.specialBehavior == game::behaviour::kHarvester ? 14.f : 10.f;
    for (float side : {-1.f, 1.f}) {
        const float x = (sn + side * cs * 0.43f) * nose * sx;
        const float y = (-cs + side * sn * 0.43f) * nose * sy * 0.707107f;
        const auto pos = at + Vec3{x * std::cos(bank) - y * std::sin(bank), y * std::cos(bank) + x * std::sin(bank), 0};
        const Vec3 dir{sn * std::cos(bank) + cs * std::sin(bank) * .707107f,
                       sn * std::sin(bank) - cs * std::cos(bank) * .707107f, -cs * .707107f};
        lamp(rays, beams, view, raster, pos, dir, 1, power, true);
    }
}

}  // namespace

Sandworm2D::~Sandworm2D() {
    if (body_) SDL_DestroyTexture(body_);
    if (plume_) SDL_DestroyTexture(plume_);
}

void Sandworm2D::update(const game::World& world, int side, bool shroud, bool enabled, bool jaws, float dt, bool worms) {
    shroud_ = shroud;
    jaws_ = jaws;
    const bool show = enabled && !unavailable_;
    sequence_.update(world, side, show, shroud, {1, 0, 0}, dt);
    if (!show || (!worms && sequence_.active().empty())) return;
    BreachRaster::warm();
    if (!plume_) {
        auto pixels = sw::makePlume();
        // Keep the density, temper the very fine relief without the 3D
        // lighting pass. High-frequency highlights flicker on small plumes.
        for (auto& pixel : pixels) {
            const unsigned v = (pixel & 255) * 55 / 100 + 114;
            pixel = (pixel & 0xff000000u) | (v * 0x10101u);
        }
        const int row = sw::kCloudSide * sw::kCloudCount;
        plume_ = SDL_CreateTexture(r_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, row, sw::kCloudSide);
        if (plume_) {
            SDL_SetTextureScaleMode(plume_, SDL_SCALEMODE_LINEAR);
            SDL_SetTextureBlendMode(plume_, SDL_BLENDMODE_BLEND);
            SDL_UpdateTexture(plume_, nullptr, pixels.data(), row * 4);
        }
    }
}

// One streaming upload. Directly below the body is a small second tile
// containing only the parts of the lip in front of this victim.
bool Sandworm2D::upload(float x, float y, float z, SDL_FRect& cover) {
    const int w = raster_.w(), h = raster_.h();
    if (w == 0) return false;
    const float s = raster_.scale();
    const int left = raster_.left(), top = raster_.top();
    const int x0 = std::clamp(int((x - 34) * s) - left, 0, w);
    const int y0 = std::clamp(int((y - 34) * s) - top, 0, h);
    const int cw = std::max(0, std::min(int((x + 34) * s) - left, w) - x0);
    const int ch = cw && z < 1000 ? std::max(0, std::min(int((y + 34) * s) - top, h) - y0) : 0;
    const int total = h + (ch ? 1 + ch : 0);
    if (!body_ || width_ < w || height_ < total) {
        if (body_) SDL_DestroyTexture(body_);
        width_ = (std::max(width_, w) + 127) & ~127;
        height_ = (std::max(height_, total) + 127) & ~127;
        body_ = SDL_CreateTexture(r_, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STREAMING, width_, height_);
        if (!body_) return false;
        SDL_SetTextureBlendMode(body_, SDL_BLENDMODE_BLEND);
        SDL_SetTextureScaleMode(body_, SDL_SCALEMODE_LINEAR);
    }
    const SDL_Rect region{0, 0, w, total};
    void* dst;
    int pitch;
    if (!SDL_LockTexture(body_, &region, &dst, &pitch)) return false;
    const auto& pixels = raster_.pixels();
    auto* out = static_cast<std::uint8_t*>(dst);
    for (int j = 0; j < h; ++j)
        std::memcpy(out + j * pitch, &pixels[j * w], w * 4);
    // A clear row separates the two images under bilinear filtering.
    if (ch) std::memset(out + h * pitch, 0, w * 4);
    const auto depths = raster_.depth();
    for (int j = 0; j < ch; ++j) {
        auto* line = reinterpret_cast<std::uint32_t*>(out + (h + 1 + j) * pitch);
        const float v = (top + y0 + j + 0.5f) / s;
        const float depth = z + (v - y) * 0.39f;
        const int row = (y0 + j) * w + x0;
        for (int i = 0; i < cw; ++i)
            line[i] = depths[row + i] > depth ? pixels[row + i] : 0;
        std::fill(line + cw, line + w, 0);
    }
    SDL_UnlockTexture(body_);
    cover = {float(x0), float(y0), float(cw), float(ch)};
    return true;
}

namespace {
void flashes(Batch& batch, const View& view, const BreachRaster& raster, const sw::Spray& spray) {
    float u0, v0, u1, v1;
    Effects::texRect(Effects::kFilament, u0, v0, u1, v1);
    const auto at = [](const wormsign::Point& v) { return BreachRaster::project({v.x, v.z, v.y}); };
    for (const auto& channel : spray.arcs) {
        auto project = [&](const wormsign::Point& v, int) {
            const auto p = at(v);
            return wormsign::Projected{p.x * view.zoom, p.y * view.zoom, view.zoom};
        };
        auto segment = [&](int j, wormsign::Offset l, wormsign::Offset r) {
            const auto& a = channel.p[j];
            const auto& b = channel.p[j + 1];
            const auto p = at(a), q = at(b);
            const auto mid = (p + q) * 0.5f;
            if (raster.depthAt(mid.x, mid.y) > mid.z + 1.8f) return;
            const SDL_FColor left{1, 1, 1, a.light}, right{1, 1, 1, b.light};
            const float m = (v0 + v1) / 2;
            const SDL_Vertex a0{view.point(p.x - l.x, p.y - l.y), left, {u0, v0}};
            const SDL_Vertex b0{view.point(q.x - r.x, q.y - r.y), right, {u1, v0}};
            const SDL_Vertex aa{view.point(p.x, p.y), left, {u0, m}};
            const SDL_Vertex bb{view.point(q.x, q.y), right, {u1, m}};
            const SDL_Vertex a1{view.point(p.x + l.x, p.y + l.y), left, {u0, v1}};
            const SDL_Vertex b1{view.point(q.x + r.x, q.y + r.y), right, {u1, v1}};
            batch.insert(batch.end(), {a0, b0, bb, a0, bb, aa, aa, bb, b1, aa, b1, a1});
        };
        wormsign::ribbon(channel, project, segment);
    }
}
}  // namespace

void Sandworm2D::draw(const game::World& w, const formats::Templates& t, const Camera& cam, int width, int height,
                      SpriteCache& sprites, const Effects& fx, const float light[3], float lamps, float infantryScale,
                      const MachinerySheet* machinery, const EffectAnchors* anchors) {
    rays_.clear();
    beams_.clear();
    auto* atlas = fx.atlasTexture();
    const float z = cam.zoom;
    const Vec3 sun{light[0], light[1], light[2]};
    const bool crowded = sequence_.active().size() > 2;
    const int level = z <= 0.87f ? 2 : z <= 1.75f || fx.detail() < 0.7f || crowded ? 1 : 0;
    int index = -1;
    for (const auto& strike : sequence_.active()) {
        ++index;
        const auto& meal = strike.meal;
        const float age = strike.age;
        if (age >= sw::kDuration) continue;
        const View view{meal.x * z - std::round(cam.x * z), meal.y * z - std::round(cam.y * z), z};
        const float margin = 246 * z;
        if (view.x < -margin || view.x > width + margin || view.y < -margin || view.y > height + margin) continue;
        const auto& u = meal.victim;
        const bool foot = w.unitTemplate(u).isInfantry;
        const auto pose = sw::pose(strike, age);
        const bool carried = pose.caught && !fxHideUnits();
        const float half = foot ? infantryScale * 4 : 6;
        const Vec3 from{u.posX / 65536.f - meal.x, 0, (u.posY / 65536.f - meal.y) * 1.41421356f};
        const auto* tile = carried && machinery ? machinery->find(MachinerySheet::kPrey, index) : nullptr;
        const auto prey = tile ? BreachRaster::project({tile->x - meal.x, tile->lift, tile->ground - meal.y})
                               : BreachRaster::project(pose.carry(from, half));
        mesh_.clear();
        if (age > 0) mesh_.rupture(strike, age, {});
        if (age >= 0 && age < 3.05f) mesh_.breach(pose, {}, level, jaws_);
        if (strike.visibleVictim && !foot && age > 1 && age < 1.8f && !fxHideUnits()) {
            const int house = std::clamp(sideColour(w, u.side), 0, formats::kColourRows - 1);
            const auto c = sprites.colours()[house][8];
            const Vec3 paint{float(c & 255) / 255, float((c >> 8) & 255) / 255, float((c >> 16) & 255) / 255};
            mesh_.wreckage(strike, age, {}, paint, false);
        }
        spray_.sample(strike, Effects::hideParticles() ? 0.f : age, foot, level == 0 && fx.budget().level() < 0.5f);
        const float scale = std::min(crowded || fx.detail() < 0.7f ? 2.f : 3.8f, std::max(1.25f, z < 1.6f ? z * 2 : z * 1.12f));
        const bool raised = raster_.paint(mesh_, scale, sun, spray_.lights);
        SDL_FRect cover{};
        const bool showBody = raised && upload(prey.x, prey.y, carried ? prey.z + 2.5f : 1000.f, cover);
        if (raised && !showBody) {
            // Let the regular maw sprite take over on the next frame.
            SDL_Log("Could not upload the sandworm, reverting to sprites: %s", SDL_GetError());
            unavailable_ = true;
            return;
        }

        // Project a soft footprint along the sun for each section of the
        // rising arch. The second anchor follows the point of re-entry.
        if (age > 0) {
            const float opacity = sat(age * 5) * sat((sw::kDuration - age) * 0.94f);
            quad(debris_, view, {}, 171, 135, 0, {0.15f, 0.064f, 0.02f, opacity * 0.88f}, Effects::kGlow);
            for (float d = 0; d < 192; d += 10) {
                const auto p = pose.section(d).p;
                if (p.y < -12) continue;
                const auto ground = p - sun * (std::max(0.f, p.y) / std::max(0.52f, sun.y));
                const auto where = BreachRaster::project({ground.x, 0, ground.z});
                quad(debris_, view, where, 150, 115, 0, {0.07f, 0.043f, 0.025f, 0.19f * sat((12 + p.y) / 28)}, Effects::kGlow);
            }
            flush(r_, atlas, debris_);
        }
        if (showBody) {
            const float f = 1.f / raster_.scale();
            const SDL_FRect src{0, 0, float(raster_.w()), float(raster_.h())};
            const auto dst = view.rect(raster_.left() * f, raster_.top() * f, src.w * f, src.h * f);
            SDL_RenderTexture(r_, body_, &src, &dst);
        }
        if (carried) {
            if (tile) carriedModel(r_, w, view, prey, *machinery, *tile, lamps * pose.lampPower(u), anchors, meal, index, raster_, rays_, beams_);
            else victim(r_, view, w, t, strike, pose, prey, half, foot ? infantryScale : 1, sprites, lamps, raster_, rays_, beams_);
            if (showBody && cover.h > 0) {
                const float f = 1.f / raster_.scale();
                const SDL_FRect src{0, float(raster_.h() + 1), cover.w, cover.h};
                const auto dst = view.rect((raster_.left() + cover.x) * f, (raster_.top() + cover.y) * f, cover.w * f, cover.h * f);
                SDL_RenderTexture(r_, body_, &src, &dst);
            }
        }
        if (!atlas || age <= 0) continue;
        for (const auto& g : spray_.grains) {
            using G = sw::Grain;
            const auto p = BreachRaster::project(g.p);
            const bool hot = g.kind == G::Glow || g.kind == G::Ember || g.kind == G::Flame;
            const bool cloud = g.kind == G::Dust || g.kind == G::Mist || g.kind == G::Puff;
            if (!cloud && g.p.y < 0) continue;
            const auto tx = int(meal.x + g.p.x) >> 5, ty = int(meal.y + g.p.z) >> 5;
            if (shroud_ && (!w.inBounds(tx, ty) || (w.cell(tx, ty).shroud & 15) == 1)) continue;
            float alpha = g.alpha;
            const float depth = raster_.depthAt(p.x, p.y) - p.z;
            if (depth > 0) {
                if (!cloud && !hot) continue;
                alpha *= sat(1 - depth / std::max(1.f, g.size * (hot ? 1.4f : 0.6f)));
            }
            if (alpha < 0.003f) continue;
            float h = g.size, size = h, angle = g.angle;
            auto texture = Effects::kDebris;
            if (g.kind == G::Stream || g.kind == G::Ember) {
                const auto velocity = BreachRaster::project(g.velocity);
                size += std::min(h * 5, (hot ? 0.037f : 0.049f) * std::hypot(velocity.x, velocity.y));
                angle = std::atan2(velocity.y, velocity.x);
                texture = hot ? Effects::kStreak : Effects::kSmoke;
            } else if (cloud) {
                angle = 34 * kRad * std::sin(angle);
                h = size = h * fx.budget().sizeMul() * 1.13f;
                alpha *= fx.budget().alphaMul() * 0.64f;
                texture = Effects::kSmoke;
            } else if (hot) {
                texture = g.kind == G::Glow ? Effects::kGlow : Effects::kFire;
            }
            const int cell = plume_ && (cloud || g.kind == G::Stream) ?
                (g.kind == G::Puff ? 0 : g.kind == G::Mist ? 1 : g.kind == G::Dust ? 2 : 3) : -1;
            const SDL_FColor colour = cloud ? SDL_FColor{sat(g.rgb.x), sat(g.rgb.y * 0.92f), sat(g.rgb.z * 0.76f), sat(alpha)}
                                            : SDL_FColor{sat(g.rgb.x), sat(g.rgb.y), sat(g.rgb.z), sat(alpha)};
            quad(cell >= 0 ? dust_ : hot ? rays_ : debris_, view, p, size, h, angle, colour, texture, cell);
        }
        flush(r_, plume_, dust_);
        flush(r_, atlas, debris_);
        flashes(rays_, view, raster_, spray_);
    }
}

void Sandworm2D::drawLights(SDL_Texture* atlas, SDL_Texture* beam, std::vector<SDL_FRect>* flyerCover) {
    if (flyerCover && !rays_.empty()) {
        auto lo = rays_.front().position, hi = lo;
        for (const auto* batch : {&rays_, &beams_})
            for (const auto& v : *batch) {
                lo.x = std::min(lo.x, v.position.x);
                lo.y = std::min(lo.y, v.position.y);
                hi.x = std::max(hi.x, v.position.x);
                hi.y = std::max(hi.y, v.position.y);
            }
        flyerCover->push_back({lo.x, lo.y, hi.x - lo.x, hi.y - lo.y});
    }
    flush(r_, beam, beams_, SDL_BLENDMODE_ADD);
    flush(r_, atlas, rays_, SDL_BLENDMODE_ADD);
}
}  // namespace d2k::render
