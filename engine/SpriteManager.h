#pragma once

// Codex atlas adaptation of the Project 2 manager and Labs 8/11. See ABOUT.TXT.
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <unordered_map>

#include "MathUtil.h"
#include <SFML/Graphics/Image.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/Graphics/Texture.hpp>

namespace ECSEngine {

using SpriteID = size_t;

class SpriteAtlas {
public:
    explicit SpriteAtlas(unsigned int side = 4096) : mSide(side) {}
    SpriteAtlas(const SpriteAtlas&) = delete;
    SpriteAtlas& operator=(const SpriteAtlas&) = delete;

private:
    friend class SpriteManager;
    struct Region {
        SpriteID id;
        sf::IntRect bounds;
    };
    Region Register(const std::string& path, const Rect& sourceRect);

    unsigned int mSide;
    unsigned int mNextX = 0, mRowY = 0, mRowHeight = 0;
    sf::Texture mTexture;
    std::unordered_map<std::string, sf::Image> mImages;
    using RegionKey = std::tuple<std::string, int, int, int, int>;
    std::map<RegionKey, Region> mRegions;
};

class SpriteManager {
public:
    explicit SpriteManager(std::shared_ptr<SpriteAtlas> atlas = std::make_shared<SpriteAtlas>());
    SpriteManager(const SpriteManager&) = delete;
    SpriteManager& operator=(const SpriteManager&) = delete;

    [[nodiscard]] SpriteID RegisterTexture(const std::string& texturePath, const Rect& sourceRect);
    sf::Sprite& GetSprite(SpriteID id);
    const sf::Texture& GetTexture() const { return mAtlas->mTexture; }

private:
    std::shared_ptr<SpriteAtlas> mAtlas;
    std::unordered_map<SpriteID, sf::Sprite> mSprites;
};

}  // namespace ECSEngine
