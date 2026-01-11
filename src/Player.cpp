#include "../include/Player.hpp"
#include "../include/Map.hpp"
#include "../include/ResourceManager.hpp"
#include <cmath>
#include <iostream>
#include <algorithm>

Player::Player() 
    : m_dirRow(3) // Start facing up
    , m_animFrame(0)
    , m_animTimer(0.f)
    , m_moving(false)
    , m_maxSpeed(150.f)
    , m_accelRate(800.f)
    , m_friction(500.f)
    , m_currentRotation(0.f)
    , m_jumping(false)
    , m_jumpTimer(0.f)
    , m_verticalOffset(0.f)
    , m_texture(ResourceManager::get().getTexture("assets/player_fixed.png"))
    , m_astroTexture(ResourceManager::get().getTexture("assets/astronaut_fixed.png"))
    , m_sprite(*m_texture)
    , m_isAstronaut(false)
{
    // Clean, standard sprite sheet setup
    if (m_texture->getSize().x > 0) {
        m_texture->setSmooth(true); 
        m_sprite.setTexture(*m_texture);
        // ... (Keep existing Ship Setup loop) ...
        int cols = 4;
        int rows = 4;
        int frameW = m_texture->getSize().x / cols;
        int frameH = m_texture->getSize().y / rows;
        
        m_anims.resize(rows);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                m_anims[r].frames.push_back(sf::IntRect(
                    sf::Vector2i(c * frameW, r * frameH), 
                    sf::Vector2i(frameW, frameH)
                ));
            }
        }
        m_sprite.setOrigin(sf::Vector2f(frameW / 2.f, frameH / 2.f));
        
        // Dynamic Scaling to target size (e.g. 48px width)
        float targetSize = 48.f; 
        float scale = targetSize / (float)frameW;
        m_sprite.setScale(sf::Vector2f(scale, scale)); 
    }
    
    m_position = sf::Vector2f(19 * 16.f, 15 * 16.f);
}

// ... (Previous code)

