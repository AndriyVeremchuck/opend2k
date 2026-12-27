#include "render3d/sandworm_mesh.hpp"

#include <algorithm>
#include <array>
#include <cmath>

namespace d2k::render3d::sandworm {
namespace {
constexpr float tau = 2 * kPi;
constexpr int kSides = 160;

float sample(unsigned i) {
    i ^= i >> 16;
    i *= 0x7feb352du;
    i ^= i >> 15;
    i *= 0x846ca68bu;
    return float((i ^ (i >> 16)) & 65535) / 65535;
}

float sat(float v) { return std::clamp(v, 0.0f, 1.0f); }
float sq(float v) { return v * v; }
Vec3 mix(Vec3 a, Vec3 b, float t) { return a + (b - a) * t; }

// The little overhangs change in depth around the mouth. Each one bears down on the
// next as the lumen contracts. A thick upper hood and a shorter lower jaw break symmetry.
struct Meridian {
    float a, ca, sa, ridge, fold, size, overhang, cleft, hood, lip;
    explicit Meridian(float theta = 0) : a(theta), ca(std::cos(a)), sa(std::sin(a)) {
        // Broad flattened brow, cheek notches and two lower pads. The hinge
        // between pads is deeper than the furrow between adjoining scutes.
        const float jaws = std::cos(3 * (a - 1.53f) + 0.24f * std::sin(a + 0.6f));
        cleft = sq(sq(sq(0.5f - 0.5f * jaws)));
        hood = sat((sa - 0.08f) * 2.45f);
        const float cheek = 1 - std::cos(4 * a + 0.26f);
        size = 0.991f + 0.012f * cheek + 0.012f * jaws + 0.068f * ca * ca + 0.009f * std::sin(7 * a + 1.8f);
        lip = cheek * 0.48f + 1.67f * hood - 0.65f * cleft;
        overhang = 1.38f * jaws + 3.8f * sa + 5.2f * hood + 0.46f * std::sin(8 * a)
                   + 12.7f * sat((-sa - 0.14f) * 1.94f) - 3.6f * cleft;
        fold = 1.04f * std::sin(5 * a + 0.4f) + 0.66f * std::sin(12 * a + 1.2f) + 0.29f * std::cos(27 * a);
        ridge = 0.22f * std::sin(31 * a + 1.3f) + 0.19f * std::sin(21 * a) + 0.09f * std::cos(47 * a);
    }
    Vec3 radial(const Section& f) const { return f.side * ca + f.crown * sa; }
};

struct Throat {
    float depth, radius, value;
};
Throat throat(float d, const Meridian& m, const Pose& pose) {
    const float gape = pose.gape;
    const float squeeze = pose.grip * sat(1 - sq((d - 9.5f) / 9.5f));
    const float flare = sat(1 - d / 54);
    const float pulse = 0.78f * std::sin(34 * m.a + d * 0.37f) + 0.54f * std::cos(19 * m.a - d * 0.51f);
    const float ring = std::cos(d * 0.94f + 0.3f * m.fold);
    const float r = (28.4f - 6.35f * squeeze - 0.21f * d - 0.32f * std::max(0.0f, d - 30) + ring * 0.93f + pulse) *
                    (1 + (m.size - 1) * flare) * (0.006f + 0.994f * gape);
    return {d - m.overhang * flare * gape - 3.2f * squeeze, std::max(0.1f, r), sq(flare) * (0.76f + 0.17f * ring + 0.1f * pulse)};
}

// Slightly crooked hooks set in staggered whorls. Broad dark sockets, fine polished tips.
// Their bases follow the same soft tissue as the mesh. The points fold back when it shuts.
void teeth(Mesh& dst, const Pose& pose, Vec3 root, int level) {
    const int sides = level == 0 ? 6 : level == 1 ? 4 : 3;
    const int arcs = level == 0 ? 4 : level == 1 ? 3 : 2;
    if (pose.gape < 0.05f) return;
    for (int row = 0; row < (level == 0 ? 6 : level == 1 ? 4 : 3); ++row) {
        const int n = 52 - row * 4;
        const float depth = sq(1 - row * 0.164f);
        const float flex = pose.grip * (row == 1 ? 1 : row == 0 ? 0.56f : row == 2 ? 0.71f : 0.0f);
        const float curve = 0.53f + 0.84f * flex;
        for (int k = 0; k < n; ++k) {
            const unsigned id = unsigned(1717 + row * 739 + k * 23);
            const float a = tau * (k + (row & 1) * 0.47f + 0.4f * sample(id)) / n + row * 0.18f;
            const Meridian m(a);
            const auto inner = throat(2.65f + row * 5.85f + 1.5f * sample(id + 1), m, pose);
            const Section f = pose.section(inner.depth);
            const Vec3 out = m.radial(f), across = cross(out, f.axis);
            const float r = pose.gape * (0.69f + 0.52f * sample(id + 2)) * (1 - 0.065f * row);
            const float reach = (5.8f + 3.56f * flex + 4.75f * sample(id + 3) + (k % 3 == 0 ? 1.7f : 0)) * (1 - 0.075f * row);
            const float skew = sample(id + 4) * 2.9f - 1.45f;
            const Vec3 base = root + f.p + out * (inner.radius + 1.1f * pose.gape);
            const Vec3 tip = Vec3{0.78f, 0.693f, 0.54f} * ((0.75f + 0.25f * sample(id + 5)) * depth);
            const auto start = std::uint32_t(dst.v.size());
            for (int s = 0; s <= arcs; ++s) {
                const float t = float(s) / arcs;
                const Vec3 q = base - out * (t * reach * pose.gape * (1.29f - 0.29f * t))
                               + f.axis * (t * reach * (curve - 0.85f * t) * pose.gape) + across * (t * skew * pose.gape);
                const Vec3 along = normalize(out * (0.58f * t - 1.29f) + f.axis * (curve - 1.7f * t));
                const Vec3 front = cross(along, across);
                const Vec3 shade = mix(Vec3{0.245f, 0.12f, 0.066f} * depth, tip, sat(1.12f * t));
                const float radius = r * (1.02f - t) * (1.08f - 0.25f * t);
                for (int j = 0; j < sides; ++j) {
                    const float b = tau * j / sides;
                    const Vec3 side = across * std::cos(b) + front * std::sin(b);
                    dst.v.push_back({q + side * radius, normalize(side + along * 0.11f), shade, 0, 0, 0.035f + 0.385f * depth});
                    if (s == 0) continue;
                    const auto i = start + (s - 1) * sides + j, l = start + (s - 1) * sides + (j + 1) % sides;
                    dst.idx.insert(dst.idx.end(), {i, l, l + sides, i, l + sides, i + sides});
                }
            }
        }
    }
}

// Three curved shells hinged behind the lip. Each cross-section runs down
// the outside and back over the softer palate, so the profile, inside and
// shadow are all solid even with the camera underneath the head.
struct Jaw {
    Section frame;
    float centre, spread, length;

