#include "../include/Map.hpp"
#include "../include/ResourceManager.hpp"

#include <iostream>
#include <random>

Map::Map() 
    : m_texture(ResourceManager::get().getTextureWithMask("assets/tileset.png", sf::Color::Black))
    , m_bgTexture(ResourceManager::get().getTexture("assets/clean_bg.png"))
    , m_objectsTexture(ResourceManager::get().getTextureWithMask("assets/space_objects.png", sf::Color::Black))
    , m_earthTexture(ResourceManager::get().getTextureWithMask("assets/earth.png", sf::Color::Black))
    , m_asteroidTexture(ResourceManager::get().getTextureWithMask("assets/asteroid_overlay.png", sf::Color::Black))
    , m_sprite(*m_texture)
    , m_bgSprite(*m_bgTexture)
    , m_objSprite(*m_objectsTexture)
    , m_earthSprite(*m_earthTexture)
    , m_asteroidSprite(*m_asteroidTexture)
{
    m_tiles.resize(COLS * ROWS, 0);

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

    // 1. Clear Tiles (0 is now Void/Transparent)
    std::fill(m_tiles.begin(), m_tiles.end(), 0);

    // 2. No Nebula per-tile generation (using BG image now)
    // 3. Scatter Asteroids (Tiles 8-11 in tileset.png still valid? 
    //    User wants "clean background". 
    //    If tileset.png asteroids are on black background, they will look bad on top of starry background.
    //    If tileset.png has transparent background, it is fine.
    //    Assuming tileset.png is transparent.
    
    // 4. Place Cosmic Objects (Planets, etc)
    // We will store them in m_tiles? 
    // No, Map::draw separates logic. 
    // Let's use special tile IDs for big objects?
    // Or just store a separate list of "SpaceObjects" like blackholes.
    // Current Map implementation uses a grid. 
    // I will hijack high Tile IDs for Custom Objects.
    // IDs 100+ = Custom Objects.
    
    // Place Sun (100) - Far from center
    m_tiles[100 * COLS + 300] = 100;

    // Place Planets (101, 102)
    m_tiles[320 * COLS + 50] = 101;
    m_tiles[90 * COLS + 120] = 102;
    
    // Place Blackhole (103) - Corner
    m_tiles[380 * COLS + 380] = 103;
    
    // Place Earth (104) - Random Location far from spawning center (200, 200)
    int ex, ey;
    do {
        ex = std::rand() % (COLS - 40) + 20; // Margin of 20
        ey = std::rand() % (ROWS - 40) + 20;
    } while (abs(ex - 200) < 100 && abs(ey - 200) < 100); // Ensure at least 100 tiles away from center

    m_tiles[ey * COLS + ex] = 104;
    m_earthPos = sf::Vector2f(ex * TILE_SIZE + 8.f, ey * TILE_SIZE + 8.f);
    
    // Asteroids
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
             if (m_tiles[y * COLS + x] >= 100) continue; // Don't overwrite objects
             // Spawn Area Protection (Center 200,200)
             if (x > 180 && x < 220 && y > 180 && y < 220) continue; 
             
             // Reduced spawn rate from 0.03 to 0.005 (0.5%) for sparse feel
             if (chance(rng) < 0.002f) { // Even sparser for huge map
                 m_tiles[y * COLS + x] = asteroidVar(rng); // 8-11
             }
        } 
    }
    
    
    // generateStation(); // Removed
}

// Void Map::update(float dt) (kept above empty)
void Map::update(float dt) {}

sf::Vector2f Map::getEarthPosition() const {
    return m_earthPos;
}

