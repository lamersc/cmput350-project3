#pragma once

// Codex additions for layers, parallax and frame animation. See ABOUT.TXT.
#include <string>
#include <vector>
#include <SFML/System/Angle.hpp>

#include "MathUtil.h"
#include "SpriteManager.h"

namespace ECSEngine {

struct SpriteComponent {
    SpriteID textureID = 0;
    Rect bounds{};  // Offset from the optional location, in world units or screen pixels.
    bool worldSpace = true;
    int layer = 0;  // Lower layers draw first.
    std::string shader{};
    float parallax = 1.f;  // Fraction of camera travel applied in world space.
    sf::Angle rotation{};
};

struct AnimationComponent {
    std::vector<SpriteID> frames;
    unsigned int ticksPerFrame = 1;
    size_t frame = 0;
    unsigned int elapsed = 0;

    // AI-ASSISTED (Claude): when false, the sprite holds its current frame
    bool playing = true;

    SpriteID NextSprite(SpriteID fallback) {
        if (frames.empty()) return fallback;
        frame %= frames.size();
        const SpriteID sprite = frames[frame];
        if (playing && ticksPerFrame && ++elapsed >= ticksPerFrame) {
            elapsed = 0;
            frame = (frame + 1) % frames.size();
        }
        return sprite;
    }
};

}  // namespace ECSEngine
