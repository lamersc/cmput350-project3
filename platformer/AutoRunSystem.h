#pragma once
// AI-ASSISTED (Claude): forces a constant horizontal speed on tagged entities
#include "Scene.h"
#include "LocationComponent.h"

namespace ECSEngine {

/**
 * Sets velocity.x to a fixed speed (px/s) on one entity every frame.
 * Must run BEFORE CollisionSystem, because a wall hit zeroes velocity.x and
 * this restores it next frame. The entity must have a MovementComponent.
 * If the entity is removed, the system does nothing.
 */
template <typename... Components>
class AutoRunSystem : public System<Components...> {
public:
    AutoRunSystem(EntityID target, float speed) : mTarget(target), mSpeed(speed) {}

    const std::string& GetName() const override {
        static std::string name("AutoRunSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        if (!em.IsValid(mTarget)) return kContinue;
        if (auto* mc = em.template TryGetComponent<MovementComponent>(mTarget))
            mc->velocity.x = mSpeed;
        return kContinue;
    }

private:
    EntityID mTarget;
    float mSpeed;
};

}  // namespace ECSEngine