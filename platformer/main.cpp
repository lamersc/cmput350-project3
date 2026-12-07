#include <fstream>

#include "CameraSystem.h"
#include "CollisionComponent.h"
#include "CollisionLateSystem.h"
#include "CollisionSystem.h"
#include "ECSEngine.h"
#include "EntityManager.h"
#include "GravitySystem.h"
#include "InputComponent.h"
#include "InputSystem.h"
#include "LocationComponent.h"
#include "MathUtil.h"
#include "MovementSystem.h"
#include "ScoreComponent.h"
#include "ScoreSystem.h"
#include "SpawnComponent.h"
#include "SpawnSystem.h"
#include "SpriteComponent.h"
#include "SpriteManager.h"
#include "SpriteSystem.h"

#include <iostream>
#include "PressKeySystem.h"

std::string gResourcePath = "assets/";
#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent,       \
        ECSEngine::AnimationComponent
using Engine = ECSEngine::ECSEngine<COMPONENTS>;

void LoadMap(Engine&, const std::string&, const std::string&) {}

// ===== AI-ASSISTED (Claude): menu / game / pause scene builders =====
using View = ECSEngine::EngineView<COMPONENTS>;
using ScenePtr = View::ScenePtr;
using ECSEngine::Rect;
using ECSEngine::Point2D;

// Adds one sprite-only entity from the tiles sheet (col,row on the 64px grid).
static void AddTile(ECSEngine::SceneView<COMPONENTS>* s, int col, int row, float x, float y,
                    float size = 64.f) {
    ECSEngine::SpriteID id = s->GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png",
        Rect{{col * 64.f, row * 64.f}, 64.f, 64.f});
    auto& em = s->GetEntityManager();
    ECSEngine::EntityID e = em.CreateEntity("tile");
    em.AddComponent(e, ECSEngine::LocationComponent{Point2D(x, y)});
    ECSEngine::SpriteComponent sc;
    sc.textureID = id;
    sc.bounds = Rect{{0, 0}, size, size};
    em.AddComponent(e, sc);
}

static ScenePtr MakePauseScene(View* v) {
    auto s = v->MakeScene();
    AddTile(s.get(), 14, 6, 448, 300, 128);  // placeholder marker, adjust to taste
    auto& sm = s->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Escape, [](View* e) { e->PopScene(); }));  // resume
    return s;
}

static ScenePtr MakeGameScene(View* v) {
    auto s = v->MakeScene();
    for (int i = 0; i < 16; ++i) AddTile(s.get(), 6 + (i % 2), 3, i * 64.f, 600.f);  // grass floor
    auto& sm = s->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Escape, [](View* e) { e->AddScene(MakePauseScene(e)); }));  // pause
    return s;
}

static ScenePtr MakeMenuScene(View* v) {
    auto s = v->MakeScene();
    AddTile(s.get(), 0, 0, 448, 300, 128);  // placeholder title block
    auto& sm = s->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Space, [](View* e) {
            e->PopScene();                  // leave the menu
            e->AddScene(MakeGameScene(e));  // start the game
        }));
    return s;
}
// ===== end of scene builders =====

int main(int argc, char* argv[]) {
    if (argc >= 3 && argv[1] == std::string("-path")) {
        gResourcePath = argv[2];
    }

    if (!gResourcePath.empty() && gResourcePath.back() != '/') gResourcePath += '/';  // AI-ASSISTED (Claude)

    std::cout << "Usage: " << argv[0] << " [-path resource_path]\n";
    std::cout << "Using resource path: " << gResourcePath << "\n";

    Engine engine(1024, 768, "Dash");
    engine.AddScene(MakeMenuScene(&engine));
    engine.Run();
    return 0;
}