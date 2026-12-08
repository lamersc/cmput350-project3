#pragma once

// AI-ASSISTED (Claude): draws one centered line of text in screen pixels
#include <stdexcept>
#include <string>

#include <SFML/Graphics/Font.hpp>
#include <SFML/Graphics/Text.hpp>

#include "Scene.h"

namespace ECSEngine {

/**
 * Draws one line of text, horizontally centered on centerX, with its top at y.
 * Positions are window pixels, not world units, so the text ignores the camera.
 * The system owns its font, so the text stays valid as long as the system exists.
 *
 * @throws std::runtime_error if the font file cannot be opened.
 */
template <typename... Components>
class TextSystem : public System<Components...> {
public:
    TextSystem(const std::string& fontPath, const std::string& message, unsigned size,
               float centerX, float y)
        : mFont(LoadFont(fontPath)), mText(mFont, message, size) {
        mText.setOutlineColor(sf::Color::Black);
        mText.setOutlineThickness(2.f);
        const sf::FloatRect b = mText.getLocalBounds();
        mText.setOrigin({b.position.x + b.size.x / 2.f, 0.f});  // origin = middle of the text
        mText.setPosition({centerX, y});
    }

    const std::string& GetName() const override {
        static std::string name("TextSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        // (ai disclosure): inherited from chatgpt optimization run
        if (!engine || engine->IsRenderTick()) scene->GetWindowManager().GetWindow()->draw(mText);
        return kContinue;
    }

private:
    static sf::Font LoadFont(const std::string& path) {
        sf::Font font;
        if (!font.openFromFile(path)) throw std::runtime_error("Cannot open font: " + path);
        return font;
    }

    sf::Font mFont;  // declared before mText because mText holds a reference to it
    sf::Text mText;
};

}  // namespace ECSEngine
