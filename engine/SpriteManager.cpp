// Codex implementation of the course atlas and region registration. See ABOUT.TXT.
#include "SpriteManager.h"

#include <algorithm>
#include <cmath>
#include <limits>
#include <stdexcept>

namespace ECSEngine {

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
    if (size.x > side || size.y > side) throw std::length_error("Sprite exceeds atlas size");
    const bool newRow = size.x > side - mNextX;
    const unsigned int x = newRow ? 0 : mNextX;
    const unsigned int y = newRow ? mRowY + mRowHeight : mRowY;
    if (size.y > side - y) throw std::length_error("Sprite atlas is full");

    sf::Image pixels(size);
    if (!pixels.copy(image->second, {0, 0}, source))
        throw std::runtime_error("Failed to copy sprite region: " + path);
    if (!mTexture.getSize().x && !mTexture.resize({side, side}))
        throw std::runtime_error("Failed to allocate sprite atlas");
    mTexture.update(pixels, {x, y});

    Region region{mRegions.size(), {{static_cast<int>(x), static_cast<int>(y)}, source.size}};
    mRegions.emplace(std::move(key), region);
    mNextX = x + size.x;
    mRowY = y;
    mRowHeight = newRow ? size.y : std::max(mRowHeight, size.y);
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
