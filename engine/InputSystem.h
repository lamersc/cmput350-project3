#pragma once

#include "Keyboard.h"
#include "InputComponent.h"
#include "Scene.h"

namespace ECSEngine {

const float kMaxRunVelocity = 15;
const float kDashVelocity = 50;
const float kJumpVelocity = 25;
const float kGroundRunAcceleration = 5;
const float kAirRunAcceleration = 4;
const float kDashInterval = 25;

template <typename... Components>
class InputSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("InputSystem");
        return name;
    }

    // Codex port of the Project 2 input component update.
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& inputs = scene->GetEntityManager().template GetComponentStorage<InputComponent>();
        const auto& frame = engine->GetInput();
        for (size_t i = 0; i < inputs.mStorage.size(); ++i) {
            if (!inputs.mValid[i]) continue;
            inputs.mStorage[i].lastKeydown = frame.lastKeydown;
            inputs.mStorage[i].keydown = frame.keydown;
        }
        return kContinue;
    }
};

}  // namespace ECSEngine