    struct Point { Vec3 p, out, across; float groove; };
    Point surface(float s, float u, float face) const {
        // A rounded taper ends in one shared tip. Only the open fan
        // narrows here. Closed valves still meet along the entire seam.
        const float taper = std::sqrt(sat((1 - s) * 5.0f));
        const float reach = s * (1.0f - 0.085f * u * u * spread * taper);
        const float width = 1.049f * (1 - 0.89f * reach * spread) * (1 - 0.04f * reach) * (1 - spread * (1 - taper));
        const float a = centre + width * u + 0.075f * s * s;
        const Vec3 out = frame.side * std::cos(a) + frame.crown * std::sin(a);
        const float tip = 1 - s;
        const float t = (6.8f + 0.81f * (1 - u * u)) * std::sqrt(tip);
        const float band = tau * (s * 4.38f - u * u * 0.34f - 0.064f * std::sin(5 * u + 12 * s) + 0.045f * std::sin(8 * a));
        const float groove = sq(sq(0.5f - 0.5f * std::cos(band)));
        const float pleat = 1.34f * std::sin(band) - 2.10f * groove + 0.32f * std::cos(2 * band - 0.4f);
        const float wrinkle = 0.41f * std::sin(31 * a + s * 3) + 0.32f * std::cos(17 * a - 7 * s)
                            + 0.23f * std::sin(43 * a + s * 9) + 0.28f * std::sin(4.2f * band);
        const float keel = sq(sq(1 - u * u));
        const float ridge = face > 0 ? 1.55f * keel + pleat + wrinkle
                             : -0.51f * std::sin(9 * a + s * 4) + 0.79f * std::sin(35 * u + s * 11) + 0.37f * pleat;
        const float shut = 33.1f * (1 - s * (0.13f + 0.87f * s));
        const float open = 33.1f + s * (30 - 7 * s);
        const float radius = shut + (open - shut) * spread + 0.18f + t * face + ridge * face * tip;
        const float z = -12 + length * reach * (1 - 0.23f * spread) - 0.87f * u * u * taper + 1.1f * face * tip;
        return {frame.p + frame.axis * z + out * radius, out, cross(frame.axis, out), groove};
    }
};

// A comb of short, inward-facing cutting teeth on the inside of each jaw.
// The sockets move with the ridges above them and fold away during closure.
void comb(Mesh& dst, const Jaw& jaw, int j, int level) {
    if (jaw.spread < 0.085f) return;
    const int sides = 6 - level, steps = 4 - level;
    for (int k = 0; k < 10; k += 1 + (level == 2)) {
        const unsigned seed = unsigned(831 * j + k * 71);
        const float s = 0.19f + 0.071f * k;
        for (int edge : {-1, 1}) {
            const float u = edge * (0.74f + 0.05f * std::sin(k + j * 2.f));
            const auto v = jaw.surface(s, u, -std::sqrt(1 - u * u));
            const float reach = (6 + 4 * sample(seed) + (k % 3 == 0 ? 3.2f : 0)) * (1.2f - 0.47f * s) * jaw.spread;
            const auto start = std::uint32_t(dst.v.size());
            for (int ring = 0; ring <= steps; ++ring) {
                const float f = float(ring) / steps;
                const float thick = (1.13f + 0.61f * sample(seed + 317)) * (1.015f - f) * jaw.spread;
                const auto p = v.p + v.out * (0.63f - f * reach) - jaw.frame.axis * (sq(f) * reach * 0.67f)
                               + v.across * (f * edge * 1.3f);
                const auto along = normalize(v.out * -1 - jaw.frame.axis * (1.34f * f));
                const auto normal = cross(v.across, along);
                const auto colour = mix({0.36f, 0.16f, 0.075f}, {0.91f, 0.76f, 0.52f}, sat(1.6f * f));
                for (int a = 0; a < sides; ++a) {
                    const auto n = normal * std::cos(tau * a / sides) + v.across * std::sin(tau * a / sides);
                    dst.v.push_back({p + n * thick, normalize(n + along * 0.19f), colour, 0, 0, 0.32f});
                    if (ring == 0) continue;
                    const auto i = start + (ring - 1) * sides + a, l = start + (ring - 1) * sides + (a + 1) % sides;
                    dst.idx.insert(dst.idx.end(), {i, l, l + sides, i, l + sides, i + sides});
                }
            }
        }
    }
}

void jaws(Mesh& dst, const Pose& pose, Vec3 root, int level) {
    auto head = pose.section(0);
    head.p += root;
    const int n = 64 >> level, rings = 48 >> level;
    auto smooth = [](float t) { const float x = sat(t); return x * x * (3 - 2 * x); };
    // The head rolls into the bend. The low valve cups the ascending
    // vehicle, then two tips part around it as it drops back inside.
    const float roll = pose.nearSide * (0.16f + .82f * smooth((pose.age - .43f) * 1.77f));
    for (int j = 0; j < 3; ++j) {
        const float t = pose.age - 0.022f * j;
        const float open = smooth((t - 0.04f) * 3.32f) * (1 - smooth((t - 1.42f) * 2.09f));
        const float bite = 0.31f * smooth((t - 0.97f) * 5.6f) * (1 - smooth((t - 1.19f) * 4.7f));
        const float fan = open * (1 - bite - 0.08f * pose.grip + 0.033f * std::sin(8 * t + j * 2));
        const float length = (57.f - (j == 2 ? 4.5f * fan : 0)) * smooth(t / 0.33f);
        const Jaw jaw{head, tau * (1.f / 12 + j / 3.f) + roll - 0.056f, fan, length};
        const auto start = std::uint32_t(dst.v.size());
        for (int b = 0; b < rings; ++b) {
            const float s = float(b) / rings;
            for (int a = 0; a < n; ++a) {
                const float angle = tau * a / n, u = std::sin(angle), face = std::cos(angle);
                const auto q = jaw.surface(s, u, face);
                const float theta = jaw.centre + u;
                const float border = 1 - sat(std::abs(face) * 3.8f);
                const float line = 0.46f + 0.32f * std::sin(u * 35 + s * 11) + 0.16f * std::cos(23 * theta + s * 7);
                const float recess = q.groove;
                const auto skin = mix({0.47f, 0.267f, 0.13f}, {1.02f, 0.82f, 0.55f}, 0.51f + 0.44f * face);
                const float veins = sq(sat(0.5f + 0.5f * std::sin(u * 15 - 9 * s + 0.71f * j)));
                const auto inside = mix({0.21f, 0.041f, 0.033f}, {0.82f, 0.376f, 0.186f}, line * 0.62f + 0.15f * s + 0.18f * veins);
                const auto tissue = mix(inside, skin, sat(0.78f + face * 4));
                auto pigment = tissue * (1.025f - 0.52f * recess + 0.12f * border + 0.19f * line);
                pigment = mix(pigment, {0.25f, 0.135f, 0.081f}, smooth((s - 0.81f) * 6.7f) * 0.88f);
                dst.v.push_back({q.p, {}, pigment, 1.04f * u, s + 0.05f * u * u, face > 0 ? 0.088f : 0.24f, true});
            }
        }
        const auto tip = std::uint32_t(dst.v.size());
        const auto end = jaw.surface(1, 0, 0);
        const auto tipNormal = normalize(head.axis + end.out * (fan - .45f));
        dst.v.push_back({end.p, tipNormal, {0.26f, 0.118f, 0.068f}, 0, 1, .17f, true});
        for (int b = 0; b < rings; ++b) {
            for (int a = 0; a < n; ++a) {
                const auto r = start + b * n, i = r + a, l = r + (a + 1) % n;
                const auto du = dst.v[l].p - dst.v[r + (a + n - 1) % n].p;
                const auto ds = dst.v[b + 1 == rings ? tip : i + n].p - dst.v[b == 0 ? i : i - n].p;
                dst.v[i].n = normalize(cross(du, ds));
                if (b + 1 == rings) dst.idx.insert(dst.idx.end(), {i, l, tip});
                else dst.idx.insert(dst.idx.end(), {i, l, l + n, i, l + n, i + n});
            }
        }
        comb(dst, jaw, j, level);
    }
}

// The pigment, ridges and wrinkles do not change as the worm bends. Sample
// them once on the straight skin. The lower detail meshes share these samples
// by taking every second or fourth point along a ring.
struct RestSkin {
    struct Point { float radius, shift; Vec3 colour; };
    struct Ring {
        float d, face, pinch, texV;
        int lastLevel;
        bool startPlate;
        std::array<Point, kSides> points;
    };
    std::array<Meridian, kSides> meridian;
    std::vector<Ring> rings;
    std::size_t collar;

