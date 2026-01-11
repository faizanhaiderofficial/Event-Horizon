#include "../include/Map.hpp"
#include "../include/ResourceManager.hpp"

#include <iostream>
#include <random>

Map::Map() 
    : m_texture(ResourceManager::get().getTexture("assets/tileset.png"))
    , m_stationTexture(ResourceManager::get().getTexture("assets/station_tileset.png"))
    , m_sprite(*m_texture)
{
    m_tiles.resize(COLS * ROWS, 0);
    m_stationTiles.resize(COLS * ROWS, 4); // Default to Wall (Index 4)

    // Texture settings
    if (m_texture) {
        m_texture->setSmooth(true); 
    }

    std::mt19937 rng(123);
    std::uniform_int_distribution<int> voidVar(0, 3);
    std::uniform_int_distribution<int> nebulaVar(4, 7);
    std::uniform_int_distribution<int> asteroidVar(8, 11);
    std::uniform_int_distribution<int> hazardVar(12, 15);
    std::uniform_real_distribution<float> chance(0.0f, 1.0f);

    // 1. Fill with Void (Space Background)
    for (auto& t : m_tiles) t = voidVar(rng);

    // 2. Generate Nebula Clusters (Organic patches using Perlin-like smoothed noise)
    // Simple 2D smooth noise implementation
    auto noise2D = [&](float x, float y) {
        int ix = (int)x;
        int iy = (int)y;
        float fx = x - ix;
        float fy = y - iy;
        
        // Simple hash for pseudo-random gradient
        auto hash = [](int i, int j) {
            unsigned int h = (unsigned int)(i * 374761393 + j * 668265263);
            h = (h ^ (h >> 13)) * 1274126177;
            return (h ^ (h >> 16)) / 4294967296.0f;
        };

        // Bilinear interpolation
        float tl = hash(ix, iy);
        float tr = hash(ix + 1, iy);
        float bl = hash(ix, iy + 1);
        float br = hash(ix + 1, iy + 1);

        float tx = fx * fx * (3.0f - 2.0f * fx);
        float ty = fy * fy * (3.0f - 2.0f * fy);

        return tl + tx * (tr - tl) + ty * (bl - tl + tx * (br - bl - (tr - tl)));
    };

    float scale = 0.1f;
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            float n = noise2D(x * scale, y * scale);
            // Threshold for nebula
            if (n > 0.6f) { // High threshold = fewer, distinct clouds
                 m_tiles[y * COLS + x] = nebulaVar(rng);
            }
        }
    }

    // 3. Scatter Asteroids and Blackholes
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            // Keep center clear for spawn
            if (x > 15 && x < 25 && y > 10 && y < 20) continue;

            float r = chance(rng);
            if (r < 0.05f) { // 5% chance for Asteroid
                m_tiles[y * COLS + x] = asteroidVar(rng);
            } else if (r < 0.052f) { // 0.2% chance for Blackhole/Planet
                m_tiles[y * COLS + x] = hazardVar(rng);
            }
        }
    }

    
    generateStation();
}

void Map::setMode(Mode mode) {
    m_mode = mode;
    if (m_mode == Mode::Space) {
        if (m_texture) {
             m_sprite.setTexture(*m_texture);
             m_sprite.setScale(sf::Vector2f(0.0625f, 0.0625f)); // 16/256
        }
    } else {
        if (m_stationTexture) {
             m_sprite.setTexture(*m_stationTexture);
             m_sprite.setScale(sf::Vector2f(1.f, 1.f)); // 16/16
        }
    }
}

