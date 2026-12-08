#pragma once

// AI-ASSISTED (Claude): dust particles behind the player, reused from a fixed pool
#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "LocationComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"

namespace ECSEngine {

/**
 * Emits small dust squares behind the player, like Geometry Dash.
 * Creates kPoolSize particle entities on the first Run and reuses them,
 * so no entities are created or destroyed during play.
 *
 * @param player entity the dust follows (needs Location + Collision).
 * @param sprite SpriteID from THIS scene's SpriteManager, used for each dust square.
 */
template <typename... Components>
class ParticleSystem : public System<Components...> {
public:
    ParticleSystem(EntityID player, SpriteID sprite) : mPlayer(player), mSprite(sprite) {}

    const std::string& GetName() const override {
        static std::string name("ParticleSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        if (mPool.empty()) CreatePool(em);
        return kContinue;
    }

private:
    static constexpr int kPoolSize = 30;

    struct Particle {
        EntityID id;
        float vx = 0.f, vy = 0.f;  // velocity in px/s
        float life = 0.f;          // seconds left; 0 means unused
    };

    /** Makes the invisible (0x0) particle entities. */
    void CreatePool(EntityManager<Components...>& em) {
        for (int i = 0; i < kPoolSize; ++i) {
            EntityID e = em.CreateEntity("particle");
            em.AddComponent(e, LocationComponent{Point2D(0.f, 0.f)});
            SpriteComponent sc;
            sc.textureID = mSprite;
            sc.bounds = Rect{{0, 0}, 0.f, 0.f};
            sc.layer = -1;  // behind the player and floor
            em.AddComponent(e, sc);
            mPool.push_back({e});
        }
    }

    EntityID mPlayer;
    SpriteID mSprite;
    std::vector<Particle> mPool;
};

}  // namespace ECSEngine