void Map::draw(sf::RenderTarget& target) {
    if (!m_texture) return;

    // Draw Background
    if (m_bgTexture) {
         if (m_bgTexture->isRepeated() == false) m_bgTexture->setRepeated(true);
         
         m_bgSprite.setTexture(*m_bgTexture);
         // Scale background down by 4x to make stars look sharper/smaller
         // This requires the texture rect to be 4x larger to cover the same area.
         m_bgSprite.setTextureRect(sf::IntRect(sf::Vector2i(0, 0), sf::Vector2i(COLS * TILE_SIZE * 4, ROWS * TILE_SIZE * 4)));
         m_bgSprite.setScale(sf::Vector2f(0.25f, 0.25f));
         m_bgSprite.setPosition(sf::Vector2f(0.f, 0.f));
         target.draw(m_bgSprite);
    }
    
    // Draw Tiles / Objects
    m_sprite.setTexture(*m_texture); // Asteroids/Tileset
    float scale = (float)TILE_SIZE / 256.f;
    m_sprite.setScale(sf::Vector2f(scale, scale));
    
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            int t = m_tiles[y * COLS + x];
            if (t == 0) continue; // Void/Transparent
            
            if (t == 104) {
                  // Draw Earth
                  if (m_earthTexture) {
                      sf::Vector2u sz = m_earthTexture->getSize();
                      m_earthSprite.setTexture(*m_earthTexture);
                      m_earthSprite.setOrigin(sf::Vector2f(sz.x/2.f, sz.y/2.f));
                      
                      float targetSize = 120.f;
                      float scale = targetSize / (float)sz.x;
                      m_earthSprite.setScale(sf::Vector2f(scale, scale));
                      
                      m_earthSprite.setPosition(sf::Vector2f((x * TILE_SIZE) + 8.f, (y * TILE_SIZE) + 8.f));
                      target.draw(m_earthSprite);
                  }
            } else if (t >= 100) {
                    // Special Object (Sun, Planets, Blackhole)
                    int objId = t - 100; // 0=Sun, 1=P1, 2=P2, 3=Blackhole
                    // Assuming 2x2 grid in space_objects.png
                    sf::Vector2u texSz = m_objectsTexture->getSize();
                    int cellW = texSz.x / 2;
                    int cellH = texSz.y / 2;
                    
                    int c = objId % 2;
                    int r = objId / 2;
                    
                    m_objSprite.setTextureRect(sf::IntRect(sf::Vector2i(c * cellW, r * cellH), sf::Vector2i(cellW, cellH)));
                    m_objSprite.setOrigin(sf::Vector2f(cellW/2.f, cellH/2.f));
                    
                    // Scaling: Making them reasonably big (e.g. 64px)
                    float objScale = 64.f / (float)cellW; 
                    m_objSprite.setScale(sf::Vector2f(objScale, objScale));
                    
                     m_objSprite.setPosition(sf::Vector2f((x * TILE_SIZE) + 8.f, (y * TILE_SIZE) + 8.f));
                     target.draw(m_objSprite);
                } else if (t >= 8 && t <= 11) {
                     // Asteroid Overlay
                     // Use the new transparent overlay texture
                     // There are 4 sprites in a 2x2 grid (assuming generated image structure)
                     // Let's assume the sheet is square.
                     if (m_asteroidTexture) {
                         sf::Vector2u sz = m_asteroidTexture->getSize();
                         int cellW = sz.x / 2;
                         int cellH = sz.y / 2;
                         
                         // Deterministic Randomness based on position
                         int seed = x * 12345 + y * 67890;
                         int variant = (seed % 4); // 0-3
                         
                         int c = variant % 2;
                         int r = variant / 2;
                         
                         m_asteroidSprite.setTexture(*m_asteroidTexture);
                         m_asteroidSprite.setTextureRect(sf::IntRect({c * cellW, r * cellH}, {cellW, cellH}));
                         m_asteroidSprite.setOrigin(sf::Vector2f(cellW/2.f, cellH/2.f));
                         
                         // Random Rotation & Slight Offset
                         float rotation = (float)(seed % 360);
                         float offsetX = (float)((seed % 8) - 4);
                         float offsetY = (float)((seed % 9) - 4);
                         // Varied sizes: 0.4 to 1.6 scale range
                         float scaleVar = 0.4f + (float)(seed % 12) / 10.f; 
                         
                         // Base size ~ 32px
                         float baseScale = 32.f / (float)cellW; 
                         m_asteroidSprite.setScale(sf::Vector2f(baseScale * scaleVar, baseScale * scaleVar));
                         m_asteroidSprite.setRotation(sf::degrees(rotation));
                         
                         m_asteroidSprite.setPosition(sf::Vector2f((x * TILE_SIZE) + 8.f + offsetX, (y * TILE_SIZE) + 8.f + offsetY));
                         target.draw(m_asteroidSprite);
                     }
                } else {
                    // Other Standard Tile (Asteroid from tileset.png, if any are left)
                    // This block will now only draw tiles 1-7, 12-15 if they were ever used.
                    // Asteroids 8-11 are now handled by the new block.
                    int tx = (t % 4) * 256;
                    int ty = (t / 4) * 256;
                    m_sprite.setTextureRect(sf::IntRect({tx, ty}, {256, 256}));
                    m_sprite.setPosition(sf::Vector2f(x * TILE_SIZE, y * TILE_SIZE));
                    target.draw(m_sprite);
                }
        }
    }
}

