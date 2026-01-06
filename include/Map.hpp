#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

class Map {
public:
    static const int TILE_SIZE = 16;
    static const int COLS = 40;
    static const int ROWS = 30;

    Map();

    void update(float dt);
    void draw(sf::RenderTarget& target);

    // Collision check helper
    // Returns 0 for grass, 1 for wall/ground, 2 for elevated
    int getTileType(int x, int y) const;
    
    // Check if a point (world coords) is hitting a solid tile
    // For elevated tiles, 'jumping' state determines solidity usually, handled by Player.
    // This just returns the raw tile type.
    int getTileAt(float x, float y) const;
    
    // Collision Helper
    bool isSolid(int tileId) const;

private:
    std::vector<int> m_tiles;
    
    // Rendering
    std::shared_ptr<sf::Texture> m_texture;
    sf::Sprite m_sprite; // 0=grass, 1=path, 2=elevated
    
    // For rendering optimization, we could use a VertexArray, but 
    // for this scale, RectangleShape in a loop is acceptable (per main.cpp).
    // We can optimize later.
};
