#pragma once
#include <SFML/Graphics.hpp>
#include <vector>

class Map {
public:
    static const int TILE_SIZE = 16;
    static const int COLS = 400;
    static const int ROWS = 400;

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

    // Combat & Particles
    void destroyTile(int x, int y);
    // Combat & Particles

    
    struct GravitySource {
        sf::Vector2f position;
        float strength; // e.g. 5000 for sun, 10000 for blackhole
        float radius;   // Collision radius
        int type;       // Tile ID (100=Sun, 104=Earth, etc)
    };
    std::vector<GravitySource> getGravitySources() const;
    sf::Vector2f getEarthPosition() const;
    
    std::vector<sf::Vector2f> getBlackholeLocations() const;

private:
    std::vector<int> m_tiles;       // Space Tiles
    sf::Vector2f m_earthPos;

    // Rendering
    std::shared_ptr<sf::Texture> m_texture;       // Space Tileset
    std::shared_ptr<sf::Texture> m_bgTexture;
    std::shared_ptr<sf::Texture> m_objectsTexture;
    std::shared_ptr<sf::Texture> m_earthTexture;
    std::shared_ptr<sf::Texture> m_asteroidTexture;

    sf::Sprite m_sprite; 
    sf::Sprite m_bgSprite;
    sf::Sprite m_objSprite; 
    sf::Sprite m_earthSprite; 
    sf::Sprite m_asteroidSprite; 
};
