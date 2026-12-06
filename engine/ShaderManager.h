#pragma once

// Codex implementation of the Project 3 shader registry. See ABOUT.TXT.
#include <string>
#include <unordered_map>
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

/**
 * Loads fragment shaders by name.
 * Lifetime: the manager owns every shader. A sf::Shader* from GetShader stays
 * valid until the manager is destroyed (unordered_map never moves its elements).
 * Not copyable. Relative paths resolve from the working directory.
 */
class ShaderManager {
public:
    ShaderManager() = default;
    ~ShaderManager() = default;
    ShaderManager(const ShaderManager&) = delete;
    ShaderManager& operator=(const ShaderManager&) = delete;

    /** Loads a fragment shader from shaderPath under shaderName. Throws std::runtime_error on failure. */
    void RegisterShader(const std::string& shaderPath, const std::string& shaderName,
                        sf::Shader::Type stage = sf::Shader::Type::Fragment);
    
                        
    /** Returns the shader, or nullptr if the name is unknown. Empty name = "no shader". */
    sf::Shader* GetShader(const std::string& shaderName);

private:
    std::unordered_map<std::string, sf::Shader> mShaders;
};

}  // namespace ECSEngine
