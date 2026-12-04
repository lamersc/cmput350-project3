#pragma once

// Adapted from the team's AI-assisted Project 2 systems. See ABOUT.TXT.
#include "LocationComponent.h"
#include "Timing.h"
#include "Scene.h"

namespace ECSEngine {

template <typename... Components>
class MovementSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("MovementSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        for (const auto& e : em) {
            EntityID id = e.GetID();
            if (!em.IsValid(id)) continue;
            if (!em.template HasComponent<LocationComponent>(id)) continue;
            if (!em.template HasComponent<MovementComponent>(id)) continue;

            LocationComponent& lc = em.template GetComponent<LocationComponent>(id);
            const MovementComponent& mc = em.template GetComponent<MovementComponent>(id);
            lc.loc.x += mc.velocity.x * kFixedDt;
            lc.loc.y += mc.velocity.y * kFixedDt;
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
