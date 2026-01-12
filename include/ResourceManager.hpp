#pragma once
#include <SFML/Graphics.hpp>
#include <map>
#include <string>
#include <memory>
#include <iostream>

class ResourceManager {
public:
    static ResourceManager& get();
    
    // Returns a shared pointer to the texture. Loads it if not already loaded.
    std::shared_ptr<sf::Texture> getTexture(const std::string& path);
    std::shared_ptr<sf::Texture> getTextureWithMask(const std::string& path, sf::Color maskColor);
    
    // Returns a shared pointer to the font. Loads it if not already loaded.
    std::shared_ptr<sf::Font> getFont(const std::string& path);

private:
    ResourceManager() = default;
    std::map<std::string, std::shared_ptr<sf::Texture>> m_textures;
    std::map<std::string, std::shared_ptr<sf::Font>> m_fonts;
};