void Player::update(float dt, Map& map, ParticleSystem& particles) {
    handleInput(dt);

    // Fire Cooldown
    if (m_shootTimer > 0.f) m_shootTimer -= dt;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space) || sf::Mouse::isButtonPressed(sf::Mouse::Button::Left)) {
        shoot();
    }

    // Update Projectiles
    for (auto& proj : m_projectiles) {
        if (!proj.active) continue;
        
        proj.position += proj.velocity * dt;
        proj.lifetime -= dt;
        
        if (proj.lifetime <= 0.f) {
            proj.active = false;
            continue;
        }

        // Map Collision (Destroy Asteroids)
        int tx = (int)(proj.position.x / 16.f);
        int ty = (int)(proj.position.y / 16.f);
        
        // Check bounds
        if (tx >= 0 && tx < Map::COLS && ty >= 0 && ty < Map::ROWS) {
             int tileId = map.getTileType(tx, ty);
             if (map.isSolid(tileId)) {
                 proj.active = false; // Destroy bullet
                 
                 // If asteroid, destroy it!
                 if (tileId >= 8 && tileId <= 11) {
                     map.destroyTile(tx, ty);
                     particles.spawnExplosion(proj.position, 10, sf::Color(150, 150, 150));
                 } else {
                     // Just hit a wall (if any)
                     particles.spawnExplosion(proj.position, 5, sf::Color::White); // Spark
                 }
             }
        }
    }
    
    // Remove inactive projectiles
    m_projectiles.erase(std::remove_if(m_projectiles.begin(), m_projectiles.end(), 
        [](const Projectile& p) { return !p.active; }), m_projectiles.end());

    // ... (Keep existing blackhole & gravity logic) ...
    int tx = (int)(m_position.x / 16.f);
    int ty = (int)(m_position.y / 16.f);
    int range = 5; 
    
    sf::Vector2f gravity(0.f, 0.f);
    
    auto blackholes = map.getBlackholeLocations();

    for (int y = ty - range; y <= ty + range; ++y) {
        for (int x = tx - range; x <= tx + range; ++x) {
            int t = map.getTileType(x, y);
            if (t >= 12 && t <= 15) { // Blackhole
                sf::Vector2f holePos((x * 16.f) + 8.f, (y * 16.f) + 8.f);
                sf::Vector2f toHole = holePos - m_position;
                float distSq = toHole.x * toHole.x + toHole.y * toHole.y;
                float dist = std::sqrt(distSq);
                
                // Spawn "Bending Light" particles occasionally near player if close to blackhole
                if (dist < 100.f && (rand() % 10 == 0)) {
                    sf::Vector2f pPos = m_position + sf::Vector2f((float)(rand()%20-10), (float)(rand()%20-10));
                    particles.addParticle(pPos, sf::Vector2f(0.f, 0.f), sf::Color::Magenta, 1.0f);
                }

                if (dist < 10.f) {
                    std::cout << "Sucked into blackhole! Respawning..." << std::endl;
                    m_position = sf::Vector2f(320.f, 240.f); 
                    m_velocity = sf::Vector2f(0.f, 0.f);
                    return;
                }

                if (dist > 0.1f) {
                    float force = 3000.f / distSq; 
                    gravity += (toHole / dist) * force;
                }
            }
        }
    }
    
    // ... (Gravity Logic - Only for Ship?)
    // Actually gravity pulling astronaut is funny/cool, let's keep it or disable?
    // Among Us style usually has artificial gravity. Let's disable blackhole pull for now.
    if (!m_isAstronaut) {
         m_velocity += gravity * dt;
    }

    // Movement Physics
    sf::Vector2f nextPos = m_position + m_velocity * dt;
    
    if (!m_isAstronaut) {
        // Ship Collision with Map
        // X Collision
        if (!checkCollision(sf::Vector2f(nextPos.x, m_position.y), map)) {
            m_position.x = nextPos.x;
        } else {
            m_velocity.x = 0.f; // Bonk
        }

        // Y Collision
        if (!checkCollision(sf::Vector2f(m_position.x, nextPos.y), map)) {
            m_position.y = nextPos.y;
        } else {
            m_velocity.y = 0.f; // Bonk
        }
    } else {
        // Astronaut Collision (Simple Room Bounds)
        // Room is roughly -500 to 500? Sprite is 1000x1000 centered at -500,-500? 
        // Wait, m_interiorSprite setPosition(-500,-500). TextureRect 1000x1000.
        // So bounds are -500 to 500.
        float limit = 450.f;
        if (nextPos.x < -limit) nextPos.x = -limit;
        if (nextPos.x > limit)  nextPos.x = limit;
        if (nextPos.y < -limit) nextPos.y = -limit;
        if (nextPos.y > limit)  nextPos.y = limit;
        
        m_position = nextPos;
    }

    // Rotation Logic (Face velocity) - ONLY FOR SHIP
    if (!m_isAstronaut) {
        float speed = std::sqrt(m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y);
        if (speed > 10.f) { 
            float targetRotation = std::atan2(m_velocity.y, m_velocity.x) * 180.f / 3.14159f;
            targetRotation += 90.f; 
    
            float diff = targetRotation - m_currentRotation;
            while (diff < -180.f) diff += 360.f;
            while (diff > 180.f) diff -= 360.f;
            
            m_currentRotation += diff * 10.f * dt; 
        }
        m_moving = speed > 5.f;
    } else {
        // Astronaut Moving
        m_moving = (m_velocity.x != 0.f || m_velocity.y != 0.f);
    }
    
    updateAnimation(dt);
}

