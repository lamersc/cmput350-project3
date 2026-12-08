#pragma once

// Codex implementation of the Project 3 shader registry. See ABOUT.TXT.
#include <string>
#include <unordered_map>
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

/**
 * Loads shaders by name and owns them.
 * Lifetime: a sf::Shader* from GetShader stays valid until the manager is
 * destroyed (unordered_map never moves its elements). Registering an existing
 * name replaces the shader in place. Not copyable. Relative paths resolve
 * from the working directory.
 */
class ShaderManager {
public:
    ShaderManager() = default;
    ~ShaderManager() = default;
    ShaderManager(const ShaderManager&) = delete;
    ShaderManager& operator=(const ShaderManager&) = delete;

    /**
     * Loads a shader of the given stage (fragment by default) under shaderName.
     * @throws std::invalid_argument if shaderName is empty (reserved for "no shader").
     * @throws std::runtime_error if the file fails to load or compile.
     */
    void RegisterShader(const std::string& shaderPath, const std::string& shaderName,
                        sf::Shader::Type stage = sf::Shader::Type::Fragment);

    // (ai disclosure): inherited from chatgpt optimization run
    // Set movesVertices to false when the vertex shader preserves ordinary sprite positions
    void RegisterShader(const std::string& vertexPath, const std::string& fragmentPath,
                        const std::string& shaderName, bool movesVertices = true);
    /** Returns the shader, or nullptr if the name is unknown. Empty name = "no shader". */
    sf::Shader* GetShader(const std::string& shaderName);

    bool CanMoveVertices(const std::string& shaderName) const;

private:
    struct Entry {
        sf::Shader shader;
        bool movesVertices;
    };
    std::unordered_map<std::string, Entry> mShaders;
};

}  // namespace ECSEngine
