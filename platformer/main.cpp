#include <iterator>

#include "Course.h"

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
#include "PatrolSystem.h"
#include "TextSystem.h"

std::string gResourcePath = "assets/";
int gLives = 3;  // AI-ASSISTED (Claude): lives left; outside the scene so it survives restarts
int gPlayerRow = 2;  // AI-ASSISTED (Claude): row of the player's face tile (column 12), set on the select screen
const std::string kFontFile = "Kenney Future Narrow.ttf";  // AI-ASSISTED (Claude): font in assets/, from Kenney (CC0)
constexpr float kRunnerGravity = 2000.f;

#define COMPONENTS                                                                             \
    ECSEngine::LocationComponent, ECSEngine::MovementComponent, ECSEngine::CollisionComponent, \
        ECSEngine::SpriteComponent, ECSEngine::SpawnComponent, ECSEngine::CameraComponent,     \
        ECSEngine::CameraFollower, ECSEngine::InputComponent, ECSEngine::GravityComponent,     \
        ECSEngine::CameraShake, ECSEngine::ScoreComponent, ECSEngine::RespawnComponent,       \
        ECSEngine::AnimationComponent, Dash::ModeComponent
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


namespace Dash {

using GameScene = ECSEngine::SceneView<COMPONENTS>;

static ECSEngine::SpriteID ModeSprite(GameScene* scene, Mode mode) {
    Rect source{{12.f * 64.f + 4.f, 2.f * 64.f + 4.f}, 56.f, 56.f};
    if (mode == Flying) source = Rect{{0.f, 6.f * 64.f}, 64.f, 64.f};
    if (mode == SpikeBall) source = Rect{{10.f * 64.f, 14.f * 64.f}, 64.f, 64.f};
    return scene->GetSpriteManager().RegisterTexture(gResourcePath + "spritesheet-tiles-default.png", source);
}

static ECSEngine::EntityID AddModePortal(GameScene* scene, float x, Mode mode) {
    auto& em = scene->GetEntityManager();
    const int spread[] = {5, 14, 21, 24, 24, 21, 14, 5};
    const int gemRow = mode == Flying ? 3 : mode == SpikeBall ? 4 : 5;
    for (int row = 0; row < 8; ++row) {
        for (int side : {-1, 1}) {
            auto gem = AddTile(scene, 14, gemRow,
                               x + 20.f + side * spread[row], 104.f + row * 64.f, 24.f);
            em.GetComponent<ECSEngine::SpriteComponent>(gem).bounds.height = 112.f;
        }
    }
    auto portal = em.CreateEntity("mode portal");
    em.AddComponent(portal, ECSEngine::LocationComponent{{x, 128.f}});
    ECSEngine::SpriteComponent icon;
    icon.textureID = ModeSprite(scene, mode);
    icon.bounds = Rect{{4.f, 396.f}, 56.f, 56.f};
    if (mode == Flying) icon.rotation = sf::degrees(-90.f);
    em.AddComponent(portal, icon);
    auto upperIcon = em.CreateEntity("portal marker");
    icon.bounds.topLeft = {x + 4.f, 188.f};
    em.AddComponent(upperIcon, icon);
    ECSEngine::CollisionComponent trigger;
    trigger.collisionBox = Rect{{24.f, 0.f}, 16.f, 512.f};
    em.AddComponent(portal, trigger);
    return portal;
}

static void AddModeObstacle(GameScene* scene, float x, Obstacle kind) {
    auto& em = scene->GetEntityManager();
    ECSEngine::CollisionComponent hazard;
    hazard.doesDamage = 1;
    if (kind == CeilingSpike) {
        auto spike = AddTile(scene, 10, 8, x, 128.f);
        em.GetComponent<ECSEngine::SpriteComponent>(spike).rotation = sf::degrees(180.f);
        hazard.collisionBox = Rect{{16.f, 0.f}, 32.f, 40.f};
        em.AddComponent(spike, hazard);
        return;
    }
    bool upper = kind == UpperColumn;
    float top = upper ? 128.f : 365.f;
    float height = upper ? 410.f - top : 640.f - top;
    for (int row = 0; row < 4; ++row) {
        bool warning = row == (upper ? 3 : 0);
        auto block = AddTile(scene, warning ? 16 : 17, warning ? 11 : 0, x, top + row * height / 4.f);
        em.GetComponent<ECSEngine::SpriteComponent>(block).bounds.height = height / 4.f;
        if (row == 0) {
            hazard.collisionBox = Rect{{0, 0}, 64.f, height};
            em.AddComponent(block, hazard);
        }
    }
}

}  // namespace Dash

