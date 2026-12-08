#pragma once

// Codex implementation following Labs 8, 9 and 11. See ABOUT.TXT.
#include <algorithm>
#include "LocationComponent.h"
#include "Scene.h"
#include "SpriteComponent.h"
#include "Timing.h"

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

    // (ai disclosure): inherited from chatgpt optimization run
    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) override {
        auto& entities = scene->GetEntityManager();
        auto& sprites = scene->GetSpriteManager();
        auto& shaders = scene->GetShaderManager();
        auto& camera = scene->GetWindowManager();
        auto window = camera.GetWindow();
        const bool render = !engine || engine->IsRenderTick();
        const Point2D origin = render ? camera.WindowToWorld(Point2D{}) : Point2D{};
        const auto view = window->getView().getInverseTransform().transformRect({{-1.f, -1.f}, {2.f, 2.f}});

        mVisible.clear();
        for (const auto& entity : entities) {
            EntityID id = entity.GetID();
            const auto* sprite = entities.template TryGetComponent<SpriteComponent>(id);
            if (!sprite) continue;
            SpriteID textureID = sprite->textureID;
            if (auto* animation = entities.template TryGetComponent<AnimationComponent>(id))
                textureID = animation->NextSprite(textureID);
            if (!render) continue;

            Rect bounds = sprite->bounds;
            if (const auto* location = entities.template TryGetComponent<LocationComponent>(id)) {
                bounds.topLeft.x += location->loc.x;
                bounds.topLeft.y += location->loc.y;
            }
            if (sprite->worldSpace) {
                bounds.topLeft.x = camera.WorldToWindow(bounds.topLeft.x - origin.x * sprite->parallax);
                bounds.topLeft.y = camera.WorldToWindow(bounds.topLeft.y - origin.y * sprite->parallax);
                bounds.width = camera.WorldToWindow(bounds.width);
                bounds.height = camera.WorldToWindow(bounds.height);
            }

            sf::FloatRect box({bounds.topLeft.x, bounds.topLeft.y}, {bounds.width, bounds.height});
            if (sprite->rotation != sf::Angle::Zero) {
                sf::Transform turn;
                turn.rotate(sprite->rotation, box.getCenter());
                box = turn.transformRect(box);
            }
            if (!view.findIntersection(box) &&
                (sprite->shader.empty() || !shaders.CanMoveVertices(sprite->shader))) continue;
            mVisible.push_back({sprite, id, textureID, bounds});
        }

        std::sort(mVisible.begin(), mVisible.end(), [](const Item& a, const Item& b) {
            if (a.sprite->layer != b.sprite->layer) return a.sprite->layer < b.sprite->layer;
            return a.id < b.id;
        });

        mBatch.clear();
        sf::RenderStates states(&sprites.GetTexture());
        for (const auto& item : mVisible) {
            const auto& sprite = *item.sprite;
            const auto& source = sprites.GetSprite(item.textureID);
            // AI-ASSISTED (Claude): bind atlas + time uniform when the shader changes
            sf::Shader* shader = shaders.GetShader(sprite.shader);
            if (shader != states.shader) {
                if (mBatch.getVertexCount()) { window->draw(mBatch, states); mBatch.clear(); }
                states.shader = shader;
                if (shader) {
                    shader->setUniform("texture", sf::Shader::CurrentTexture);
                    shader->setUniform("time", mTime);
                }
            }
            AppendQuad(mBatch, item.bounds, source.getTextureRect(), source.getColor(), sprite.rotation);
        }
        if (mBatch.getVertexCount()) window->draw(mBatch, states);

        mTime += kFixedDt;  // AI-ASSISTED (Claude): matches the fixed 1/60 dt
        return kContinue;
    }

private:
    struct Item {
        const SpriteComponent* sprite;
        EntityID id;
        SpriteID textureID;
        Rect bounds;
    };

    std::vector<Item> mVisible;
    sf::VertexArray mBatch{sf::PrimitiveType::Triangles};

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