int Map::getTileType(int x, int y) const {
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return 1; 
    return m_tiles[y * COLS + x];
}

int Map::getTileAt(float x, float y) const {
    int tx = (int)(x / TILE_SIZE);
    int ty = (int)(y / TILE_SIZE);
    return getTileType(tx, ty);
}

bool Map::isSolid(int tileId) const {
    // 103 = Blackhole
    if (tileId == 103) return true;
    
    // 100, 101, 102 = Sun/Planets (Solid)
    if (tileId >= 100 && tileId <= 104) return true; // Include Earth (104)
    
    // 8-11: Asteroids
    if (tileId >= 8 && tileId <= 11) return true;
    
    return false;
}

void Map::destroyTile(int x, int y) {
    if (x < 0 || x >= COLS || y < 0 || y >= ROWS) return;
    
    // Only destroy asteroids (8-11)
    if (m_tiles[y * COLS + x] >= 8 && m_tiles[y * COLS + x] <= 11) {
        m_tiles[y * COLS + x] = 0; // Turn to void
    }
}

std::vector<Map::GravitySource> Map::getGravitySources() const {
    std::vector<GravitySource> sources;
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            int t = m_tiles[y * COLS + x];
            if (t >= 100 && t <= 104) {
                sf::Vector2f pos((x * TILE_SIZE) + 8.f, (y * TILE_SIZE) + 8.f);
                float strength = 0.f;
                float radius = 20.f;
                
                // 100: Sun, 101: P1, 102: P2, 103: Blackhole, 104: Earth
                switch(t) {
                    case 100: strength = 12000000.f; radius = 60.f; break; // Sun 
                    case 101: strength = 6000000.f; radius = 45.f; break; // Planet 1
                    case 102: strength = 8000000.f; radius = 50.f; break; // Planet 2
                    case 103: strength = 20000000.f; radius = 20.f; break; // Blackhole (Small visual but deadly)
                    case 104: strength = 10000000.f; radius = 55.f; break; // Earth
                }
                sources.push_back({pos, strength, radius, t});
            }
        }
    }
    return sources;
}

std::vector<sf::Vector2f> Map::getBlackholeLocations() const {
    std::vector<sf::Vector2f> locs;
    for (int y = 0; y < ROWS; ++y) {
        for (int x = 0; x < COLS; ++x) {
            int t = m_tiles[y * COLS + x];
            if (t == 103) { // Blackhole ID
                locs.push_back(sf::Vector2f((x * TILE_SIZE) + 8.f, (y * TILE_SIZE) + 8.f));
            }
        }
    }
    return locs;
}
