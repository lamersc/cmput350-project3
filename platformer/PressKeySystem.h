#pragma once
// AI-ASSISTED (Claude): "press a key to do X" system for menu/pause/end scenes
/**
 * Runs an action once each time a key goes from up to down.
 *
 * Usage: add it to a scene's SystemManager with the key and a callback, e.g.
 *   PressKeySystem<COMPONENTS>(sf::Keyboard::Scancode::Space, [](auto* engine) {...});
 *
 * Behaviour:
 *  - Fires on the press edge only (keydown now, not keydown last frame), so a
 *    held key fires once and does not retrigger in the next scene.
 *  - The callback receives the EngineView, so it can call AddScene/PopScene.
 *    Those calls take effect at the end of the frame, not immediately.
 *  - The key must be a real scancode; Scancode::Unknown trips an assert.
 *  - Reads input only through engine->GetInput(); it never touches entities.
 */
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