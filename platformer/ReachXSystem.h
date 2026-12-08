#pragma once
// AI-ASSISTED (Claude): runs an action once when an entity passes an x position
#include <functional>
#include "Scene.h"
#include "LocationComponent.h"

namespace ECSEngine {

/**
 * Calls the action once when the target's x reaches threshold (world units).
 * Use it for the level end. The action receives the EngineView, so it can
 * call AddScene/PopScene (deferred to end of frame). Does nothing if the
 * target was removed or has no LocationComponent.
 */
template <typename... Components>
class ReachXSystem : public System<Components...> {
public:
    using Action = std::function<void(EngineView<Components...>*)>;
    ReachXSystem(EntityID target, float threshold, Action action)
        : mTarget(target), mThreshold(threshold), mAction(std::move(action)) {}

    const std::string& GetName() const override {
        static std::string name("ReachXSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        if (mFired) return kContinue;
        auto& em = scene->GetEntityManager();
        if (!em.IsValid(mTarget)) return kContinue;
        auto* lc = em.template TryGetComponent<LocationComponent>(mTarget);
        if (lc && lc->loc.x >= mThreshold) {
            mFired = true;
            mAction(engine);
        }
        return kContinue;
    }

private:
    EntityID mTarget;
    float mThreshold;
    Action mAction;
    bool mFired = false;
};

}  // namespace ECSEngine