#include <iostream>
#include <SFML/Graphics.hpp>
#include "SpriteManager.h"

int main() {
    sf::RenderWindow w(sf::VideoMode({200, 200}), "t");
    ECSEngine::SpriteManager sm;
    const std::string sheet = "assets/spritesheet-tiles-default.png";
    auto a = sm.RegisterTexture(sheet, {{0, 0}, 16, 16});
    auto b = sm.RegisterTexture(sheet, {{16, 0}, 16, 16});
    auto c = sm.RegisterTexture(sheet, {{0, 0}, 16, 16});
    std::cout << sm.GetSprite(a).getTextureRect().position.x << " "
              << sm.GetSprite(b).getTextureRect().position.x << " " << (a == c) << "\n";
    sf::Image img = sm.GetTexture().copyToImage();
    std::cout << (int)img.getPixel({16, 0}).a << "\n";
    return 0;
}