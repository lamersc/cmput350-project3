#pragma once

// AI-ASSISTED (Claude): dust particles behind the player, reused from a fixed pool
#include <algorithm>
#include <string>
#include <vector>

#include "CollisionComponent.h"
#include "LocationComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "Timing.h"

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
        const auto* player = em.template TryGetComponent<LocationComponent>(mPlayer);
        const auto* collision = em.template TryGetComponent<CollisionComponent>(mPlayer);
        if (mEmitIn > 0) --mEmitIn;
        if (player && collision && collision->onGround && mEmitIn == 0) {
            const Rect& box = collision->collisionBox;
            float left = player->loc.x + box.topLeft.x;
            float dx = left - collision->previousCollisionBox.topLeft.x;
            if (dx != 0.f) {
                Particle& p = mPool[mNext];
                auto& start = em.template GetComponent<LocationComponent>(p.id).loc;
                start = {dx > 0.f ? left - 8.f : left + box.width,
                         player->loc.y + box.topLeft.y + box.height - 10.f};
                p.life = kLifetime;
                p.vx = dx > 0.f ? -45.f : 45.f;
                p.vy = -45.f - 12.f * (mNext % 3);
                mNext = (mNext + 1) % mPool.size();
                mEmitIn = 4;
            }
        }
        for (auto& p : mPool) {
            if (p.life <= 0.f) continue;
            auto& pos = em.template GetComponent<LocationComponent>(p.id).loc;
            auto& bounds = em.template GetComponent<SpriteComponent>(p.id).bounds;
            pos.x += p.vx * kFixedDt;
            pos.y += p.vy * kFixedDt;
            p.vy += 110.f * kFixedDt;
            p.life = std::max(0.f, p.life - kFixedDt);
            bounds.width = bounds.height = 10.f * p.life / kLifetime;
        }
        return kContinue;
    }

private:
    static constexpr int kPoolSize = 30;
    static constexpr float kLifetime = 0.4f;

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
    size_t mNext = 0;
    int mEmitIn = 0;
};

}  // namespace ECSEngine