// AI-ASSISTED (Claude): death on touching a damaging entity
static ScenePtr MakeGameScene(View* v, size_t stageIndex = 0);

// AI-ASSISTED (Claude): win scene; Space returns to the menu
static ScenePtr MakeMenuScene(View* v);

static ScenePtr MakeGameOverScene(View* v);

static ScenePtr MakeSelectScene(View* v);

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

// Codex-assisted portal contacts and checkpoint integration
struct PlayerContact : ECSEngine::DynamicContactHandler<COMPONENTS> {
    PlayerContact(ECSEngine::EntityID runner, size_t stage) : player(runner), stageIndex(stage) {}
    ECSEngine::EntityID player;
    size_t stageIndex;

    void OnContact(View* engine, ECSEngine::SceneView<COMPONENTS>* scene,
                   ECSEngine::EntityID a, ECSEngine::EntityID b) override {
        auto& em = scene->GetEntityManager();
        if (a != player && b != player) return;
        const auto other = a == player ? b : a;
        if (const auto* portal = em.TryGetComponent<Dash::ModeComponent>(other)) {
            auto& control = em.GetComponent<Dash::ModeComponent>(player);
            if (control.mode != portal->mode) {
                control = {portal->mode, engine->GetInput().keydown[
                    static_cast<size_t>(sf::Keyboard::Scancode::Space)]};
                auto& sprite = em.GetComponent<ECSEngine::SpriteComponent>(player);
                sprite.textureID = Dash::ModeSprite(scene, control.mode);
                sprite.rotation = sf::degrees(control.mode == Dash::Mode::Flying ? -90.f : 0.f);
                em.GetComponent<ECSEngine::MovementComponent>(player).velocity.y = 0.f;
                em.GetComponent<ECSEngine::GravityComponent>(player).acceleration.y = kRunnerGravity;
            }
            return;
        }
        const auto& hazard = em.GetComponent<ECSEngine::CollisionComponent>(other);
        if (hazard.doesDamage) {
            em.RemoveEntity(player);
            --gLives;
            engine->PopScene();
            engine->AddScene(gLives > 0 ? MakeGameScene(engine, stageIndex) : MakeGameOverScene(engine));
        }
    }
};

