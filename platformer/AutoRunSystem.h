#pragma once
// AI-ASSISTED (Claude): forces a constant horizontal speed on tagged entities
#include "Scene.h"
#include "LocationComponent.h"
#include "CollisionComponent.h"
#include "Mode.h"
#include "SpriteComponent.h"
#include "Timing.h"

namespace ECSEngine {

/**
 * Sets velocity.x to a fixed speed (px/s) on one entity every tick.
 * Must run BEFORE CollisionSystem, because a wall hit zeroes velocity.x and
 * this restores it next tick. The entity must have a MovementComponent.
 * A replacement entity that reuses the target ID also receives this speed
 * Space jumps as a runner, steers the rocket and flips the ball off its supporting surface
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
        // Codex: flight controls and spike-ball gravity flips
        auto* form = em.template TryGetComponent<Dash::ModeComponent>(mTarget);
        const auto mode = form ? form->mode : Dash::Mode::Runner;
        const auto& input = engine->GetInput();
        const auto space = static_cast<size_t>(sf::Keyboard::Scancode::Space);
        // A fresh press also counts when release and re-press arrive in the same poll
        if (form && form->waitForRelease && (!input.keydown[space] || input.pressed[space]))
            form->waitForRelease = false;
        const bool canUseSpace = !form || !form->waitForRelease;
        auto* sprite = em.template TryGetComponent<SpriteComponent>(mTarget);
        if (mode == Dash::Mode::Flying) {
            const bool climb = canUseSpace && input.keydown[space];
            movement->velocity.y = climb ? -320.f : 320.f;
            const float pitch = climb ? -12.f : 12.f;
            if (sprite) sprite->rotation = sf::degrees(-90.f + pitch);
            return kContinue;
        }

        auto* gravity = em.template TryGetComponent<GravityComponent>(mTarget);
        const auto* collision = em.template TryGetComponent<CollisionComponent>(mTarget);
        if (collision && canUseSpace && input.pressed[space]) {
            if (mode == Dash::Mode::SpikeBall && gravity) {
                if ((gravity->acceleration.y > 0.f && collision->onGround) ||
                    (gravity->acceleration.y < 0.f && collision->onCeiling)) {
                    gravity->acceleration.y = -gravity->acceleration.y;
                    movement->velocity.y = gravity->acceleration.y * kFixedDt;
                }
            } else if (mode == Dash::Mode::Runner && collision->onGround) {
                movement->velocity.y = -820.f;
            }
        }
        if (sprite && sprite->bounds.width > 0.f) {
            const float radius = sprite->bounds.width / 2.f;
            const bool inverted =
                mode == Dash::Mode::SpikeBall && gravity && gravity->acceleration.y < 0.f;
            const auto turn = sf::radians((inverted ? -mSpeed : mSpeed) * kFixedDt / radius);
            sprite->rotation = (sprite->rotation + turn).wrapUnsigned();
        }
        return kContinue;
    }

private:
    EntityID mTarget;
    float mSpeed;
};

}  // namespace ECSEngine