    void layer(float d, float radius, float value, int zone, float texV, int lastLevel = 2, bool startPlate = false) {
        const float face = zone <= 2 ? 1.f : sat(1 - (d - 9) / 35);
        const float pinch = zone == 1 ? 0.98f - 0.063f * (radius - 29) :
                            zone == 2 ? 0.74f - 0.09f * (radius - 33.2f) :
                            0.21f * sat(1 - (d - 9) / 26);
        Ring& ring = rings.emplace_back();
        ring.d = d;
        ring.face = face;
        ring.pinch = std::max(0.f, pinch);
        ring.texV = texV;
        ring.lastLevel = lastLevel;
        ring.startPlate = startPlate;
        for (int i = 0; i < kSides; ++i) {
            const auto& m = meridian[i];
            const float a = m.a;
            const float line = 0.31f * std::sin(16 * a + 0.16f * d + 2 * std::sin(3 * a + 0.22f * d)) +
                               0.29f * std::cos(6 * a - 0.19f * d) + 0.23f * std::sin(29 * a - 0.13f * d);
            const float seam = sq(sq(sq(0.5f + 0.5f * std::cos(7 * a + 0.77f * std::sin(3 * a) + 0.026f * d))));
            const float ripple = std::sin(43 * a + 0.071f * d + m.fold * 1.13f);
            const float flute = sq(sq(sat(0.55f + 0.5f * std::sin(21 * a + std::sin(d * 0.17f) - 0.94f * m.fold))));
            // The sliding edges where the tougher dorsal plates meet the softer
            // bands on the underside run lengthwise down either flank.
            const float edge = m.sa - 0.08f * std::sin(0.057f * d + m.ca) - 0.024f * line + 0.14f;
            const float lateral = sat(1 - sq(edge * 10)) * sat((d - 9) / 18);
            const float cord = sat(1 - sq(5 * (edge - 0.09f))) * sat((d - 4) / 17);
            const float contour = zone == 1 ? 0.0f : face * (m.lip + 0.59f * line - 0.68f * m.cleft);
            const float r = radius * (1 + face * (m.size - 1)) + contour + (m.fold * 0.24f + m.ridge + line) * (1 - 0.75f * face)
                              + 0.13f * ripple - 0.37f * flute - seam * 0.39f - lateral * 1.86f + cord * 1.64f;
            const float wobble = 1.1f * std::sin(2 * a + d * 0.081f) + 0.77f * std::sin(6 * a + 0.044f * d);
            const float shift = face * m.overhang + (1 - face) * wobble + m.fold * 0.25f + 0.23f * line;
            const float tone = value * (1.0f + 0.054f * line + 0.041f * ripple + 0.05f * m.ridge - 0.09f * seam
                                        - face * m.cleft * 0.34f - 0.54f * lateral + 0.09f * cord - 0.059f * flute);
            const Vec3 sand = mix({0.84f, 0.56f, 0.314f}, {1.0f, 0.815f, 0.532f}, sat(0.55f + 0.36f * m.sa + 0.19f * line));
            const Vec3 pigment = zone == 1 ? Vec3{0.427f, 0.191f, 0.115f} : mix({0.41f, 0.238f, 0.133f}, sand, sat(value * 1.47f));
            const auto colour = pigment * (tone * (1.245f + 0.099f * m.sa));
            ring.points[i] = {r, shift, colour};
        }
    }

