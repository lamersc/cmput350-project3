#pragma once

// Adapted from the team's AI-assisted Project 2 engine. See ABOUT.TXT.

#include <array>
#include <cstddef>
#include <string>
#include <tuple>

namespace ECSEngine {

using EntityID = size_t;

class Entity {
public:
    EntityID GetID() const { return mID; }

private:
    Entity() = default;
    Entity(EntityID eid, const std::string& name, size_t generation)
        : mID(eid), mType(name), mGeneration(generation) {}
    EntityID mID;
    std::string mType;
    size_t mGeneration = 0;

    template <typename... T>
    friend class EntityManager;
};

}  // namespace ECSEngine