// AI-ASSISTED (Claude): one 256x256 cell of the backgrounds sheet as a parallax sprite
// (ai disclosure): inherited from chatgpt optimization run
static void AddBackdrop(ECSEngine::SceneView<COMPONENTS>* s, int col, int row, float x, float y,
                        float w, float h, int layer, float parallax,
                        const std::string& shader = "", int trimTop = 0) {
    ECSEngine::SpriteID id = s->GetSpriteManager().RegisterTexture(
        gResourcePath + "spritesheet-backgrounds-default.png",
        Rect{{col * 256.f, row * 256.f + trimTop}, 256.f, 256.f - trimTop});
    auto& em = s->GetEntityManager();
    ECSEngine::EntityID e = em.CreateEntity("backdrop");
    float skipped = h * trimTop / 256.f;
    em.AddComponent(e, ECSEngine::LocationComponent{Point2D(x, y + skipped)});
    ECSEngine::SpriteComponent sc;
    sc.textureID = id;
    sc.bounds = Rect{{0, 0}, w, h - skipped};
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
static ScenePtr MakeGameScene(View* v, size_t stageIndex) {
    auto s = v->MakeScene();
    auto& em = s->GetEntityManager();

    // AI-ASSISTED (Claude): register shaders, build 3 parallax layers
    s->GetShaderManager().RegisterShader(gResourcePath + "shaders/pulse.frag", "pulse");
    // (ai disclosure): inherited from chatgpt optimization run
    s->GetShaderManager().RegisterShader(gResourcePath + "shaders/hills.vert",
                                         gResourcePath + "shaders/hills.frag", "colorcycle", false);
    const auto& stage = Dash::kStages[stageIndex];
    const float kLevelEnd = stage.finishTile * 64.f;
    const int kFloorTiles = stage.finishTile + 16;

    // AI-ASSISTED (Claude): fixed sky (parallax 0 = stays on screen) + 3 hill layers
    AddBackdrop(s.get(), 0, 3, 0.f, 0.f, 1024.f, 768.f, -4, 0.f);

    // AI-ASSISTED (Claude): 3 parallax hill layers, drawn 512x512 and raised so the
    // hill tops show above the floor (floor top is y = 600)
    // (ai disclosure): inherited from chatgpt optimization run
    struct Art { int col, row, trimTop; };
    struct Hill { Art tile; float parallax, y; };
    // Skip the fully black rows above each silhouette
    const Art nearArt[] = {{1, 3, 114}, {2, 3, 114}, {3, 1, 79},
                           {2, 1, 80}, {2, 0, 85}, {3, 0, 85}};
    const Hill hills[3] = {{{1, 3, 114}, 0.2f, 60.f},    // far: slowest, highest
                           {{1, 1, 80}, 0.5f, 140.f},    // middle
                           {nearArt[stageIndex % std::size(nearArt)], 0.8f, 220.f}};  // near: fastest, lowest
    const float kHillSize = 512.f;
    for (int layer = 0; layer < 3; ++layer) {
        // enough strips to cover the camera's travel on this layer
        int count = int((kLevelEnd * hills[layer].parallax + 1100.f) / kHillSize) + 1;
        for (int i = 0; i < count; ++i) {
            AddBackdrop(s.get(), hills[layer].tile.col, hills[layer].tile.row, i * kHillSize,
                hills[layer].y, kHillSize, kHillSize, layer - 3,
                hills[layer].parallax, "colorcycle", hills[layer].tile.trimTop);
        }
    }

    //floor
    // AI-ASSISTED (Claude): solid brown walls. Top = 2 rows (y 0-128), bottom = grass row
    // (y 640) + brown row (y 704), so the bottom wall is also 2 tiles thick.
    auto addWall = [&](float y) {
        auto w = em.CreateEntity("wall");
        em.AddComponent(w, ECSEngine::LocationComponent{Point2D(0.f, y)});
        ECSEngine::CollisionComponent wc;
        wc.staticEntity = 1;
        wc.collisionBox = Rect{{0, 0}, kFloorTiles * 64.f, 128.f};
        em.AddComponent(w, wc);
    };

    // AI-ASSISTED (Claude): wall rows at y = 0, 64 (top) and 640, 704 (floor); floor top is y = 640
    addWall(0.f);
    addWall(640.f);
    for (int i = 0; i < kFloorTiles; ++i) {
        AddTile(s.get(), 2, 2, i * 64.f, 0.f);
        AddTile(s.get(), 2, 2, i * 64.f, 64.f);
        AddTile(s.get(), 2, 2, i * 64.f, 640.f);   // new: floor top row (collision, same brown tile)
        AddTile(s.get(), 2, 2, i * 64.f, 704.f);
    }

    // Codex-assisted landing platforms and mode entrances
    for (const auto& entry : stage.portals) {
        auto portal = Dash::AddModePortal(s.get(), entry.tile * 64.f, entry.mode);
        em.AddComponent(portal, Dash::ModeComponent{entry.mode});
    }
    std::vector<ECSEngine::EntityID> patrols;
    for (const auto& obstacle : stage.obstacles) {
        float x = obstacle.tile * 64.f;
        if (obstacle.kind == Dash::Patrol) {
            if (stage.ModeAt(obstacle.tile) == Dash::Mode::Flying) {
                auto saw = AddTile(s.get(), 10, 14, x, 310.f, 48.f);
                ECSEngine::CollisionComponent hazard;
                hazard.doesDamage = 1;
                hazard.collisionBox = Rect{{5.f, 5.f}, 38.f, 38.f};
                em.AddComponent(saw, hazard);
                patrols.push_back(saw);
            }
            continue;
        }
        if (obstacle.kind == Dash::Ledge) {
            for (int tile = 0; tile < 3; ++tile) {
                auto ledge = AddTile(s.get(), 6, 0, x + 64.f * tile, 528.f);
                em.GetComponent<ECSEngine::SpriteComponent>(ledge).bounds.height = 24.f;
                if (tile == 0) {
                    ECSEngine::CollisionComponent solid;
                    solid.staticEntity = 1;
                    solid.collisionBox = Rect{{0, 0}, 192.f, 24.f};
                    em.AddComponent(ledge, solid);
                }
            }
            continue;
        }
        if (obstacle.kind == Dash::LowerColumn || obstacle.kind == Dash::UpperColumn ||
            obstacle.kind == Dash::CeilingSpike) {
            Dash::AddModeObstacle(s.get(), x, obstacle.kind);
            continue;
        }
        if (obstacle.kind == Dash::Gate) {
            for (int y = 128; y < 486; y += 60) {
                auto link = AddTile(s.get(), 15, 11, x, static_cast<float>(y));
                em.GetComponent<ECSEngine::SpriteComponent>(link).bounds.height = 60.f;
            }
            auto gate = AddTile(s.get(), 10, 8, x, 486.f);
            em.GetComponent<ECSEngine::SpriteComponent>(gate).rotation = sf::degrees(180.f);
            ECSEngine::CollisionComponent hazard;
            hazard.doesDamage = 1;
            hazard.collisionBox = Rect{{16, -358}, 32.f, 392.f};
            em.AddComponent(gate, hazard);
            continue;
        }
        int count = obstacle.kind == Dash::Triple ? 3 : obstacle.kind == Dash::Double ? 2 : 1;
        for (int j = 0; j < count; ++j) {
            auto spike = AddTile(s.get(), 10, 8, x + j * 48.f, 576.f);
            ECSEngine::CollisionComponent hazard;
            hazard.doesDamage = 1;
            hazard.collisionBox = Rect{{16, 24}, 32.f, 40.f};
            em.AddComponent(spike, hazard);
        }
    }
    AddTile(s.get(), 10, 12, kLevelEnd, 512.f);

        ECSEngine::EntityID p = AddTile(s.get(), 12, gPlayerRow, 128.f, 200.f);  // player (face tile, chosen on the select screen)
    em.AddComponent(p, Dash::ModeComponent{Dash::Mode::Runner});
    ECSEngine::EntityID p = em.CreateEntity("player");
    em.AddComponent(p, ECSEngine::LocationComponent{{128.f, 200.f}});
    ECSEngine::SpriteComponent playerSprite;
    playerSprite.textureID = Dash::ModeSprite(s.get(), Dash::Runner);
    playerSprite.bounds = Rect{{0, 0}, 64.f, 64.f};
    playerSprite.shader = "pulse";
    em.AddComponent(p, playerSprite);
    em.AddComponent(p, Dash::ModeComponent{Dash::Mode::Runner, v->GetInput().keydown[
        static_cast<size_t>(sf::Keyboard::Scancode::Space)]});
    em.AddComponent(p, ECSEngine::MovementComponent{Point2D(0.f, 0.f)});
    em.AddComponent(p, ECSEngine::GravityComponent(Point2D(0.f, kRunnerGravity)));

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
    for (auto saw : patrols)
        sm.AddSystem(std::make_unique<ECSEngine::PatrolSystem<COMPONENTS>>(saw, 310.f, 430.f, 100.f));
    
    sm.AddSystem(std::make_unique<ECSEngine::CollisionSystem<COMPONENTS>>(std::make_unique<PlayerContact>(p, stageIndex)));
    
    sm.AddSystem(std::make_unique<ECSEngine::ReachXSystem<COMPONENTS>>(p, kLevelEnd, [stageIndex](View* e) {
        e->PopScene();
        size_t next = stageIndex + 1;
        e->AddScene(next < std::size(Dash::kStages) ? MakeGameScene(e, next) : MakeWinScene(e));
    }));
    
    sm.AddSystem(std::make_unique<ECSEngine::ScoreSystem<COMPONENTS>>());
    
    
    //sm.AddSystem(std::make_unique<ECSEngine::CameraSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::FollowSystem<COMPONENTS>>(p));
    
    sm.AddSystem(std::make_unique<ECSEngine::ParticleSystem<COMPONENTS>>(p, dust));

    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());
    sm.AddSystem(std::make_unique<ECSEngine::SpawnSystem<COMPONENTS>>());
    std::string hud = std::to_string(stageIndex + 1) + "/" + std::to_string(std::size(Dash::kStages))
                    + "   " + stage.name + "     Lives " + std::to_string(gLives);
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, hud, 28, 512.f, 16.f));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "SPACE   Run: jump   Ship: hold to rise, release to fall   Ball: flip on floor/ceiling",
        20, 512.f, 62.f));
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
        gResourcePath + kFontFile, "DASH", 96, 512.f, 156.f));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "Reach the exits in all " + std::to_string(std::size(Dash::kStages)) + " stages", 32, 512.f, 310.f));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "Cross a portal to change form. Release SPACE for the new controls", 22, 512.f, 376.f));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "Three lives. ESC pauses", 24, 512.f, 420.f));
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "Press SPACE to start", 32, 512.f, 526.f));

    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Space, [](View* e) {
            gLives = 3;
            e->PopScene();
            e->AddScene(MakeSelectScene(e));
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


// AI-ASSISTED (Claude): character select scene. Left/Right sets gPlayerRow (the chosen face pulses), Space starts the game
static ScenePtr MakeSelectScene(View* v) {
    auto s = v->MakeScene();
    auto& sm = s->GetSystemManager();

    s->GetShaderManager().RegisterShader(gResourcePath + "shaders/pulse.frag", "pulse");
    auto& em = s->GetEntityManager();

    // ten face tiles: column 12, rows 2 to 11 of the tiles sheet, 96 px apart.
    // The IDs go in a shared vector so the key handlers below can find the faces again.
    auto faces = std::make_shared<std::vector<ECSEngine::EntityID>>();
    for (int i = 0; i < 10; ++i) {
        auto face = AddTile(s.get(), 12, 2 + i, 48.f + i * 96.f, 330.f);
        if (2 + i == gPlayerRow)
            em.GetComponent<ECSEngine::SpriteComponent>(face).shader = "pulse";  // chosen face pulses
        faces->push_back(face);
    }


    // AI-ASSISTED (Claude): re-applies the pulse so only the face at gPlayerRow has it
    auto highlight = [faces](View* e) {
        auto& scene = e->GetScene()->GetEntityManager();
        for (int i = 0; i < 10; ++i)
            scene.GetComponent<ECSEngine::SpriteComponent>((*faces)[i]).shader =
                (2 + i == gPlayerRow) ? "pulse" : "";
    };

    sm.AddSystem(std::make_unique<ECSEngine::SpriteSystem<COMPONENTS>>());  // sprites first, so text draws on top
    sm.AddSystem(std::make_unique<ECSEngine::TextSystem<COMPONENTS>>(
        gResourcePath + kFontFile, "LEFT / RIGHT to choose, SPACE to start", 28, 512.f, 526.f));

    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Right, [highlight](View* e) {
            if (gPlayerRow < 11) ++gPlayerRow;
            highlight(e);
        }));
    sm.AddSystem(std::make_unique<ECSEngine::PressKeySystem<COMPONENTS>>(
        sf::Keyboard::Scancode::Left, [highlight](View* e) {
            if (gPlayerRow > 2) --gPlayerRow;
            highlight(e);
        }));
    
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
