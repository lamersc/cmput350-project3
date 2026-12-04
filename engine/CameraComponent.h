#pragma once

#include <limits>

#include "Entity.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "SpriteComponent.h"
#include "SystemManager.h"
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

struct CameraComponent {
    Point2D position;  // [world coordinates] position in world coordinates
    float worldUnitsPerPixel = 1.f;
    Rect hardExclusion{};  // Hard screen-space bounds for the followed point.
    Rect softExclusion{};  // Screen-space dead zone before gradual tracking starts.
    float speed = 0.1f;
};

struct CameraFollower {
    EntityID entityID = std::numeric_limits<EntityID>::max();  // The entity that this camera follows
};

struct CameraShake {
    int frameLimit = 0;
    Point2D offset;
};

}  // namespace ECSEngine
