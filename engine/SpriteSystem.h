#pragma once

// Codex implementation following Labs 8, 9 and 11. See ABOUT.TXT.
#include <algorithm>
#include "LocationComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"

namespace ECSEngine {

template <typename... Components>
class SpriteSystem : public System<Components...> {
public:
    const std::string& GetName() const override {
        static std::string name("SpriteSystem");
        return name;
    }

    tSystemReturn Run(EngineView<Components...>*, SceneView<Components...>* scene) override {
        auto& entities = scene->GetEntityManager();
        auto& sprites = scene->GetSpriteManager();
        auto& camera = scene->GetWindowManager();
        auto window = camera.GetWindow();
        const Point2D origin = camera.WindowToWorld(Point2D{});

        struct Item { int layer; EntityID id; };
        std::vector<Item> items;
        for (const auto& entity : entities) {
            EntityID id = entity.GetID();
            auto* sprite = entities.template TryGetComponent<SpriteComponent>(id);
            if (sprite && entities.template HasComponent<LocationComponent>(id))
                items.push_back({sprite->layer, id});
        }
        std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
            return a.layer < b.layer;
        });

        sf::VertexArray batch(sf::PrimitiveType::Triangles);
        sf::RenderStates states(&sprites.GetTexture());
        for (const auto& item : items) {
            const auto& sprite = entities.template GetComponent<SpriteComponent>(item.id);
            const auto& loc = entities.template GetComponent<LocationComponent>(item.id).loc;
            SpriteID textureID = sprite.textureID;
            if (auto* animation = entities.template TryGetComponent<AnimationComponent>(item.id))
                textureID = animation->NextSprite(textureID);
            const sf::Sprite& source = sprites.GetSprite(textureID);

            Rect bounds = sprite.bounds;
            bounds.topLeft.x += loc.x;
            bounds.topLeft.y += loc.y;
            if (sprite.worldSpace) {
                bounds.topLeft.x = camera.WorldToWindow(bounds.topLeft.x - origin.x * sprite.parallax);
                bounds.topLeft.y = camera.WorldToWindow(bounds.topLeft.y - origin.y * sprite.parallax);
                bounds.width = camera.WorldToWindow(bounds.width);
                bounds.height = camera.WorldToWindow(bounds.height);
            }

            const auto* shader = scene->GetShaderManager().GetShader(sprite.shader);
            if (shader != states.shader && batch.getVertexCount()) {
                window->draw(batch, states);
                batch.clear();
            }
            states.shader = shader;
            AppendQuad(batch, bounds, source.getTextureRect(), source.getColor());
        }
        if (batch.getVertexCount()) window->draw(batch, states);
        return kContinue;
    }

private:
    static void AppendQuad(sf::VertexArray& batch, const Rect& bounds, const sf::IntRect& region,
                           sf::Color color) {
        const sf::Vector2f pos{bounds.topLeft.x, bounds.topLeft.y};
        const sf::Vector2f end = pos + sf::Vector2f{bounds.width, bounds.height};
        const sf::Vector2f uv(region.position);
        const sf::Vector2f uvEnd = uv + sf::Vector2f(region.size);
        const sf::Vertex tl{pos, color, uv};
        const sf::Vertex tr{{end.x, pos.y}, color, {uvEnd.x, uv.y}};
        const sf::Vertex bl{{pos.x, end.y}, color, {uv.x, uvEnd.y}};
        const sf::Vertex br{end, color, uvEnd};
        batch.append(tl);
        batch.append(tr);
        batch.append(bl);
        batch.append(bl);
        batch.append(tr);
        batch.append(br);
    }
};

}  // namespace ECSEngine
