#pragma once

#include <limits>
#include <string>

#include "Entity.h"
#include "SpriteManager.h"

namespace ECSEngine {

// Project 2 frame-based spawn request data. See ABOUT.TXT.
class SpawnComponent {
public:
    EntityID entityID = std::numeric_limits<EntityID>::max();  // Owner ID filled in the dispatched request.
    std::string spawnType;
    SpriteID spawnTextureID = std::numeric_limits<SpriteID>::max();
    int timeToNextSpawn = 0;
    int timeBetweenSpawns = 0;  // in frames
    int totalSpawns = 0;

private:
};

}  // namespace ECSEngine
