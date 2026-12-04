#pragma once

// Adapted from the team's AI-assisted Project 2 engine. See ABOUT.TXT.

#include <array>
#include <cassert>
#include <limits>
#include <tuple>
#include <type_traits>
#include <utility>

#include "Component.h"
#include "Entity.h"

namespace ECSEngine {

template <typename... Components>
class EntityManager {
public:
    static constexpr size_t kNullComponent = std::numeric_limits<size_t>::max();

    [[nodiscard]] EntityID CreateEntity(const std::string& name) {
        if (!mFreeIDs.empty()) {
            EntityID id = mFreeIDs.back();
            mFreeIDs.pop_back();
            mEntities[id] = Entity(id, name, ++mNextGeneration);
            mValid[id] = true;
            mComponentIndex[id].fill(kNullComponent);
            return id;
        }
        EntityID id = mEntities.size();
        mEntities.push_back(Entity(id, name, ++mNextGeneration));
        mValid.push_back(true);

        tIndexRow row;
        row.fill(kNullComponent);
        mComponentIndex.push_back(row);

        return id;
    }

    void RemoveEntity(EntityID entity) {
        assert(IsValid(entity));
        (ReleaseIfPresent<Components>(entity), ...);
        mValid[entity] = false;
        mFreeIDs.push_back(entity);
    }

    bool IsValid(EntityID entity) const {
        return entity < mEntities.size() && mValid[entity];
    }

    size_t GetGeneration(EntityID entity) const {
        assert(IsValid(entity));
        return mEntities[entity].mGeneration;
    }

    template <typename T>
    void AddComponent(EntityID entity, T component) {
        assert(IsValid(entity));
        assert(!HasComponent<T>(entity));

        ComponentStorage<T>& storage = GetComponentStorage<T>();
        size_t slot = 0;

        if (!storage.mFreeList.empty()) {
            slot = storage.mFreeList.back();
            storage.mStorage[slot] = std::move(component);
            storage.mFreeList.pop_back();
            storage.mValid[slot] = true;
        } else {
            slot = storage.mStorage.size();
            storage.mStorage.push_back(std::move(component));
            storage.mValid.push_back(true);
        }
        mComponentIndex[entity][TypeIndex<T>()] = slot;
    }

    template <typename T>
    void RemoveComponent(EntityID entity) {
        assert(HasComponent<T>(entity));
        size_t& slot = mComponentIndex[entity][TypeIndex<T>()];
        ComponentStorage<T>& storage = GetComponentStorage<T>();
        if constexpr (std::is_default_constructible_v<T>) {
            storage.mStorage[slot] = T{};
        } else {
            [[maybe_unused]] T removed(std::move(storage.mStorage[slot]));
        }
        storage.mValid[slot] = false;
        storage.mFreeList.push_back(slot);
        slot = kNullComponent;
    }

    template <typename T>
    bool HasComponent(EntityID entity) const {
        assert(IsValid(entity));
        return mComponentIndex[entity][TypeIndex<T>()] != kNullComponent;
    }

    template <typename T>
    T& GetComponent(EntityID entity) {
        assert(HasComponent<T>(entity));
        size_t slot = mComponentIndex[entity][TypeIndex<T>()];
        return GetComponentStorage<T>().mStorage[slot];
    }

    template <typename T>
    T* TryGetComponent(EntityID entity) {
        if constexpr ((std::is_same_v<T, Components> || ...)) {
            if (IsValid(entity) && HasComponent<T>(entity)) return &GetComponent<T>(entity);
        }
        return nullptr;
    }

    template <typename T>
    ComponentStorage<T>& GetComponentStorage() {
        return std::get<ComponentStorage<T>>(mStorages);
    }

    using tEntity = std::vector<Entity>;
    using const_iterator = tEntity::const_iterator;
    const_iterator cbegin() const { return mEntities.begin(); }
    const_iterator cend() const { return mEntities.end(); }
    const_iterator begin() { return mEntities.begin(); }
    const_iterator end() { return mEntities.end(); }

private:
    size_t mNextGeneration = 0;

    std::vector<Entity> mEntities;
    std::vector<bool> mValid;
    std::vector<EntityID> mFreeIDs;

    std::tuple<ComponentStorage<Components>...> mStorages;

    using tIndexRow = std::array<size_t, sizeof...(Components)>;
    std::vector<tIndexRow> mComponentIndex;

    template <typename T>
    static constexpr size_t TypeIndex() {
        constexpr std::array<bool, sizeof...(Components)> matches{std::is_same_v<T, Components>...};
        for (size_t i = 0; i < matches.size(); ++i) {
            if (matches[i]) return i;
        }

        static_assert((std::is_same_v<T, Components> || ...), "Unknown component type");
        return kNullComponent;
    }

    template <typename T>
    void ReleaseIfPresent(EntityID entity) {
        if (HasComponent<T>(entity)) RemoveComponent<T>(entity);
    }
};

}  // namespace ECSEngine
