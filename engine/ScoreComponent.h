#pragma once

#include <limits>

#include "Entity.h"
#include "SpriteManager.h"

namespace ECSEngine {

// Project 2 digit display data, from hundreds to ones. See ABOUT.TXT.
class ScoreComponent {
public:
    int score = 0;
    SpriteID digitTextureID[10]{};
    EntityID digitID[3]{std::numeric_limits<EntityID>::max(),
                        std::numeric_limits<EntityID>::max(),
                        std::numeric_limits<EntityID>::max()};

private:
};

}  // namespace ECSEngine
