#pragma once

// Adapted from the team's AI-assisted Project 2 systems. See ABOUT.TXT.
#include <algorithm>
#include "ScoreComponent.h"
#include "SpriteComponent.h"
#include "Scene.h"

namespace ECSEngine {

template <typename... Components>
class ScoreSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ScoreSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& em = scene->GetEntityManager();
        auto& scores = em.template GetComponentStorage<ScoreComponent>();
        for (size_t i = 0; i < scores.mStorage.size(); ++i) {
            if (!scores.mValid[i]) continue;
            const auto& score = scores.mStorage[i];
            int value = std::max(0, score.score);
            for (int digit = 2; digit >= 0; --digit) {
                EntityID id = score.digitID[digit];
                if (em.IsValid(id) && em.template HasComponent<SpriteComponent>(id)) {
                    em.template GetComponent<SpriteComponent>(id).textureID =
                        score.digitTextureID[value % 10];
                }
                value /= 10;
            }
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
