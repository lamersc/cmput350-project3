#pragma once
// AI-ASSISTED (Claude): centers the camera on one entity each frame
#include <algorithm>
#include "Scene.h"
#include "LocationComponent.h"

namespace ECSEngine {

/**
 * Sets the window's world center to the target's location, shifted right by
 * xOffset so the player sits left of screen center. Y is fixed.
 * Does nothing if the target was removed or has no LocationComponent.
 * Do not use together with CameraSystem in the same scene (both set the camera).
 */
template <typename... Components>
class FollowSystem : public System<Components...> {
public:
    explicit FollowSystem(EntityID target, float xOffset = 300.f)
        : mTarget(target), mOffset(xOffset) {}

    const std::string& GetName() const override {
        static std::string name("FollowSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        if (!em.IsValid(mTarget)) return kContinue;
        if (auto* lc = em.template TryGetComponent<LocationComponent>(mTarget)) {
            auto& window = scene->GetWindowManager();
            float halfWidth = window.WindowToWorld(window.GetWindowBounds().width) / 2.f;
            window.SetWorldCenter(Point2D(std::max(halfWidth, lc->loc.x + mOffset), 384.f));
        }
        return kContinue;
    }

private:
    EntityID mTarget;
    float mOffset;
};

}  // namespace ECSEngine