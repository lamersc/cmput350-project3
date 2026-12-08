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
#include "ParticleSystem.h"
#include "TextSystem.h"

std::string gResourcePath = "assets/";
int gLives = 3;  // AI-ASSISTED (Claude): lives left; outside the scene so it survives restarts
const std::string kFontFile = "Kenney Future Narrow.ttf";  // AI-ASSISTED (Claude): font in assets/, from Kenney (CC0)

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

static ScenePtr MakeGameOverScene(View* v);

static ScenePtr MakeWinScene(View* v) {
    auto s = v->MakeScene();
    auto& sm = s->GetSystemManager();
    
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "YOU WIN!", 96, 512.f, 250.f));
    
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "Press SPACE for the main menu", 32, 512.f, 400.f));
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Space, [](View* e) {
            e->PopScene();
            e->AddScene(MakeMenuScene(e));
        }));
    return s;
}

/** Restarts the game scene when two overlapping dynamic entities include one with doesDamage. */
struct DeathHandler : ECSEngine::DynamicContactHandler<COMPONENTS> {
    explicit DeathHandler(ECSEngine::EntityID runner) : player(runner) {}
    ECSEngine::EntityID player;

    void OnContact(View* engine, ECSEngine::SceneView<COMPONENTS>* scene,
                   ECSEngine::EntityID a, ECSEngine::EntityID b) override {
        auto& em = scene->GetEntityManager();
        if (a != player && b != player) return;
        auto& hazard = em.GetComponent<ECSEngine::CollisionComponent>(a == player ? b : a);
        if (hazard.doesDamage) {
            em.RemoveEntity(player);
            --gLives;
            engine->PopScene();
            engine->AddScene(gLives > 0 ? MakeGameScene(engine) : MakeGameOverScene(engine));
        }
    }
};

// AI-ASSISTED (Claude): one 256x256 cell of the backgrounds sheet as a parallax sprite
static void AddBackdrop(ECSEngine::SceneView<COMPONENTS>* s, int col, int row, float x, float y,
                        float w, float h, int layer, float parallax,
                        const std::string& shader = "") {
    ECSEngine::SpriteID id = s->GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-backgrounds-default.png",
        Rect{{col * 256.f, row * 256.f}, 256.f, 256.f});
    auto& em = s->GetEntityManager();
    ECSEngine::EntityID e = em.CreateEntity("backdrop");
    em.AddComponent(e, ECSEngine::LocationComponent{Point2D(x, y)});
    ECSEngine::SpriteComponent sc;
    sc.textureID = id;
    sc.bounds = Rect{{0, 0}, w, h};
    sc.layer = layer;
    sc.parallax = parallax;
    sc.shader = shader;
    em.AddComponent(e, sc);
}


/**
 * Pause scene. Draws only its own sprites (the engine renders just the top
 * scene). Escape pops it, which resumes the scene underneath.
 */
