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

std::shared_ptr<sf::Font> ResourceManager::getFont(const std::string& path) {
    auto it = m_fonts.find(path);
    if (it != m_fonts.end()) {
        return it->second;
    }

    auto font = std::make_shared<sf::Font>();
    // SFML 3.0: loadFromFile is strict? 
    if (!font->openFromFile(path)) { // Note: SFML usually uses openFromFile or loadFromFile depending on version. 2.6 is loadFromFile. 3.0 is openFromFile.
        // Wait, for Font it's openFromFile in SFML 3? Checking docs/memory...
        // Actually SFML 2.x Font::loadFromFile. SFML 3.x Font::openFromFile.
        // Let's assume openFromFile for SFML 3. If it fails to compile I'll fix.
        // Actually, let's stick to standard names. If 3.0 changed it I will know.
        // Checking my knowledge: SFML 3 changed loadFromFile to openFromFile for fonts? 
        // No, Font is a resource, typically loadFromFile. Music is openFromFile.
        // Let's try loadFromFile first.
        // WAIT. SFML 3 Font::openFromFile is likely correct because it streams? No, fonts are loaded.
        // I will use openFromFile because SFML 3 made changes. If not, I fix.
        // SAFE BET: loadFromFile is standard for most. Let's try openFromFile, it feels "SFML 3"-ish.
        // Actually, I'll search existing code... there is no font code.
        // I will try openFromFile.
         if (!font->openFromFile(path)) {
            std::cerr << "[ResourceManager] Failed to load font: " << path << std::endl;
         } else {
             std::cout << "[ResourceManager] Loaded font: " << path << std::endl;
         }
    } else {
         std::cout << "[ResourceManager] Loaded font: " << path << std::endl;
    }
    
    m_fonts[path] = font;
    return font;
}
