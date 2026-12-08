// Codex implementation of the course atlas and region registration. See ABOUT.TXT.

#include "SpriteManager.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace ECSEngine {

// AI-ASSISTED (Claude): 1px transparent gutter after every sprite
static constexpr unsigned int kGutter = 1;

static int Pixel(float value) {
    if (!(value >= 0 && static_cast<double>(value) <= std::numeric_limits<int>::max()) ||
        std::floor(value) != value)
        throw std::invalid_argument("Sprite regions use nonnegative integer pixel coordinates");
    return static_cast<int>(value);
}

SpriteAtlas::Region SpriteAtlas::Register(const std::string& path, const Rect& sourceRect) {
    const sf::IntRect source({Pixel(sourceRect.topLeft.x), Pixel(sourceRect.topLeft.y)},
                             {Pixel(sourceRect.width), Pixel(sourceRect.height)});
    const sf::Vector2u size(source.size);
    if (!size.x || !size.y) throw std::invalid_argument("Empty sprite region");
    RegionKey key{path, source.position.x, source.position.y, source.size.x, source.size.y};
    auto existing = mRegions.find(key);
    if (existing != mRegions.end()) return existing->second;

    auto [image, inserted] = mImages.try_emplace(path);
    if (inserted && !image->second.loadFromFile(path)) {
        mImages.erase(image);
        throw std::runtime_error("Failed to load sprite image: " + path);
    }
    const auto imageSize = image->second.getSize();
    if (static_cast<unsigned>(source.position.x) + size.x > imageSize.x ||
        static_cast<unsigned>(source.position.y) + size.y > imageSize.y)
        throw std::out_of_range("Sprite region outside image: " + path);

    const unsigned int side = std::min(mSide, sf::Texture::getMaximumSize());
    
    
    // AI-ASSISTED (Claude): reserve size + gutter so neighbours can't bleed when scaled
    if (size.x + kGutter > side || size.y + kGutter > side)
        throw std::length_error("Sprite exceeds atlas size");
    const bool newRow = size.x + kGutter > side - mNextX;
    const unsigned int x = newRow ? 0 : mNextX;
    const unsigned int y = newRow ? mRowY + mRowHeight : mRowY;
    if (size.y + kGutter > side - y) throw std::length_error("Sprite atlas is full");

    sf::Image pixels(size);
    if (!pixels.copy(image->second, {0, 0}, source))
        throw std::runtime_error("Failed to copy sprite region: " + path);
    
        // AI-ASSISTED (Claude): clear atlas so gutters are really transparent
    if (!mTexture.getSize().x) {
        if (!mTexture.resize({side, side}))
            throw std::runtime_error("Failed to allocate sprite atlas");
        mTexture.update(sf::Image(sf::Vector2u{side, side}, sf::Color::Transparent));
        mTexture.setSmooth(false);  // AI-ASSISTED (Claude): keep scaled pixel art crisp
    }

    // AI-ASSISTED (Claude): restored; copies this sprite's pixels into the atlas at (x, y)
    mTexture.update(pixels, {x, y});

    Region region{mRegions.size(), {{static_cast<int>(x), static_cast<int>(y)}, source.size}};
    mRegions.emplace(std::move(key), region);
    mNextX = x + size.x + kGutter;
    mRowY = y;
    mRowHeight = newRow ? size.y + kGutter : std::max(mRowHeight, size.y + kGutter);
    return region;
}

SpriteManager::SpriteManager(std::shared_ptr<SpriteAtlas> atlas) : mAtlas(std::move(atlas)) {
    if (!mAtlas) throw std::invalid_argument("SpriteManager requires an atlas");
}

SpriteID SpriteManager::RegisterTexture(const std::string& texturePath, const Rect& sourceRect) {
    const auto region = mAtlas->Register(texturePath, sourceRect);
    mSprites.try_emplace(region.id, mAtlas->mTexture, region.bounds);
    return region.id;
}

sf::Sprite& SpriteManager::GetSprite(SpriteID id) { return mSprites.at(id); }

}  // namespace ECSEngine