    RestSkin() {
        for (int i = 0; i < kSides; ++i) meridian[i] = Meridian(tau * i / kSides);
        rings.reserve(14 + 17 * 12);
        // Thin dark inner edge, a groove where the membrane attaches, then
        // the overhanging sand-worn brow, bevelled on its outer face.
        layer(-1.25f, 29.0f, 0.64f, 1, 0.025f);
        layer(-1.8f, 30.2f, 0.8f, 1, 0.045f);
        layer(-1.5f, 31.7f, 0.69f, 1, 0.066f);
        layer(-1.1f, 32.7f, 0.39f, 1, 0.09f);
        layer(-2.2f, 33.2f, 0.63f, 2, 0.105f);
        layer(-3.2f, 34.6f, 0.9f, 2, 0.136f);
        layer(-3.15f, 35.8f, 1.07f, 2, 0.157f);
        layer(-2.7f, 36.3f, 0.98f, 2, 0.17f);
        layer(-0.2f, 37.2f, 0.98f, 2, 0.20f);
        layer(2.6f, 37.7f, 0.91f, 2, 0.23f);
        layer(4.5f, 37.9f, 0.85f, 2, 0.259f);
        layer(5.3f, 37.5f, 0.72f, 2, 0.269f);
        layer(6.6f, 37.9f, 0.91f, 2, 0.288f);
        layer(8.9f, 38.2f, 0.93f, 2, 0.313f);
        collar = rings.size();
        // Each broad scute ends in a raised rim over a dark flexible fold. Narrow secondary
        // growth ridges and different plate widths keep the flank readable at playing distance.
        constexpr float x[] = {0, 0.06f, 0.13f, 0.17f, 0.23f, 0.31f, 0.41f, 0.53f, 0.7f, 0.8f, 0.87f, 0.94f};
        constexpr float r[] = {1.04f, 0.96f, -1.11f, -1.06f, -0.27f, 0.52f, 0.37f, 0.64f, 0.81f, 0.46f, 0.93f, 1.29f};
        constexpr float t[] = {0.94f, 0.73f, 0.32f, 0.49f, 0.78f, 0.95f, 0.89f, 0.93f, 1.0f, 0.85f, 0.97f, 1.03f};
        float s = 9.7f;
        for (int j = 0; j < 17; ++j) {
            const float pitch = 14.2f + 7.9f * sample(301 + j) + (j < 2 ? 1 : 0);
            const float hue = 0.96f + 0.12f * sample(344 + j);
            for (int k = 0; k < 12; ++k) {
                constexpr int lastLevel[12] = {2, 0, 2, 0, 2, 0, 1, 0, 0, 2, 0, 1};
                const float d = s + x[k] * pitch;
                const float radius = 30.6f + 6.4f * sat((84 - d) / 73) + 0.65f * std::sin(0.087f * d);
                layer(d, radius + r[k], t[k] * hue, 3, 0.34f + (d - 9.7f) / 64, lastLevel[k], k == 0);
            }
            s += pitch;
        }
    }
};

}  // namespace

// A tile of wind-scoured hide. Wind-polished flakes separated by split, folded
// tissue, with softer transverse creases and grit on their edges. The pigment and
// broad folds come from the actual mesh. This detail stays in the material's UVs.
std::vector<std::uint8_t> makeHide() {
    auto field = [](float x, float y, int nx, int ny, unsigned seed) {
        const float u = x * nx, v = y * ny;
        const int i = int(std::floor(u)), j = int(std::floor(v));
        auto at = [&](int a, int b) {
            return sample((unsigned(a) & (nx - 1)) + (unsigned(b) & (ny - 1)) * 1319 + seed);
        };
        const float tx = sq(u - i) * (3 - 2 * (u - i)), ty = sq(v - j) * (3 - 2 * (v - j));
        return ((1 - tx) * at(i, j) + tx * at(i + 1, j)) * (1 - ty) +
               ((1 - tx) * at(i, j + 1) + tx * at(i + 1, j + 1)) * ty;
    };
    std::vector<std::uint8_t> out(kSkin * kSkin * 4);
    std::vector<float> height(kSkin * kSkin);
    for (int j = 0; j < kSkin; ++j) {
        for (int i = 0; i < kSkin; ++i) {
            float u = float(i) / kSkin, v = float(j) / kSkin;
            const float broad = field(u, v, 8, 4, 754);
            const float mottling = field(u, v, 16, 16, 44246);
            const float grit = field(u, v, 128, 128, 843);
            u += 0.041f * broad + 0.009f * field(u, v, 32, 16, 584) + 0.004f * grit;
            v += 0.054f * field(u, v, 4, 4, 18454) + 0.017f * mottling + 0.002f * grit;
            const float a = field(u, v, 128, 32, 723);
            const float b = field(u + 0.035f * a, v + 0.007f * a, 16, 128, 3451);
            // Distance to the nearest two cells gives branching, tapering cracks.
            const float x = u * 32, y = v * 16;
            float first = 9, second = 9;
            for (int r = int(y) - 1; r <= int(y) + 1; ++r)
                for (int c = int(x) - 1; c <= int(x) + 1; ++c) {
                    const unsigned id = (c & 31) + (r & 15) * 32;
                    const float d = sq(x - c - sample(id)) + sq(y - r - sample(id + 1299));
                    second = std::min(second, std::max(first, d));
                    first = std::min(first, d);
                }
            const float crack = sat(1 - (second - first) * 12) * sat(1.7f * broad + 0.6f * a - 0.37f);
            const float fold = sq(1 - std::abs(2 * b - 1)) * (0.32f + mottling * 0.57f);
            const float groove = sat(1 - 5 * std::abs(a - 0.51f));
            height[j * kSkin + i] = 0.1f * mottling + 0.27f * broad + 0.12f * grit +
                                    0.12f * a - 0.32f * fold - 0.14f * groove - 0.41f * crack;
        }
    }
    for (int j = 0; j < kSkin; ++j) {
        for (int i = 0; i < kSkin; ++i) {
            const int k = j * kSkin + i;
            const float h = height[k], slope = height[j * kSkin + (i + 1) % kSkin] - height[(j + 1) % kSkin * kSkin + i];
            const float g = sample(k + 1551) - 0.5f;
            const float value = 0.761f + 0.72f * h + 0.78f * slope + 0.237f * g;
            out[4 * k] = std::uint8_t(255 * sat(value + 0.03f));
            out[4 * k + 1] = std::uint8_t(255 * sat(value));
            out[4 * k + 2] = std::uint8_t(255 * sat(value + 0.13f * (h - 0.21f)));
            out[4 * k + 3] = 255;
        }
    }
    return out;
}

void Mesh::breach(const Pose& pose, Vec3 root, int level, bool threeJaws) {
    const int n = kSides >> level;
    const int stride = n + 1;  // split the UV seam
    const auto first = std::uint32_t(v.size());
    static const RestSkin skin;
    const float gape = pose.gape;
    for (int j = 40 >> level; j >= 0; --j) {
        const float d = j * 1.3f * float(1 << level);
        for (int i = 0; i <= n; ++i) {
            const Meridian& m = skin.meridian[i == n ? 0 : i << level];
            const auto h = throat(d, m, pose);
            const auto inner = pose.section(h.depth);
            const Vec3 colour = Vec3{0.033f, 0.011f, 0.007f} + Vec3{0.53f, 0.215f, 0.106f} * h.value;
            const float r = d >= 52 ? 0.0f : h.radius;
            v.push_back({root + inner.p + m.radial(inner) * r, {}, colour, float(i) / n * 3, -d / 61, 0.014f + 0.26f * h.value, true});
        }
    }
    const auto collarEnd = v.size() + skin.collar * stride;
    // The mouth puckers into the hood, which stays broad even as the worm
    // burrows. Fold the softer underside under the upper part of the face.
    for (const auto& ring : skin.rings) {
        if (level > ring.lastLevel) continue;
        const float d = ring.d;
        const auto f = pose.section(d);
        if (ring.startPlate && f.p.y < -47 && d > 62) break;
        const float scale = 1 - (1 - gape) * ring.pinch;
        const float tuck = (1 - gape) * ring.face;
        const float lump = 4.1f * sat(1 - sq((d - (pose.age - 1.31f) * 154) / 23)) * sat((pose.age - 1.15f) * 4);
        for (int i = 0; i <= n; ++i) {
            const int k = i == n ? 0 : i << level;
            const auto& m = skin.meridian[k];
            const auto& sample = ring.points[k];
            const float r = (sample.radius + lump) * scale;
            const float shift = sample.shift * (1 - 0.66f * tuck) + (4 - 9 * m.cleft) * tuck;
            const Vec3 p = f.p + m.radial(f) * std::max(0.12f, r) + f.axis * shift;
            v.push_back({root + p, {}, sample.colour, float(i) / n * 3 + 0.001f * d, ring.texV + m.fold * 0.007f, 0.075f, true});
        }
    }
    // The hinges wrap around a recessed palate. Transform the gum and
    // every tooth rooted in it together, before adding the three valves.
    const auto recess = [&](std::uint32_t begin, std::uint32_t end) {
        const auto h = pose.section(0);
        for (auto k = begin; k < end; ++k) {
            auto& w = v[k];
            const auto v0 = w.p - root - h.p;
            const float axial = dot(v0, h.axis);
            const auto radial = v0 - h.axis * axial;
            const float r = length(radial);
            const float front = sat((axial + 26) / 22);
            const float edge = sat((r - 26) / 10) * front;
            w.p = w.p - h.axis * (front * (6 + 0.69f * std::max(axial, 0.f))) - radial * (0.19f * edge);
            if (w.textured) w.rgb = mix(w.rgb, {0.24f, 0.071f, 0.034f}, edge * 0.87f);
        }
    };
    if (threeJaws) recess(first, collarEnd);
    const auto last = std::uint32_t(v.size());
    const auto strideU = std::uint32_t(stride);
    for (std::uint32_t offset = first; offset < last; offset += strideU) {
        for (int i = 0; i < n; ++i) {
            const auto p = offset + i;
            const Vec3 tangent = v[offset + (i + 1) % n].p - v[offset + (i + n - 1) % n].p;
            const Vec3 longitudinal = v[offset + strideU < last ? p + strideU : p].p - v[offset > first ? p - strideU : p].p;
            v[p].n = normalize(cross(longitudinal, tangent));
            if (offset + strideU < last)
                idx.insert(idx.end(), {p, p + strideU, p + strideU + 1, p, p + strideU + 1, p + 1});
        }
        v[offset + n].n = v[offset].n;
    }
    teeth(*this, pose, root, level);
    if (threeJaws) {
        recess(last, std::uint32_t(v.size()));
        jaws(*this, pose, root, level);
    }
}

namespace {
// Terrain crust and scraps have hard edges, unlike the skin.
void facet(Mesh& dst, Vec3 a, Vec3 b, Vec3 c, Vec3 d, Vec3 colour, bool sand = false) {
    const auto i = std::uint32_t(dst.v.size());
    const Vec3 n = normalize(cross(b - a, c - a) + cross(c - a, d - a));
    for (Vec3 p : {a, b, c, d}) dst.v.push_back({p, n, colour, p.x / 47, p.z / 47, sand ? 0.02f : 0.36f, sand});
    dst.idx.insert(dst.idx.end(), {i, i + 1, i + 2, i, i + 2, i + 3});
}

// Low, fractured wedges of wind-packed sand. The points in a shared seam use
// the same noise seed on each side so the crack itself can be opened up.
void heave(Mesh& dst, unsigned seed, float age, float strength, Vec3 centre, float radius) {
    if (strength <= 0) return;
    constexpr int n = 39;
    const float rupture = sat((age - 0.08f) * 5.2f);
    const float roll = sat((age - 0.24f) * 2.4f);
    for (int i = 0; i < n; ++i) {
        const unsigned id = seed + i * 367u;
        const float h = strength * (1.3f + 6.3f * sample(id));
        const float split = strength * (0.002f + 0.098f * sq(sample(id + 7)));
        const Vec3 base = Vec3{1.12f, 0.88f, 0.55f} * (0.89f + 0.21f * sample(id + 41));
        Vec3 edges[2][6];
        for (int j = 0; j < 2; ++j) {
            const int corner = (i + j) % n;
            const unsigned key = seed + corner * 2591u;
            const float a = tau * (corner + 0.54f * sample(key) + (j ? -split : split)) / n;
            const float w = radius * (0.86f + 0.25f * sample(key + 1));
            const Vec3 dir{std::cos(a), 0, std::sin(a)};
            const Vec3 side{-dir.z, 0, dir.x};
            const float depth = 1.4f + 4.6f * roll;
            const float height = h * (0.65f + 0.65f * sample(key + 2));
            const float spread = 0.49f + 0.83f * sample(key + 3);
            const float u = w * (0.3f + 0.64f * rupture);
            const float b = 4.8f * (sample(key + 4) - 0.5f);
            const float sink = (1 - strength) * (3 + sample(id + 6) * 8);
            auto at = [&](float r, float y, float lateral) { return centre + dir * r + Vec3{0, y - sink, 0} + side * lateral; };
            edges[j][0] = at(u * 0.79f, -depth, 0);
            edges[j][1] = at(u, height * 0.54f, 0);
            edges[j][2] = at(u + 3 * spread, height, b);
            edges[j][3] = at(u + 7 * spread, height * 0.68f, b * -0.63f);
            edges[j][4] = at(u + 12 * spread, height * 0.26f, b);
            edges[j][5] = at(u + 20 * spread, -1.5f, b * 1.4f);
        }
        constexpr float tint[] = {0.52f, 0.92f, 1.06f, 1.0f, 0.98f};
        for (int k = 0; k < 5; ++k) {
            const auto a = edges[0][k], b = edges[1][k], c = edges[1][k + 1], d = edges[0][k + 1];
            facet(dst, a, b, c, d, base * tint[k], true);
            const Vec3 down{0, h + 4, 0};
            facet(dst, a, d, d - down, a - down, base * 0.52f, true);
            facet(dst, c, b, b - down, c - down, base * 0.43f, true);
        }
    }
}

void sheet(Mesh& dst, Vec3 p, Vec3 x, Vec3 y, Vec3 z, Vec3 colour) {
    const Vec3 a = p - x - y, b = p + x - y, c = p + x + y, d = p - x + y;
    facet(dst, a + z, b + z, c + z, d + z, colour);
    facet(dst, d - z, c - z, b - z, a - z, colour * 0.56f);
    facet(dst, a - z, b - z, b + z, a + z, colour * 0.83f);
    facet(dst, b - z, c - z, c + z, b + z, colour * 0.78f);
    facet(dst, c - z, d - z, d + z, c + z, colour * 0.83f);
    facet(dst, d - z, a - z, a + z, d + z, colour * 0.78f);
}
}  // namespace

void Mesh::rupture(const Strike& strike, float age, Vec3 root) {
    const float initial = sat(age * 9.0f) * sat((2.96f - age) * 1.63f);
    const float dive = sat((age - 2.22f) * 4.7f) * sat((3.57f - age) * 1.4f);
    heave(*this, strike.seed, age, initial * (1 - 0.25f * sat(1.7f * (age - 0.36f))), root, 32);
    heave(*this, strike.seed ^ 52377u, age - 2.19f, dive, root + strike.dir * 105, 30);
}

void Mesh::wreckage(const Strike& strike, float age, Vec3 root, Vec3 paint, bool infantry) {
    if (infantry || !strike.visibleVictim || age < kImpact || age > kImpact + 0.68f) return;
    const Pose p = pose(strike, age);
    for (unsigned j = 0; j < 11; ++j) {
        const auto id = strike.seed + 199u * j;
        const float birth = kImpact + 0.145f * sample(id);
        const float t = age - birth;
        if (t <= 0 || t >= 0.53f) continue;
        const auto release = pose(strike, birth);
        const auto f = release.section(0);
        const float a = j * 2.4f + sample(id + 4) * 0.75f;
        const Vec3 dir = f.side * std::cos(a) + f.crown * std::sin(a);
        const Vec3 vel = dir * (55 + 42 * sample(id + 2)) + f.axis * (72 + 105 * sample(id + 3)) + Vec3{0, 27, 0};
        const Vec3 ballistic = release.prey(8) + dir * 4 + f.crown * 5 + vel * t - Vec3{0, 112 * t * t, 0};
        const float drag = sat((t - 0.075f) / 0.35f);
        const auto throat = p.section(48 * drag);
        const Vec3 at = root + mix(ballistic, throat.p, drag * drag * (3 - 2 * drag));
        const float pitch = 13 * t + a, yaw = 23 * t + a;
        const Vec3 x = f.side * std::cos(yaw) + f.crown * std::sin(yaw);
        const Vec3 y = cross(f.axis, x) * std::cos(pitch) + f.axis * std::sin(pitch);
        const Vec3 z = cross(x, y);
        const float k = (0.73f + 0.37f * sample(id + 9)) * sat(t * 40) * (1 - 0.7f * drag);
        const auto metal = Vec3{0.42f, 0.38f, 0.34f} * (1 - 0.65f * drag);
        if (j % 4 == 0) {
            // Rim with a black rubber surround, bright edges and a recessed hub.
            for (int i = 0; i < 10; ++i) {
                auto spoke = [&](int n) { return x * std::cos(tau * n / 10) + y * std::sin(tau * n / 10); };
                const Vec3 a0 = spoke(i) * (3.4f * k), a1 = spoke(i + 1) * (3.4f * k);
                const Vec3 d = z * (1.66f * k);
                facet(*this, at + a0 - d, at + a1 - d, at + a1 + d, at + a0 + d, metal * (i % 2 ? 0.21f : 0.32f));
                for (int back = 0; back < 2; ++back) {
                    const Vec3 b = back ? a1 : a0, c = back ? a0 : a1;
                    const Vec3 hub = back ? at - d : at + d;
                    facet(*this, hub + b, hub + c, hub + c * 0.62f, hub + b * 0.62f, metal * 0.25f);
                    facet(*this, hub + b * 0.62f, hub + c * 0.62f, hub + c * 0.19f, hub + b * 0.19f, metal);
                }
            }
        } else {
            const bool panel = j % 3 == 1;
            const Vec3 tint = panel ? paint * (1 - 0.6f * drag) : metal;
            sheet(*this, at, x * (k * (panel ? 4.2f : 3.3f)), y * (k * (panel ? 2.5f : 0.68f)), z * (k * 0.48f), tint);
            sheet(*this, at + y * (k * (panel ? 1.68f : 0.21f)), x * (k * 3.8f), y * (k * 0.36f), z * (k * 0.82f), metal * 0.52f);
        }
    }
}

}  // namespace d2k::render3d::sandworm
