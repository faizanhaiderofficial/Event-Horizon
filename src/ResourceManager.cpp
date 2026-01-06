#include "../include/ResourceManager.hpp"
#include <filesystem>

ResourceManager& ResourceManager::get() {
    static ResourceManager instance;
    return instance;
}

std::shared_ptr<sf::Texture> ResourceManager::getTexture(const std::string& path) {
    auto it = m_textures.find(path);
    if (it != m_textures.end()) {
        return it->second;
    }

    auto texture = std::make_shared<sf::Texture>();
    if (!texture->loadFromFile(path)) {
        std::cerr << "[ResourceManager] Failed to load texture: " << path << std::endl;
        // Try absolute path if relative fails, for debugging
        std::cout << "[ResourceManager] Absolute path: " << std::filesystem::absolute(path) << std::endl;
    } else {
         std::cout << "[ResourceManager] Loaded texture: " << path << std::endl;
    }
    
    m_textures[path] = texture;
    return texture;
}
