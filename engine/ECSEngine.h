#pragma once

// Codex implementation of the Project 3 scene loop. See ABOUT.TXT.
#include "CameraComponent.h"
#include "CollisionComponent.h"
#include "InputComponent.h"
#include "LocationComponent.h"
#include "Scene.h"
#include "ScoreComponent.h"
#include "SpawnComponent.h"
#include "SpriteComponent.h"

namespace ECSEngine {

template <typename... Components>
class ECSEngine : public EngineView<Components...> {
public:
    using ScenePtr = typename EngineView<Components...>::ScenePtr;

    ECSEngine(unsigned int width, unsigned int height, const std::string& name)
        : mWindowManager(width, height, name) {}

    ECSEngine(const ECSEngine&) = delete;
    ECSEngine& operator=(const ECSEngine&) = delete;

    ScenePtr GetScene() override { return mScenes.empty() ? nullptr : mScenes.back(); }
    ScenePtr MakeScene() override {
        return std::make_shared<ECSScene<Components...>>(mWindowManager, mAtlas);
    }
    WindowManager& GetWindowManager() override { return mWindowManager; }
    const FrameInput& GetInput() const override { return mInput; }

    void AddScene(ScenePtr scene) override {
        if (!scene || scene->GetWindowManager().GetWindow() != mWindowManager.GetWindow())
            throw std::invalid_argument("A scene must share the engine window");
        (mInFrame ? mNewScenes : mScenes).push_back(std::move(scene));
    }
    void PopScene() override {
        if (mInFrame) ++mPopRequests;
        else if (!mScenes.empty()) mScenes.pop_back();
    }

    void Run() {
        if (mInFrame) throw std::logic_error("Cannot nest the engine loop");
        auto window = mWindowManager.GetWindow();
        window->setFramerateLimit(60);
        while (window->isOpen() && !mScenes.empty()) {
            mInput.Poll(*window);
            if (!window->isOpen()) break;
            const auto size = window->getSize();
            if (size.x && size.y) window->setView(sf::View(sf::FloatRect({0, 0}, sf::Vector2f(size))));
            window->clear();
            mInFrame = true;
            tSceneReturn result;
            try {
                result = mScenes.back()->DoOneFrame(this);
            } catch (...) {
                mInFrame = false;
                mPopRequests = 0;
                mNewScenes.clear();
                throw;
            }
            mInFrame = false;
            if (window->isOpen()) window->display();
            if (result == kSceneDone) ++mPopRequests;
            while (mPopRequests > 0 && !mScenes.empty()) {
                mScenes.pop_back();
                --mPopRequests;
            }
            mPopRequests = 0;
            mScenes.insert(mScenes.end(), mNewScenes.begin(), mNewScenes.end());
            mNewScenes.clear();
        }
    }

private:
    WindowManager mWindowManager;
    std::shared_ptr<SpriteAtlas> mAtlas = std::make_shared<SpriteAtlas>();
    FrameInput mInput;
    std::vector<ScenePtr> mScenes, mNewScenes;
    bool mInFrame = false;
        int mPopRequests = 0;  // AI-ASSISTED (Claude): pops requested this frame (was a bool)
};

}  // namespace ECSEngine
