// Codex implementation. See ABOUT.TXT.
#include "ShaderManager.h"

#include <stdexcept>
#include <utility>

namespace ECSEngine {

void ShaderManager::RegisterShader(const std::string& shaderPath, const std::string& shaderName, sf::Shader::Type stage) {
    if (shaderName.empty()) throw std::invalid_argument("An empty name selects the default shader");
    sf::Shader loaded;
    if (!loaded.loadFromFile(shaderPath, stage))
        throw std::runtime_error("Failed to load shader: " + shaderPath);
    // (ai disclosure): inherited from chatgpt optimization run
    mShaders.insert_or_assign(shaderName, Entry{std::move(loaded), stage != sf::Shader::Type::Fragment});
}

// (ai disclosure): inherited from chatgpt optimization run
void ShaderManager::RegisterShader(const std::string& vertexPath, const std::string& fragmentPath,
                                   const std::string& shaderName, bool movesVertices) {
    if (shaderName.empty()) throw std::invalid_argument("An empty name selects the default shader");
    sf::Shader loaded;
    if (!loaded.loadFromFile(vertexPath, fragmentPath))
        throw std::runtime_error("Failed to load shaders: " + vertexPath + ", " + fragmentPath);
    mShaders.insert_or_assign(shaderName, Entry{std::move(loaded), movesVertices});
}

sf::Shader* ShaderManager::GetShader(const std::string& shaderName) {
    auto it = mShaders.find(shaderName);
    return it == mShaders.end() ? nullptr : &it->second.shader;
}

bool ShaderManager::CanMoveVertices(const std::string& shaderName) const {
    auto it = mShaders.find(shaderName);
    return it != mShaders.end() && it->second.movesVertices;
}

}  // namespace ECSEngine
