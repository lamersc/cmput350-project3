#include "ECSEngine.h"   // Project 2 note: systems need this included first
#include "SpriteSystem.h"

#include <iostream>
#include <SFML/Graphics.hpp>
#include "SpriteManager.h"
#include "ShaderManager.h"

template class ECSEngine::SpriteSystem<ECSEngine::LocationComponent,
                                       ECSEngine::SpriteComponent,
                                       ECSEngine::AnimationComponent>;

int main() {
    sf::RenderWindow w(sf::VideoMode({400, 400}), "t");
    ECSEngine::SpriteManager sm;
    auto a = sm.RegisterTexture("assets/spritesheet-tiles-default.png", {{0, 0}, 32, 32});
    sf::Sprite s = sm.GetSprite(a);
    s.setScale({10.f, 10.f});

    // AI-ASSISTED (Claude): shader test
    ECSEngine::ShaderManager shaders;
    shaders.RegisterShader("assets/shaders/pulse.frag", "pulse");
    sf::Shader* pulse = shaders.GetShader("pulse");
    sf::Clock clock;
    while (w.isOpen()) {
        while (auto e = w.pollEvent()) if (e->is<sf::Event::Closed>()) w.close();
        pulse->setUniform("texture", sf::Shader::CurrentTexture);
        pulse->setUniform("time", clock.getElapsedTime().asSeconds());
        w.clear(sf::Color(40, 40, 40));
        w.draw(s, pulse);
        w.display();
    }
}