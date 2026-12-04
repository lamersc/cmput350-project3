#pragma once

// Codex adaptation of the course system interface. See ABOUT.TXT.
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace ECSEngine {

enum tSystemReturn { kContinue, kExit };

template <typename... Components> class EngineView;
template <typename... Components> class SceneView;

template <typename... Components>
class System {
public:
    virtual ~System() = default;
    virtual tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) = 0;
    virtual const std::string& GetName() const = 0;
};

template <typename... Components>
class SystemManager {
public:
    SystemManager() = default;
    SystemManager(const SystemManager&) = delete;
    SystemManager& operator=(const SystemManager&) = delete;

    tSystemReturn Run(EngineView<Components...>* engine, SceneView<Components...>* scene) {
        // A callback can edit the list for the next frame. Keep this pass alive and ordered.
        const auto systems = mSystems;
        for (const auto& system : systems) {
            if (system->Run(engine, scene) == kExit) return kExit;
        }
        return kContinue;
    }

    void AddSystem(std::unique_ptr<System<Components...>> system) {
        if (!system) throw std::invalid_argument("Cannot add a null system");
        mSystems.push_back(std::move(system));
    }
    void ClearSystems() { mSystems.clear(); }

private:
    std::vector<std::shared_ptr<System<Components...>>> mSystems;
};

}  // namespace ECSEngine
