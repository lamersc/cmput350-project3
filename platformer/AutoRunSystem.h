#pragma once
// AI-ASSISTED (Claude): forces a constant horizontal speed on tagged entities
#include "Scene.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "SpriteComponent.h"
#include "Timing.h"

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

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        if (!em.IsValid(mTarget)) return kContinue;
        auto* movement = em.template TryGetComponent<MovementComponent>(mTarget);
        if (!movement) return kContinue;
        movement->velocity.x = mSpeed;
        auto* sprite = em.template TryGetComponent<SpriteComponent>(mTarget);
        if (sprite && sprite->bounds.width > 0.f) {
            const float radius = sprite->bounds.width / 2.f;
            const auto turn = sf::radians(mSpeed * kFixedDt / radius);
            sprite->rotation = (sprite->rotation + turn).wrapUnsigned();
        }
        const auto* collision = em.template TryGetComponent<CollisionComponent>(mTarget);
        if (collision && collision->onGround &&
            engine->GetInput().pressed[static_cast<size_t>(sf::Keyboard::Scancode::Space)]) {
            movement->velocity.y = -820.f;
        }
        return kContinue;
    }

private:
    EntityID mTarget;
    float mSpeed;
};

}  // namespace ECSEngine
