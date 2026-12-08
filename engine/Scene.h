#pragma once

// Codex implementation of the Project 3 scene interfaces. See ABOUT.TXT.
#include "EntityManager.h"
#include "FrameInput.h"
#include "ShaderManager.h"
#include "SoundManager.h"
#include "SpriteManager.h"
#include "SystemManager.h"
#include "WindowManager.h"

namespace ECSEngine {

enum tSceneReturn { kSceneContinue, kSceneDone };

template <typename... Components>
class EngineView {
public:
    using ScenePtr = std::shared_ptr<SceneView<Components...>>;
    virtual ~EngineView() = default;
    virtual ScenePtr GetScene() = 0;
    virtual ScenePtr MakeScene() = 0;
    virtual void AddScene(ScenePtr scene) = 0;
    virtual void PopScene() = 0;
    virtual WindowManager& GetWindowManager() = 0;
    virtual const FrameInput& GetInput() const = 0;
    // (ai disclosure): inherited from chatgpt optimization run
    // Only the last simulation tick of a frame draws to the window
    virtual bool IsRenderTick() const { return true; }
};

template <typename... Components>
class SceneView {
public:
    virtual ~SceneView() = default;
    virtual EntityManager<Components...>& GetEntityManager() = 0;
    virtual SystemManager<Components...>& GetSystemManager() = 0;
    virtual WindowManager& GetWindowManager() = 0;
    virtual ShaderManager& GetShaderManager() = 0;
    virtual SpriteManager& GetSpriteManager() = 0;
    virtual SoundManager& GetSoundManager() = 0;
    virtual tSceneReturn DoOneFrame(EngineView<Components...>* engine) = 0;
};

template <typename... Components>
class ECSScene : public SceneView<Components...> {
public:
    ECSScene(const WindowManager& window, std::shared_ptr<SpriteAtlas> atlas)
        : mWindowManager(window), mSpriteManager(std::move(atlas)) {}

    EntityManager<Components...>& GetEntityManager() override { return mEntityManager; }
    SystemManager<Components...>& GetSystemManager() override { return mSystemManager; }
    WindowManager& GetWindowManager() override { return mWindowManager; }
    ShaderManager& GetShaderManager() override { return mShaderManager; }
    SpriteManager& GetSpriteManager() override { return mSpriteManager; }
    SoundManager& GetSoundManager() override { return mSoundManager; }

    tSceneReturn DoOneFrame(EngineView<Components...>* engine) override {
        return mSystemManager.Run(engine, this) == kExit ? kSceneDone : kSceneContinue;
    }

private:
    WindowManager mWindowManager;
    EntityManager<Components...> mEntityManager;
    SpriteManager mSpriteManager;
    ShaderManager mShaderManager;
    SoundManager mSoundManager;
    SystemManager<Components...> mSystemManager;
};

}  // namespace ECSEngine
