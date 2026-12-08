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
#include "AutoRunSystem.h"
#include "FollowSystem.h"
#include "ReachXSystem.h"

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

/**
 * Creates a sprite entity from the tiles sheet and returns its ID.
 *
 * @param s    scene to add to. The sprite is registered in THIS scene's
 *             SpriteManager, because SpriteIDs only work in the manager that
 *             registered them. The atlas is shared, so a repeated region is
 *             stored once.
 * @param col,row  tile position on the sheet's 64 px grid, counted from 0.
 * @param x,y  world position of the entity's top-left corner.
 * @param size draw size in world units (the source tile is 64x64).
 * @return the new entity, so callers can add more components.
 * @throws std::runtime_error if the sheet fails to load (path built from gResourcePath).
 */
static ECSEngine::EntityID AddTile(ECSEngine::SceneView<COMPONENTS>* s, int col, int row,
                                   float x, float y, float size = 64.f) {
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
    return e;
}


// AI-ASSISTED (Claude): death on touching a damaging entity
static ScenePtr MakeGameScene(View* v);

// AI-ASSISTED (Claude): win scene; Space returns to the menu
static ScenePtr MakeMenuScene(View* v);

static ScenePtr MakeWinScene(View* v) {
    auto s = v->MakeScene();
    AddTile(s.get(), 14, 6, 448, 300, 128);  // placeholder flag, swap for a real sign later
    auto& sm = s->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Space, [](View* e) {
            e->PopScene();
            e->AddScene(MakeMenuScene(e));
        }));
    return s;
}

/** Restarts the game scene when two overlapping dynamic entities include one with doesDamage. */
struct DeathHandler : ECSEngine::DynamicContactHandler<COMPONENTS> {
    void OnContact(View* engine, ECSEngine::SceneView<COMPONENTS>* scene,
                   ECSEngine::EntityID a, ECSEngine::EntityID b) override {
        auto& em = scene->GetEntityManager();
        auto* ca = em.TryGetComponent<ECSEngine::CollisionComponent>(a);
        auto* cb = em.TryGetComponent<ECSEngine::CollisionComponent>(b);
        if ((ca && ca->doesDamage) || (cb && cb->doesDamage)) {
            engine->PopScene();
            engine->AddScene(MakeGameScene(engine));
        }
    }
};

// AI-ASSISTED (Claude): background tile on a parallax layer, optionally shaded
static void AddBgTile(ECSEngine::SceneView<COMPONENTS>* s, int col, int row, float x, float y,
                      int layer, float parallax, const std::string& shader = "") {
    ECSEngine::EntityID e = AddTile(s, col, row, x, y);
    auto& sc = s->GetEntityManager().GetComponent<ECSEngine::SpriteComponent>(e);
    sc.layer = layer;        // negative = drawn behind the floor and player (layer 0)
    sc.parallax = parallax;  // 1.0 = moves with the world, smaller = slower
    sc.shader = shader;
}


/**
 * Pause scene. Draws only its own sprites (the engine renders just the top
 * scene). Escape pops it, which resumes the scene underneath.
 */
static ScenePtr MakePauseScene(View* v) {
    auto s = v->MakeScene();
    AddTile(s.get(), 14, 6, 448, 300, 128);  // placeholder marker
    auto& sm = s->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Escape, [](View* e) { e->PopScene(); }));
    return s;
}

/**
 * Gameplay scene: a grass floor with static collision boxes and a player
 * entity that falls under gravity (px/s^2, +y is down). System order matters:
 * CollisionLate stores last frame's boxes, then input, gravity, movement,
 * collision, score, camera, and drawing last. Escape pushes the pause scene.
 */
static ScenePtr MakeGameScene(View* v) {
    auto s = v->MakeScene();
    auto& em = s->GetEntityManager();

    // AI-ASSISTED (Claude): register shaders, build 3 parallax layers
    s->GetShaderManager().RegisterShader(gResourcePath + "shaders/pulse.frag", "pulse");
    s->GetShaderManager().RegisterShader(gResourcePath + "shaders/colorcycle.frag", "colorcycle");
    const float par[3] = {0.2f, 0.5f, 0.8f};
    for (int layer = 0; layer < 3; ++layer) {
        for (int i = 0; i < 70; ++i) {
            AddBgTile(s.get(), 4, 1, i * 64.f, 100.f + layer * 150.f, layer - 3, par[layer], layer == 0 ? "colorcycle" : "");
        }
    }

    const int kFloorTiles = 200;                       // 200 * 64 = 12800 px of floor
    const float kLevelEnd = (kFloorTiles - 8) * 64.f;  // finish line just before the floor ends
    //floor
    for (int i = 0; i < kFloorTiles; ++i) {  // floor: static, so the player lands on it
        ECSEngine::EntityID f = AddTile(s.get(), 6 + (i % 2), 3, i * 64.f, 600.f);
        ECSEngine::CollisionComponent cc;
        cc.staticEntity = 1;
        cc.collisionBox = Rect{{0, 0}, 64.f, 64.f};
        em.AddComponent(f, cc);
    }

    // spikes: a single spike every 700 px, and a double spike every 3rd one
    for (int k = 0; k < 16; ++k) {
        float x = 900.f + k * 700.f;
        int count = (k % 3 == 2) ? 2 : 1;
        for (int j = 0; j < count; ++j) {
            ECSEngine::EntityID sp = AddTile(s.get(), 10, 8, x + j * 48.f, 536.f);
            ECSEngine::CollisionComponent sc2;
            sc2.doesDamage = 1;
            sc2.collisionBox = Rect{{16, 24}, 32.f, 40.f};
            em.AddComponent(sp, sc2);
        }
    }

    ECSEngine::EntityID p = AddTile(s.get(), 12, 2, 128.f, 200.f);  // player (face tile)
    em.AddComponent(p, ECSEngine::MovementComponent{Point2D(0.f, 0.f)});
    em.AddComponent(p, ECSEngine::GravityComponent(Point2D(0.f, 2000.f)));

    em.GetComponent<ECSEngine::SpriteComponent>(p).shader = "pulse";

    ECSEngine::CollisionComponent pc;
    pc.collisionBox = Rect{{0, 0}, 64.f, 64.f};
    em.AddComponent(p, pc);

    auto& sm = s->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::AutoRunSystem<COMPONENTS>>(p, 300.f));

    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>(std::make_unique<DeathHandler>()));
    
    sm.AddSystem(std::make_unique<ECSEngine::ReachXSystem<COMPONENTS>>(p, kLevelEnd, [](View* e) {
        e->PopScene();
        e->AddScene(MakeWinScene(e));
    }));
    
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    
    
    //sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::FollowSystem<COMPONENTS>>(p));
    
    
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Escape, [](View* e) {
            e->AddScene(MakePauseScene(e));
        }));
    return s;
}

/**
 * Menu scene. Space pops the menu and pushes a fresh game scene. Both calls
 * are deferred to the end of the frame, so the game starts next frame.
 */
static ScenePtr MakeMenuScene(View* v) {
    auto s = v->MakeScene();
    AddTile(s.get(), 0, 0, 448, 300, 128);  // placeholder title block
    auto& sm = s->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Space, [](View* e) {
            e->PopScene();
            e->AddScene(MakeGameScene(e));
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