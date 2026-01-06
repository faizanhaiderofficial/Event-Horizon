#include "../include/Map.hpp"
#include "../include/ResourceManager.hpp"

#include <iostream>
#include <random>

Map::Map() 
    : m_texture(ResourceManager::get().getTexture("assets/tileset.png"))
    , m_sprite(*m_texture)
{
    m_tiles.resize(COLS * ROWS, 0);

    // Texture settings
    if (m_texture) {
        m_texture->setSmooth(true); // High-Res asset needs smoothing
    }

    // Map Generation
    // 0-3: Grass
    // 4-7: Path
    // 8-11: Wall
    // 12-15: Water

    std::mt19937 rng(123); // Fixed seed for consistency
    std::uniform_int_distribution<int> grassVar(0, 3);
    
    for (int y = 0; y < ROWS; ++y)
    {
        for (int x = 0; x < COLS; ++x)
        {
            // Default: Random grass variation
            m_tiles[y * COLS + x] = grassVar(rng); 

            // Vertical Path in center
            if (x >= COLS/2 - 1 && x <= COLS/2) {
                 m_tiles[y * COLS + x] = 5; // Path variation
                 // Add edges? For now just simple path
            }
            
            // Wall at top
            if (y == 0) m_tiles[y * COLS + x] = 10; // Wall
            
            // Water at bottom
            if (y >= ROWS - 2) m_tiles[y * COLS + x] = 12; // Water
        }
    }
}

void Map::update(float dt) {
    // Static map for now
}

void Map::draw(sf::RenderTarget& target) {
    if (!m_texture) return;

    // Tileset is 1024x1024. 4x4 grid.
    // Tile size in texture = 256x256
    const int TEX_TILE_SIZE = 256;
    const int TEXTURE_COLS = 4;

    for (int y = 0; y < ROWS; ++y)
    {
        for (int x = 0; x < COLS; ++x)
        {
            int t = m_tiles[y * COLS + x];
            
            // Calculate texture rect
            int tx = (t % TEXTURE_COLS) * TEX_TILE_SIZE;
            int ty = (t / TEXTURE_COLS) * TEX_TILE_SIZE;
            
            m_sprite.setTextureRect(sf::IntRect(sf::Vector2i(tx, ty), sf::Vector2i(TEX_TILE_SIZE, TEX_TILE_SIZE)));
            
            // Position and Scale
            // World Tile Size = 16
            // Texture Tile Size = 256
            // Scale = 16 / 256
            float scale = (float)TILE_SIZE / (float)TEX_TILE_SIZE;
            m_sprite.setScale(sf::Vector2f(scale, scale));
            m_sprite.setPosition(sf::Vector2f((float)(x * TILE_SIZE), (float)(y * TILE_SIZE)));
            
            target.draw(m_sprite);
        }
    }
}

int Map::getTileType(int x, int y) const {
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return 1; // Treat OOB as solid/wall
    return m_tiles[y * COLS + x];
}

int Map::getTileAt(float x, float y) const {
    int tx = (int)(x / TILE_SIZE);
    int ty = (int)(y / TILE_SIZE);
    return getTileType(tx, ty);
}

bool Map::isSolid(int tileId) const {
    // 0-3: Grass (Walkable)
    // 4-7: Path (Walkable)
    // 8-11: Wall (Solid)
    // 12-15: Water (Solid)
    
    if (tileId >= 8 && tileId <= 15) return true;
    return false;
}
