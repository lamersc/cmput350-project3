#pragma once

// Adapted from the team's AI-assisted Project 2 systems. See ABOUT.TXT.
#include "CollisionComponent.h"
#include "LocationComponent.h"
#include "Scene.h"

namespace ECSEngine {

template <typename... Components>
class CollisionLateSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("CollisionLateSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        for (const auto& e : em) {
            EntityID id = e.GetID();
            if (!em.IsValid(id)) continue;
            if (!em.template HasComponent<LocationComponent>(id)) continue;
            if (!em.template HasComponent<CollisionComponent>(id)) continue;

            const LocationComponent& lc = em.template GetComponent<LocationComponent>(id);
            CollisionComponent& cc = em.template GetComponent<CollisionComponent>(id);

            cc.previousCollisionBox = Rect{
                {lc.loc.x + cc.collisionBox.topLeft.x, lc.loc.y + cc.collisionBox.topLeft.y},
                cc.collisionBox.width,
                cc.collisionBox.height};
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