void Player::setAstronautMode(bool enable) {
    m_isAstronaut = enable;
    if (enable) {
        m_sprite.setTexture(*m_astroTexture);
        m_currentRotation = 0.f; // Reset rotation so draw() doesn't spin us
        
        // Setup Astronaut Anims (assuming 4x4 like ship for now, simpler)
        // If the generated sprite sheet is typical: Row 0=Down, 1=Left, 2=Right, 3=Up? 
        // Or Up/Down/Left/Right. Let's assume standard 4x4 grid.
        int cols = 4;
        int rows = 4;
        sf::Vector2u size = m_astroTexture->getSize();
        int frameW = size.x / cols;
        int frameH = size.y / rows;
        
        m_anims.clear();
        m_anims.resize(rows);
        for (int r = 0; r < rows; ++r) {
             for (int c = 0; c < cols; ++c) {
                 m_anims[r].frames.push_back(sf::IntRect({c*frameW, r*frameH}, {frameW, frameH}));
             }
        }
        m_sprite.setOrigin(sf::Vector2f(frameW/2.f, frameH/2.f));
        
        // Dynamic Scale to target height (e.g. 42px)
        // detailed 16x16 pixel art usually is rendered larger, but let's stick to visible but contained.
        // Dynamic Scale to target height
        // New Sprite Sheet is clean. Let's make player reasonably sized.
        float targetH = 20.f; // Closer to tile size (16) but distinct
        float scale = targetH / (float)frameH;
        m_sprite.setScale(sf::Vector2f(scale, scale)); 
    } else {
        m_sprite.setTexture(*m_texture);
        // Reset Ship Anims logic...
        int cols = 4;
        int rows = 4;
        sf::Vector2u size = m_texture->getSize();
        int frameW = size.x / cols;
        int frameH = size.y / rows;
        
        m_anims.clear();
        m_anims.resize(rows);
        for (int r = 0; r < rows; ++r) {
             for (int c = 0; c < cols; ++c) {
                 m_anims[r].frames.push_back(sf::IntRect({c*frameW, r*frameH}, {frameW, frameH}));
             }
        }
        m_sprite.setOrigin(sf::Vector2f(frameW/2.f, frameH/2.f));
        m_sprite.setScale(sf::Vector2f(2.f, 2.f));
    }
}

void Player::shoot() {
    if (m_isAstronaut) return; // No shooting in station
    if (m_shootTimer > 0.f) return;
    
    // Fire in direction of rotation
    float rad = (m_currentRotation - 90.f) * 3.14159f / 180.f;
    float speed = 400.f;
    
    Projectile p;
    // Spawn at nose of ship (rotated)
    // 12px offset seems about right for 32px sprite
    p.position = m_position + sf::Vector2f(std::cos(rad) * 12.f, std::sin(rad) * 12.f); 
    p.velocity = sf::Vector2f(std::cos(rad) * speed, std::sin(rad) * speed);
    p.lifetime = 2.0f;
    p.active = true;
    m_projectiles.push_back(p);
    
    m_shootTimer = 0.2f; 
}

void Player::handleInput(float dt) {
    if (m_isAstronaut) {
        // Walking Physics (Direct Control)
        m_velocity = sf::Vector2f(0.f, 0.f);
        float speed = 100.f; // Walk speed
        
        // Sprite Sheet Row Mapping for "astronaut_fixed.png":
        // Row 0: Walk Down
        // Row 1: Walk Left
        // Row 2: Walk Right
        // Row 3: Walk Up
        
        float currentScale = std::abs(m_sprite.getScale().x);

        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W)) { 
            m_velocity.y = -speed; 
            m_dirRow = 3; // Up
            m_sprite.setScale(sf::Vector2f(currentScale, currentScale));
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S)) { 
            m_velocity.y =  speed; 
            m_dirRow = 0; // Down
            m_sprite.setScale(sf::Vector2f(currentScale, currentScale));
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A)) { 
            m_velocity.x = -speed; 
            m_dirRow = 1; // Left
            m_sprite.setScale(sf::Vector2f(currentScale, currentScale));
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) { 
            m_velocity.x =  speed; 
            m_dirRow = 2; // Right
            m_sprite.setScale(sf::Vector2f(currentScale, currentScale));
        }
        
        // Diagonal normalization
        if (m_velocity.x != 0.f && m_velocity.y != 0.f) m_velocity *= 0.707f;
        
        return; // Skip ship physics
    }

    // Ship Physics (Drift)
    sf::Vector2f input(0.f, 0.f);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::A))  input.x = -1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::D)) input.x =  1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::W))    input.y = -1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down) || sf::Keyboard::isKeyPressed(sf::Keyboard::Key::S))  input.y =  1.f;

    // Normalize Input
    float len = std::sqrt(input.x * input.x + input.y * input.y);
    if (len > 0.f) input /= len;

    // Acceleration
    if (len > 0.f) {
        m_velocity += input * m_accelRate * dt;
    } else {
        // Friction
        float currentSpeed = std::sqrt(m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y);
        if (currentSpeed > 0.f) {
            float drop = m_friction * dt;
            float newSpeed = std::max(0.f, currentSpeed - drop);
            m_velocity *= (newSpeed / currentSpeed);
        }
    }

    // Clamp Speed
    float currentSpeed = std::sqrt(m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y);
    if (currentSpeed > m_maxSpeed) {
        m_velocity = (m_velocity / currentSpeed) * m_maxSpeed;
    }

    // Jump (Only in Astronaut Mode)
    if (m_isAstronaut && sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)) {
        if (!m_jumping && m_jumpTimer <= 0.f) { 
            m_jumping = true; 
            m_jumpTimer = JUMP_DURATION;
        }
    }
}

