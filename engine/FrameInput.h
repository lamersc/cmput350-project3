#pragma once

// Codex adaptation of Project 2 event sampling. See ABOUT.TXT.
#include <bitset>
#include <vector>
#include <SFML/Graphics/RenderWindow.hpp>
#include <SFML/Window/Event.hpp>

namespace ECSEngine {

struct FrameInput {
    std::bitset<sf::Keyboard::ScancodeCount> keydown, lastKeydown;
    std::vector<sf::Event> events;

    void Poll(sf::RenderWindow& window) {
        lastKeydown = keydown;
        events.clear();
        while (auto event = window.pollEvent()) {
            events.push_back(*event);
            if (event->is<sf::Event::Closed>()) {
                window.close();
                break;
            }
            if (const auto* resize = event->getIf<sf::Event::Resized>()) {
                if (resize->size.x && resize->size.y) {
                    window.setView(sf::View(sf::FloatRect({0, 0}, sf::Vector2f(resize->size))));
                }
            } else if (event->is<sf::Event::FocusLost>()) {
                keydown.reset();
            } else if (const auto* press = event->getIf<sf::Event::KeyPressed>()) {
                SetKey(press->scancode, true);
            } else if (const auto* release = event->getIf<sf::Event::KeyReleased>()) {
                SetKey(release->scancode, false);
            }
        }
    }

private:
    void SetKey(sf::Keyboard::Scancode code, bool pressed) {
        const auto bit = static_cast<size_t>(code);
        if (bit < keydown.size()) keydown.set(bit, pressed);
    }
};

}  // namespace ECSEngine
