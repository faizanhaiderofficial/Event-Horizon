#include "../include/Player.hpp"
#include "../include/Map.hpp"
#include "../include/ResourceManager.hpp"
#include <cmath>
#include <iostream>
#include <iostream>
#include <algorithm>
#include "../include/Enemy.hpp"

Player::Player() 
    : m_dirRow(3) // Start facing up
    , m_animFrame(0)
    , m_animTimer(0.f)
    , m_moving(false)
    , m_maxSpeed(150.f)
    , m_accelRate(800.f)
    , m_friction(500.f)
    , m_currentRotation(0.f)

    , m_texture(ResourceManager::get().getTexture("assets/player_fixed.png"))
    , m_sprite(*m_texture)
    , m_isDead(false)
    , m_hasWon(false)
    , m_deadTimer(0.f)
    , m_verticalOffset(0.f)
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
    
    // Start Position
    m_position = sf::Vector2f(200 * 16.f, 200 * 16.f);
}

// ... (Previous code)

void Player::update(float dt, Map& map, ParticleSystem& particles) {
    if (m_isDead) {
        m_deadTimer -= dt;
        if (m_deadTimer <= 0.f) {
            // Respawn
            m_isDead = false;
            m_hasWon = false; // Reset win state on death (though shouldn't die if won)
            m_position = sf::Vector2f(200 * 16.f, 200 * 16.f); // Base Pos (Center of 400x400)
            m_velocity = sf::Vector2f(0.f, 0.f);
        }
        return; // Don't update physics/input
    }
    
    if (m_hasWon) {
        // Stop movement, just drift or stay still
        m_velocity = sf::Vector2f(0.f, 0.f);
        return; 
    }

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
 
    

    
    // Generic Gravity
    sf::Vector2f gravity(0.f, 0.f);
    auto gravitySources = map.getGravitySources();

    for (const auto& grav : gravitySources) {
        sf::Vector2f toSource = grav.position - m_position;
        float distSq = toSource.x * toSource.x + toSource.y * toSource.y;
        float dist = std::sqrt(distSq);

        // Visual bending
        if (dist < 150.f && (rand() % 20 == 0)) {
            // Only near blackholes (strength > 10000)
            if (grav.strength > 15000000.f) { /* ... */ }
        }

        // Radial Collision (Planet Crash)
        if (dist < grav.radius) {
            if (grav.type == 104) {
                 // Earth! Victory!
                 m_hasWon = true;
                 std::cout << "Sanctuary Reached! Mission Accomplished." << std::endl;
                 return;
            }
            
            // Other planets -> Death
            std::cout << "Crashed into planet! Respawning..." << std::endl;
            m_isDead = true; 
            m_deadTimer = 2.0f;
            particles.spawnEnhancedExplosion(m_position, sf::Color::Red);
            return;
        }

        if (dist < 10.f && grav.strength > 15000000.f) {
            std::cout << "Sucked into blackhole! Respawning..." << std::endl;
            m_isDead = true; 
            m_deadTimer = 2.0f;
            return;
        }

        if (dist > 0.1f) {
            // Newton gravity REMOVED as per user request
            // float force = grav.strength / distSq; 
            // gravity += (toSource / dist) * force;
        }
    }
    
    // m_velocity += gravity * dt * 25.f; // Gravity removed


    // Movement Physics
    sf::Vector2f nextPos = m_position + m_velocity * dt;
    
    // Ship Collision with Map
    // Helper to check what we hit
    auto checkHit = [&](sf::Vector2f pos) -> int {
        float hx = pos.x - 4.f; 
        float hy = pos.y - 8.f; 
        float hw = 8.f;
        float hh = 8.f;
        // Check 4 corners
        int t = map.getTileAt(hx, hy);
        if (map.isSolid(t)) return t;
        t = map.getTileAt(hx+hw, hy);
        if (map.isSolid(t)) return t;
        t = map.getTileAt(hx, hy+hh);
        if (map.isSolid(t)) return t;
        t = map.getTileAt(hx+hw, hy+hh);
        if (map.isSolid(t)) return t;
        
        return 0; // Safe
    };

    // X Collision
    int hitX = checkHit(sf::Vector2f(nextPos.x, m_position.y));
    if (hitX == 0) {
        m_position.x = nextPos.x;
    } else {
        // Check if we hit a planet/star (100-104)
        if (hitX >= 100 && hitX <= 104) {
             m_isDead = true;
             m_deadTimer = 2.0f;
             particles.spawnEnhancedExplosion(m_position, sf::Color::Red);
             return;
        }
        m_velocity.x = 0.f; // Bonk
    }

    // Y Collision
    int hitY = checkHit(sf::Vector2f(m_position.x, nextPos.y));
    if (hitY == 0) {
        m_position.y = nextPos.y;
    } else {
        // Check if we hit a planet/star
        if (hitY >= 100 && hitY <= 104) {
             m_isDead = true;
             m_deadTimer = 2.0f;
             particles.spawnExplosion(m_position, 50, sf::Color::Red);
             particles.spawnExplosion(m_position, 30, sf::Color(255, 128, 0));
             return;
        }
        m_velocity.y = 0.f; // Bonk
    }

    // Rotation Logic (Face velocity) - ONLY FOR SHIP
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
    
    updateAnimation(dt);
}

// void Player::setAstronautMode(bool enable) {} // Removed

void Player::shoot() {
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

    m_dirRow = 3; 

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
    if (!m_isDead) {
        m_sprite.setPosition(sf::Vector2f(std::round(m_position.x), std::round(m_position.y + m_verticalOffset)));
        m_sprite.setRotation(sf::degrees(m_currentRotation)); 
        target.draw(m_sprite);
    }
    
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

void Player::takeDamage(int damage) {
    if (m_isDead || m_hasWon) return;
    // For now, any damage kills
    die();
}

void Player::die() {
    if (m_isDead || m_hasWon) return;
    
    m_isDead = true;
    m_deadTimer = 2.0f;
    // We should probably spawn explosion here too or let caller do it.
}

void Player::checkBulletCollisions(std::vector<Enemy>& enemies, ParticleSystem& particles) {
    for (auto& proj : m_projectiles) {
        if (!proj.active) continue;
        
        sf::FloatRect bulletBounds({{proj.position.x - 3.f, proj.position.y - 1.f}, {6.f, 2.f}});
        
        for (auto& enemy : enemies) {
            if (enemy.isDead()) continue;
            
            sf::FloatRect enemyBounds = enemy.getBounds();
            if (bulletBounds.findIntersection(enemyBounds)) {
                // Hit!
                proj.active = false;
                enemy.takeDamage(1); 
                particles.spawnExplosion(proj.position, 5, sf::Color::Cyan); // Spark
                
                if (enemy.isDead()) {
                     particles.spawnExplosion(enemy.getPosition(), 20, sf::Color::Magenta);
                     // Score?
                }
                break; // Bullet hits one enemy
            }
        }
    }
}

