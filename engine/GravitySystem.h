#pragma once

#include "SystemManager.h"

namespace ECSEngine {

template <typename... Components>
class GravitySystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("GravitySystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>*) override { return kContinue; }
};

}  // namespace ECSEngine