void Map::generateStation() {
    // Fill with Wall (4) - Vertical Wall as filler
    // Mapping: 0-3 Floors, 4-7 Walls, 8-11 Props, 12-15 Doors
    // 0: Metal Floor, 1: Grate, 2: Hazard, 3: White
    // 4: Vert Wall, 5: Horiz Wall, 6: Corner, 7: Junction
    // 8: Terminal, 9: Panel, 10: Crate, 11: Bed
    // 12: V Door, 13: H Door, 14: Open, 15: Airlock
    
    std::fill(m_stationTiles.begin(), m_stationTiles.end(), 0); // Start with space/floor default? No, walls.
    
    // Fill Background with "Void" or "Hull"
    // Let's use a solid color or just Wall 4 everywhere then carve rooms.
    for (auto& t : m_stationTiles) t = 4; // Walls everywhere

    auto setTile = [&](int x, int y, int t) {
        if (x >= 0 && x < COLS && y >= 0 && y < ROWS) m_stationTiles[y * COLS + x] = t;
    };

    auto fillRect = [&](int x, int y, int w, int h, int t) {
        for (int i = y; i < y + h; ++i) {
            for (int j = x; j < x + w; ++j) {
                setTile(j, i, t);
            }
        }
    };
    
    // Draw Border logic could be added but let's just create rooms.
    
    // 1. Central Hub (15, 10) size 10x8
    fillRect(15, 10, 10, 8, 0); // Metal Floor
    
    // 2. Bridge (Top, 18, 2) size 4x4
    fillRect(18, 2, 4, 6, 3); // White Floor
    // Corridor to Bridge
    fillRect(19, 8, 2, 2, 1); // Grate Floor

    // 3. Engine Room (Bottom, 15, 20) size 10x6
    fillRect(15, 20, 10, 6, 2); // Hazard Floor
    // Corridor
    fillRect(19, 18, 2, 2, 1);

    // 4. Quarters (Left, 2, 10) size 8x8
    fillRect(2, 10, 8, 8, 0);
    // Corridor
    fillRect(10, 13, 5, 2, 1);
    
    // 5. Storage (Right, 30, 10) size 8x8
    fillRect(30, 10, 8, 8, 1);
    // Corridor
    fillRect(25, 13, 5, 2, 1);
    
    // Add Props
    setTile(16, 21, 8); // Terminal in Engine
    setTile(23, 21, 9); // Panel in Engine
    setTile(19, 3, 8);  // Terminal in Bridge
    
    // Beds in Quarters
    setTile(3, 11, 11);
    setTile(3, 13, 11);
    setTile(3, 15, 11);
    
    // Crates in Storage
    setTile(32, 12, 10);
    setTile(33, 12, 10);
    setTile(32, 13, 10);
    
    // Walls around rooms are implicitly there because we filled with Wall 4 initially.
    // Need to clean up wall connections (corners) if we want to be fancy.
    // For now, basic walls are fine.
}

void Map::update(float dt) {
    // Static map for now
}

void Map::draw(sf::RenderTarget& target) {
    auto& currentTiles = (m_mode == Mode::Space) ? m_tiles : m_stationTiles;
    std::shared_ptr<sf::Texture> currentTx = (m_mode == Mode::Space) ? m_texture : m_stationTexture;
    
    if (!currentTx) return;

    int texTileSize = (m_mode == Mode::Space) ? 256 : 16;
    const int TEXTURE_COLS = 4;

    // Reset sprite settings based on mode logic in setMode, but ensure here
    m_sprite.setTexture(*currentTx);
    float scale = (float)TILE_SIZE / (float)texTileSize;
    m_sprite.setScale(sf::Vector2f(scale, scale));

    for (int y = 0; y < ROWS; ++y)
    {
        for (int x = 0; x < COLS; ++x)
        {
            int t = currentTiles[y * COLS + x];
            
            // Calculate texture rect
            int tx = (t % TEXTURE_COLS) * texTileSize;
            int ty = (t / TEXTURE_COLS) * texTileSize;
            
            m_sprite.setTextureRect(sf::IntRect(sf::Vector2i(tx, ty), sf::Vector2i(texTileSize, texTileSize)));
            m_sprite.setPosition(sf::Vector2f((float)(x * TILE_SIZE), (float)(y * TILE_SIZE)));
            
            target.draw(m_sprite);
        }
    }
}

int Map::getTileType(int x, int y) const {
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return 1; 
    if (m_mode == Mode::Space) return m_tiles[y * COLS + x];
    return m_stationTiles[y * COLS + x];
}

int Map::getTileAt(float x, float y) const {
    int tx = (int)(x / TILE_SIZE);
    int ty = (int)(y / TILE_SIZE);
    return getTileType(tx, ty);
}

bool Map::isSolid(int tileId) const {
    if (m_mode == Mode::Space) {
        // 8-11: Asteroids
        // 12-15: Black Hole
        if (tileId >= 8 && tileId <= 15) return true;
        return false;
    } else {
        // Station Logic
        // 0-3 Floors (Walkable)
        // 4-7 Walls (Solid)
        // 8-11 Props (Solid)
        // 12,13 Closed Doors (Solid)
        // 14 Open Door (Walkable)
        // 15 Airlock (Solid?) Let's make it solid border.
        if (tileId >= 4 && tileId <= 13) return true;
        if (tileId == 15) return true;
        return false;
    }
}

void Map::destroyTile(int x, int y) {
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return;
    
    if (m_mode == Mode::Station) return; // Cannot destroy station tiles
    
    // Only destroy asteroids (8-11)
    if (m_tiles[y * COLS + x] >= 8 && m_tiles[y * COLS + x] <= 11) {
        m_tiles[y * COLS + x] = 0; // Turn to void
    }
}

std::vector<sf::Vector2f> Map::getBlackholeLocations() const {
    std::vector<sf::Vector2f> locs;
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            int t = m_tiles[y * COLS + x];
            if (t >= 12 && t <= 15) {
                locs.push_back(sf::Vector2f((x * TILE_SIZE) + 8.f, (y * TILE_SIZE) + 8.f));
            }
        }
    }
    return locs;
}
