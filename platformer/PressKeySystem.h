#pragma once
// AI-ASSISTED (Claude): "press a key to do X" system for menu/pause/end scenes
#include <cassert>
#include <functional>
#include <SFML/Window/Keyboard.hpp>
#include "Scene.h"

namespace ECSEngine {

template <typename... Components>
class PressKeySystem : public System<Components...> {
public:
    using Action = std::function<void(EngineView<Components...>*)>;

    PressKeySystem(sf::Keyboard::Scancode key, Action action)
        : mKey(static_cast<size_t>(key)), mAction(std::move(action)) {
        assert(mKey < sf::Keyboard::ScancodeCount);  // rejects Scancode::Unknown (-1)
    }

    const std::string& GetName() const override {
        static std::string name("PressKeySystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>*) override {
        const FrameInput& in = engine->GetInput();
        if (in.keydown[mKey] && !in.lastKeydown[mKey]) mAction(engine);
        return kContinue;
    }

private:
    size_t mKey;
    Action mAction;
};

}  // namespace ECSEngine