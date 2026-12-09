#pragma once

// Codex: vertical patrol for the moving hazards in Updraft
#include <cassert>
#include "LocationComponent.h"
#include "Scene.h"
#include "Timing.h"

namespace ECSEngine {

template <typename... Components>
class PatrolSystem : public System<Components...> {
public:
    // The bounds track the top-left y coordinate. Positive speed moves down in pixels per second
    PatrolSystem(EntityID hazard, float minY, float maxY, float speed)
        : mHazard(hazard), mMinY(minY), mMaxY(maxY), mSpeed(speed) {
        assert(minY < maxY);
    }

    const std::string& GetName() const override {
        static std::string name("PatrolSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto* location = em.template TryGetComponent<LocationComponent>(mHazard);
        if (!location) return kContinue;
        float& y = location->loc.y;
        y += mSpeed * kFixedDt;
        if (y >= mMaxY) {
            y = mMaxY;
            mSpeed = -mSpeed;
        } else if (y <= mMinY) {
            y = mMinY;
            mSpeed = -mSpeed;
        }
        return kContinue;
    }

private:
    EntityID mHazard;
    float mMinY, mMaxY, mSpeed;
};

}  // namespace ECSEngine
