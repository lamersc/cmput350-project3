#pragma once

// Codex implementation following Labs 8, 9 and 11. See ABOUT.TXT.
#include <algorithm>
#include "LocationComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"

#include <vector>
#include <SFML/Graphics/VertexArray.hpp>
#include <SFML/Graphics/Shader.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/Graphics/Transform.hpp>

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
            if (sprite) items.push_back({sprite->layer, id});
        }
        std::stable_sort(items.begin(), items.end(), [](const Item& a, const Item& b) {
            return a.layer < b.layer;
        });

        sf::VertexArray batch(sf::PrimitiveType::Triangles);
        sf::RenderStates states(&sprites.GetTexture());
        for (const auto& item : items) {
            const auto& sprite = entities.template GetComponent<SpriteComponent>(item.id);
            SpriteID textureID = sprite.textureID;
            if (auto* animation = entities.template TryGetComponent<AnimationComponent>(item.id))
                textureID = animation->NextSprite(textureID);
            const sf::Sprite& source = sprites.GetSprite(textureID);

            Rect bounds = sprite.bounds;
            if (const auto* location = entities.template TryGetComponent<LocationComponent>(item.id)) {
                bounds.topLeft.x += location->loc.x;
                bounds.topLeft.y += location->loc.y;
            }
            if (sprite.worldSpace) {
                bounds.topLeft.x = camera.WorldToWindow(bounds.topLeft.x - origin.x * sprite.parallax);
                bounds.topLeft.y = camera.WorldToWindow(bounds.topLeft.y - origin.y * sprite.parallax);
                bounds.width = camera.WorldToWindow(bounds.width);
                bounds.height = camera.WorldToWindow(bounds.height);
            }

            // AI-ASSISTED (Claude): bind atlas + time uniform when the shader changes
            sf::Shader* shader = scene->GetShaderManager().GetShader(sprite.shader);
            if (shader != states.shader) {
                if (batch.getVertexCount()) { window->draw(batch, states); batch.clear(); }
                states.shader = shader;
                if (shader) {
                    shader->setUniform("texture", sf::Shader::CurrentTexture);
                    shader->setUniform("time", mTime);
                }
            }
            AppendQuad(batch, bounds, source.getTextureRect(), source.getColor(), sprite.rotation);
        }
        if (batch.getVertexCount()) window->draw(batch, states);

        mTime += 1.f / 60.f;  // AI-ASSISTED (Claude): matches the fixed 1/60 dt
        return kContinue;
    }

private:
    static void AppendQuad(sf::VertexArray& batch, const Rect& bounds, const sf::IntRect& region,
                           sf::Color color, sf::Angle rotation) {
        const sf::Vector2f pos{bounds.topLeft.x, bounds.topLeft.y};
        const sf::Vector2f end = pos + sf::Vector2f{bounds.width, bounds.height};
        const sf::Vector2f uv(region.position);
        const sf::Vector2f uvEnd = uv + sf::Vector2f(region.size);
        sf::Vertex tl{pos, color, uv};
        sf::Vertex tr{{end.x, pos.y}, color, {uvEnd.x, uv.y}};
        sf::Vertex bl{{pos.x, end.y}, color, {uv.x, uvEnd.y}};
        sf::Vertex br{end, color, uvEnd};
        if (rotation != sf::Angle::Zero) {
            sf::Transform turn;
            turn.rotate(rotation, (pos + end) / 2.f);
            tl.position = turn.transformPoint(tl.position);
            tr.position = turn.transformPoint(tr.position);
            bl.position = turn.transformPoint(bl.position);
            br.position = turn.transformPoint(br.position);
        }
        batch.append(tl);
        batch.append(tr);
        batch.append(bl);
        batch.append(bl);
        batch.append(tr);
        batch.append(br);
    }

    // AI-ASSISTED (Claude): running time passed to shaders as the "time" uniform
    float mTime = 0.f;
};

}  // namespace ECSEngine