static ScenePtr MakePauseScene(View* v) {
    auto s = v->MakeScene();
    auto& sm = s->GetSystemManager();

    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "PAUSED", 80, 512.f, 220.f));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "ESC to resume", 32, 512.f, 360.f));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "Q to quit to menu", 32, 512.f, 420.f));

    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Escape, [](View* e) { e->PopScene(); }));
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Q, [](View* e) {
            if (e->GetInput().pressed[static_cast<size_t>(sf::Keyboard::Scancode::Escape)]) return;
            e->PopScene();  // the pause scene
            e->PopScene();  // the game scene underneath
            e->AddScene(MakeMenuScene(e));
        }));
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
    s->GetShaderManager().RegisterShader(gResourcePath + "shaders/progress.frag", "progress");
    const int kFloorTiles = 200;                       // 200 * 64 = 12800 px of floor
    const float kLevelEnd = (kFloorTiles - 8) * 64.f;  // finish line just before the floor ends

    // AI-ASSISTED (Claude): fixed sky (parallax 0 = stays on screen) + 3 hill layers
    AddBackdrop(s.get(), 0, 3, 0.f, 0.f, 1024.f, 768.f, -4, 0.f);

    // AI-ASSISTED (Claude): 3 parallax hill layers, drawn 512x512 and raised so the
    // hill tops show above the floor (floor top is y = 600)
    struct Hill { int col, row; float parallax; float y; };
    const Hill hills[3] = {{1, 3, 0.2f, 60.f},    // far: slowest, highest
                           {1, 1, 0.5f, 140.f},   // middle
                           {1, 3, 0.8f, 220.f}};  // near: fastest, lowest
    const float kHillSize = 512.f;
    for (int layer = 0; layer < 3; ++layer) {
        // enough strips to cover the camera's travel on this layer
        int count = int((kLevelEnd * hills[layer].parallax + 1100.f) / kHillSize) + 1;
        for (int i = 0; i < count; ++i) {
            AddBackdrop(s.get(), hills[layer].col, hills[layer].row, i * kHillSize,
                hills[layer].y, kHillSize, kHillSize, layer - 3,
                hills[layer].parallax, "colorcycle");
        }
    }

    //floor
    // AI-ASSISTED (Claude): solid brown walls. Top = 2 rows (y 0-128), bottom = grass row
    // (y 640) + brown row (y 704), so the bottom wall is also 2 tiles thick.
    auto addWall = [&](float x, float y) {
        ECSEngine::EntityID w = AddTile(s.get(), 2, 2, x, y);  // plain brown tile
        ECSEngine::CollisionComponent wc;
        wc.staticEntity = 1;
        wc.collisionBox = Rect{{0, 0}, 64.f, 64.f};
        em.AddComponent(w, wc);
    };

    // AI-ASSISTED (Claude): wall rows at y = 0, 64 (top) and 640, 704 (floor); floor top is y = 640
    for (int i = 0; i < kFloorTiles; ++i) {
        addWall(i * 64.f, 0.f);
        addWall(i * 64.f, 64.f);
        addWall(i * 64.f, 640.f);   // new: floor top row (collision, same brown tile)
        addWall(i * 64.f, 704.f);
    }

    // spikes: a single spike every 700 px, and a double spike every 3rd one
    for (int k = 0; k < 16; ++k) {
        float x = 900.f + k * 700.f;
        int count = (k % 3 == 2) ? 2 : 1;
        for (int j = 0; j < count; ++j) {
            ECSEngine::EntityID sp = AddTile(s.get(), 10, 8, x + j * 48.f, 576.f);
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

    ECSEngine::SpriteID dust = s->GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-tiles-default.png",
        Rect{{17 * 64.f, 1 * 64.f}, 64.f, 64.f});

    auto& sm = s->GetSystemManager();
    sm.AddSystem(std::make_unique<ECSEngine::CollisionLateSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::InputSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::GravitySystem<COMPONENTS>>());

    sm.AddSystem(std::make_unique<ECSEngine::AutoRunSystem<COMPONENTS>>(p, 300.f));

    sm.AddSystem(std::make_unique<ECSEngine::MovementSystem<COMPONENTS>>());
    
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>(std::make_unique<DeathHandler>(p)));
    
    sm.AddSystem(std::make_unique<ECSEngine::ReachXSystem<COMPONENTS>>(p, kLevelEnd, [](View* e) {
        e->PopScene();
        e->AddScene(MakeWinScene(e));
    }));
    
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    
    
    //sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::FollowSystem<COMPONENTS>>(p));
    
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>(p, dust));

    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Escape, [p, kLevelEnd](View* e) {
            auto* loc = e->GetScene()->GetEntityManager().TryGetComponent<ECSEngine::LocationComponent>(p);
            if (loc && loc->loc.x < kLevelEnd) e->AddScene(MakePauseScene(e));
        }));
    return s;
}

/**
 * Menu scene. Space pops the menu and pushes a fresh game scene. Both calls
 * are deferred to the end of the frame, so the game starts next frame.
 */
static ScenePtr MakeMenuScene(View* v) {
    auto s = v->MakeScene();
    auto& sm = s->GetSystemManager();

    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "DASH", 96, 512.f, 250.f));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "Press SPACE to start", 32, 512.f, 400.f));

    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Space, [](View* e) {
            gLives = 3;
            e->PopScene();
            e->AddScene(MakeGameScene(e));
        }));
    return s;
}

// AI-ASSISTED (Claude): game over scene; Space returns to the menu
static ScenePtr MakeGameOverScene(View* v) {
    auto s = v->MakeScene();
    auto& sm = s->GetSystemManager();
    
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "GAME OVER", 80, 512.f, 250.f));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "Press SPACE for the main menu", 32, 512.f, 400.f));

    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Space, [](View* e) {
            e->PopScene();
            e->AddScene(MakeMenuScene(e));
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