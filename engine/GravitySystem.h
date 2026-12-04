#pragma once

// Adapted from the team's AI-assisted Project 2 systems. See ABOUT.TXT.
#include "LocationComponent.h"
#include "Timing.h"
#include "Scene.h"

namespace ECSEngine {

template <typename... Components>
class GravitySystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("GravitySystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        for (const auto& e : em) {
            EntityID id = e.GetID();
            if (!em.IsValid(id)) continue;
            if (!em.template HasComponent<GravityComponent>(id)) continue;
            if (!em.template HasComponent<MovementComponent>(id)) continue;

            auto& gravity = em.template GetComponent<GravityComponent>(id);
            if (gravity.disabledTimer > 0) {
                --gravity.disabledTimer;
                continue;
            }
            auto& velocity = em.template GetComponent<MovementComponent>(id).velocity;
            velocity.x += gravity.acceleration.x * kFixedDt;
            velocity.y += gravity.acceleration.y * kFixedDt;
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
