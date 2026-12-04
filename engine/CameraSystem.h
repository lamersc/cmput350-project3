#pragma once

// Adapted from the team's AI-assisted Project 2 systems. See ABOUT.TXT.
#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "Scene.h"

namespace ECSEngine {

template <typename... Components>
class CameraSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name = "CameraSystem";
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& wm = scene->GetWindowManager();
        for (const auto& entity : em) {
            EntityID id = entity.GetID();
            if (!em.IsValid(id) || !em.template HasComponent<CameraComponent>(id)) continue;
            auto& camera = em.template GetComponent<CameraComponent>(id);
            wm.SetWorldScale(camera.worldUnitsPerPixel);
            wm.SetWorldCenter(camera.position);
            Point2D trackedPosition;
            bool following = false;
            float hardLeft = camera.hardExclusion.topLeft.x;
            float hardRight = hardLeft + camera.hardExclusion.width;
            if (auto* follower = em.template TryGetComponent<CameraFollower>(id)) {
                EntityID target = follower->entityID;
                if (auto* location = em.template TryGetComponent<LocationComponent>(target)) {
                    Point2D position = location->loc;
                    if (auto* collision = em.template TryGetComponent<CollisionComponent>(target)) {
                        position.x += collision->collisionBox.topLeft.x + collision->collisionBox.width / 2.f;
                    } else if (auto* sprite = em.template TryGetComponent<SpriteComponent>(target)) {
                        position.x += sprite->bounds.topLeft.x + sprite->bounds.width / 2.f;
                    }
                    trackedPosition = position;
                    following = true;
                    float x = wm.WorldToWindow(position).x;
                    float softLeft = camera.softExclusion.topLeft.x;
                    float softRight = softLeft + camera.softExclusion.width;
                    float adjustment = 0;
                    if (x < hardLeft) adjustment = x - hardLeft;
                    else if (x > hardRight) adjustment = x - hardRight;
                    else if (x < softLeft) {
                        adjustment = x - softLeft;
                        if (adjustment < -0.01f) adjustment *= camera.speed;
                    } else if (x > softRight) {
                        adjustment = x - softRight;
                        if (adjustment > 0.01f) adjustment *= camera.speed;
                    }
                    camera.position.x += wm.WindowToWorld(adjustment);
                }
            }
            Point2D center = camera.position;
            if (auto* shake = em.template TryGetComponent<CameraShake>(id)) {
                if (shake->frameLimit > 0) {
                    float direction = shake->frameLimit % 2 == 0 ? 1.f : -1.f;
                    center.x += direction * shake->offset.x;
                    center.y += direction * shake->offset.y;
                    --shake->frameLimit;
                }
            }
            wm.SetWorldCenter(center);
            if (following) {
                float x = wm.WorldToWindow(trackedPosition).x;
                if (x < hardLeft) center.x += wm.WindowToWorld(x - hardLeft);
                else if (x > hardRight) center.x += wm.WindowToWorld(x - hardRight);
                wm.SetWorldCenter(center);
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
