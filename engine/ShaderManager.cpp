// Codex implementation. See ABOUT.TXT.
#include "ShaderManager.h"

#include <stdexcept>
#include <utility>

namespace ECSEngine {

void ShaderManager::RegisterShader(const std::string& shaderPath, const std::string& shaderName,
                                   sf::Shader::Type stage) {
    if (shaderName.empty()) throw std::invalid_argument("An empty name selects the default shader");
    sf::Shader loaded;
    if (!loaded.loadFromFile(shaderPath, stage))
        throw std::runtime_error("Failed to load shader: " + shaderPath);
    mShaders.insert_or_assign(shaderName, std::move(loaded));
}

sf::Shader* ShaderManager::GetShader(const std::string& shaderName) {
    auto it = mShaders.find(shaderName);
    return it == mShaders.end() ? nullptr : &it->second;
}

}  // namespace ECSEngine
