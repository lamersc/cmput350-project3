#include "ECSEngine.h"   // Project 2 note: systems need this included first
#include "SpriteSystem.h"

#include <iostream>
#include <SFML/Graphics.hpp>
#include "SpriteManager.h"
#include "ShaderManager.h"

// AI-ASSISTED (Claude): SpriteSystem integration harness
using namespace ECSEngine;
using Eng = ::ECSEngine::ECSEngine<LocationComponent, SpriteComponent, AnimationComponent>;

struct CameraPan : System<LocationComponent, SpriteComponent, AnimationComponent> {
    float x = 400.f;
    tSystemReturn Run(EngineView<LocationComponent, SpriteComponent, AnimationComponent>*,
                      SceneView<LocationComponent, SpriteComponent, AnimationComponent>* scene) override {
        scene->GetWindowManager().SetWorldCenter(Point2D(x, 300.f));
        x += 2.f;
        return kContinue;
    }
    const std::string& GetName() const override { static std::string n("CameraPan"); return n; }
};

int main() {
    Eng engine(800, 600, "sprite test");
    auto scene = engine.MakeScene();
    const std::string sheet = "assets/spritesheet-tiles-default.png";
    SpriteID t0 = scene->GetSpriteManager().RegisterTexture(sheet, {{0, 0}, 32, 32});
    SpriteID t1 = scene->GetSpriteManager().RegisterTexture(sheet, {{32, 0}, 32, 32});
    scene->GetShaderManager().RegisterShader("assets/shaders/pulse.frag", "pulse");
    scene->GetShaderManager().RegisterShader("assets/shaders/colorcycle.frag", "colorcycle");

    auto& em = scene->GetEntityManager();
    const float par[3] = {0.2f, 0.5f, 1.0f};
    for (int layer = 0; layer < 3; ++layer)
        for (int i = 0; i < 40; ++i) {
            EntityID e = em.CreateEntity("bg");
            SpriteComponent sc;
            sc.textureID = (i % 2) ? t1 : t0;
            sc.bounds = Rect{{i * 80.f, 100.f + layer * 150.f}, 64, 64};
            sc.layer = layer;
            sc.parallax = par[layer];
            if (layer == 0) sc.shader = "colorcycle";
            em.AddComponent(e, sc);
        }
    EntityID hero = em.CreateEntity("hero");
    em.AddComponent(hero, LocationComponent{Point2D(400.f, 250.f)});
    SpriteComponent hs; hs.textureID = t0; hs.bounds = Rect{{0, 0}, 64, 64};
    hs.layer = 5; hs.parallax = 0.f; hs.shader = "pulse";
    em.AddComponent(hero, hs);
    AnimationComponent an; an.frames = {t0, t1}; an.ticksPerFrame = 20;
    em.AddComponent(hero, an);

    scene->GetSystemManager().AddSystem(std::make_unique<CameraPan>());
    scene->GetSystemManager().AddSystem(std::make_unique<SpriteSystem<LocationComponent, SpriteComponent, AnimationComponent>>());
    engine.AddScene(scene);
    engine.Run();
}