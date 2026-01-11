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
    
    enum class Mode { Space, Station };
    void setMode(Mode mode);

    // Combat & Particles
    void destroyTile(int x, int y);
    std::vector<sf::Vector2f> getBlackholeLocations() const;

private:
    std::vector<int> m_tiles;       // Space Tiles
    std::vector<int> m_stationTiles; // Station Tiles
    Mode m_mode = Mode::Space;

    // Rendering
    std::shared_ptr<sf::Texture> m_texture;       // Space Tileset
    std::shared_ptr<sf::Texture> m_stationTexture; // Station Tileset
    sf::Sprite m_sprite; 
    
    void generateStation();
};
