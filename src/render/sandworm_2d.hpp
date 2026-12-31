#pragma once
#include "render/breach_raster.hpp"

#include <SDL3/SDL.h>

namespace d2k::render {

struct Camera;
struct MachinerySheet;
class EffectAnchors;
class Effects;
class SpriteCache;

class Sandworm2D {
public:
    explicit Sandworm2D(SDL_Renderer* renderer) : r_(renderer) {}
    ~Sandworm2D();
    Sandworm2D(const Sandworm2D&) = delete;
    Sandworm2D& operator=(const Sandworm2D&) = delete;

    void update(const game::World& world, int side, bool shroud, bool enabled, bool jaws, float dt, bool worms);
    const auto& sequence() const { return sequence_; }
    void draw(const game::World& world, const formats::Templates& templates, const Camera& cam, int width, int height,
              SpriteCache& sprites, const Effects& fx, const float sun[3], float lamps, float infantryScale,
              const MachinerySheet* machinery, const EffectAnchors* anchors);
    // Emission is composited after the time-of-day grade, below flyers.
    void drawLights(SDL_Texture* atlas, SDL_Texture* beam, std::vector<SDL_FRect>* flyerCover);

private:
    SDL_Renderer* r_;
    SDL_Texture *body_ = nullptr, *plume_ = nullptr;
    int width_ = 0, height_ = 0;
    bool jaws_ = false, shroud_ = false, unavailable_ = false;
    render3d::sandworm::Sequence sequence_;
    render3d::sandworm::Mesh mesh_;
    render3d::sandworm::Spray spray_;
    BreachRaster raster_;
    std::vector<SDL_Vertex> dust_, debris_, rays_, beams_;
    bool upload(float x, float y, float z, SDL_FRect& cover);
};

}  // namespace d2k::render
