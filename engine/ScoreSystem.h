#pragma once

#include "SystemManager.h"

namespace ECSEngine {

template <typename... Components>
class ScoreSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("ScoreSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>*) override { return kContinue; }
};

}  // namespace ECSEngine
