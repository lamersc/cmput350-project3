#pragma once

// Codex implementation of the Project 3 shader registry. See ABOUT.TXT.
#include <string>
#include <unordered_map>
#include <SFML/Graphics/Shader.hpp>

namespace ECSEngine {

class ShaderManager {
public:
    void RegisterShader(const std::string& shaderPath, const std::string& shaderName,
                        sf::Shader::Type stage = sf::Shader::Type::Fragment);
    sf::Shader* GetShader(const std::string& shaderName);

private:
    std::unordered_map<std::string, sf::Shader> mShaders;
};

}  // namespace ECSEngine