bool Player::checkCollision(sf::Vector2f newPos, const Map& map) {
    // 8x8 hitbox at bottom center
    float hx = newPos.x - 4.f; 
    float hy = newPos.y - 8.f; 
    float hw = 8.f;
    float hh = 8.f;

    auto isSolidLocal = [&](float x, float y) {
        int t = map.getTileAt(x, y);
        if (map.isSolid(t)) return true;
        if (x < 0 || y < 0 || x >= Map::COLS * Map::TILE_SIZE || y >= Map::ROWS * Map::TILE_SIZE) return true;
        return false;
    };

    return isSolidLocal(hx, hy) || isSolidLocal(hx + hw, hy) || 
           isSolidLocal(hx, hy + hh) || isSolidLocal(hx + hw, hy + hh);
}

void Player::updateAnimation(float dt) {
    if (m_anims.empty()) return;

    // Always use Row 3 (Up/Forward) for the ship logic now... UNLESS Astronaut
    if (!m_isAstronaut) {
        m_dirRow = 3; 
    } 

    if (m_moving) {
        m_animTimer += dt;
        if (m_animTimer >= m_anims[m_dirRow].frameTime) {
            m_animTimer = 0.f;
            m_animFrame = (m_animFrame + 1) % m_anims[m_dirRow].frames.size();
        }
    } else {
        m_animFrame = 0;
        m_animTimer = 0.f;
    }
    m_sprite.setTextureRect(m_anims[m_dirRow].frames[m_animFrame]);
}

void Player::draw(sf::RenderTarget& target) {
    // Apply position + jump offset
    m_sprite.setPosition(sf::Vector2f(std::round(m_position.x), std::round(m_position.y + m_verticalOffset)));
    m_sprite.setRotation(sf::degrees(m_currentRotation)); 
    target.draw(m_sprite);
    
    // Draw Projectiles
    // Using a small rectangle for better visibility than a 1px line
    sf::RectangleShape bullet(sf::Vector2f(6.f, 2.f));
    bullet.setOrigin(sf::Vector2f(3.f, 1.f)); // Center
    bullet.setFillColor(sf::Color::Cyan);

    for (const auto& p : m_projectiles) {
        if (!p.active) continue;
        
        bullet.setPosition(p.position);
        // Rotate bullet to face travel direction
        float angle = std::atan2(p.velocity.y, p.velocity.x) * 180.f / 3.14159f;
        bullet.setRotation(sf::degrees(angle));
        
        target.draw(bullet);
    }
}

sf::Vector2f Player::getCenter() const {
    // Position is bottom center of sprite
    return sf::Vector2f(m_position.x, m_position.y - 8.f);
}

void Player::setPosition(sf::Vector2f pos) {
    m_position = pos;
}
