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


// AI-ASSISTED (Claude): lifetime documentation
/**
 * Registers sprites into a shared atlas texture.
 *  - GetSprite references stay valid until this manager is destroyed (unordered_map).
 *  - SpriteIDs are global (the atlas is shared between scenes), but GetSprite only
 *    works for IDs this manager registered, so each scene must register what it draws.
 *  - Registering the same path and rect again returns the same ID.
 *  - GetTexture is valid while the atlas (shared_ptr) is alive.
 *  - Source images stay in memory until the atlas is destroyed.
 *  - Atlas pixel coordinates are integers, with a 1px transparent gutter per sprite.
 */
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
