#include "../include/Player.hpp"
#include "../include/ResourceManager.hpp"
#include <cmath>
#include <iostream>

Player::Player() 
    : m_dirRow(0)
    , m_animFrame(0)
    , m_animTimer(0.f)
    , m_moving(false)
    , m_moveSpeed(90.f)
    , m_jumping(false)
    , m_jumpTimer(0.f)
    , m_verticalOffset(0.f)
    , m_texture(ResourceManager::get().getTexture("assets/player_fixed.png"))
    , m_sprite(*m_texture)
{
    // Clean, standard sprite sheet setup
    // Clean, standard sprite sheet setup
    if (m_texture->getSize().x > 0) {
        // High-Res (1024x1024) texture requires Smoothing to look good when downscaled!
        m_texture->setSmooth(true); 
        m_texture->setRepeated(false);
        m_sprite.setTexture(*m_texture);
        
        // Generated sprite sheet is a standard 4x4 grid
        int cols = 4;
        int rows = 4;
        int frameW = m_texture->getSize().x / cols;
        int frameH = m_texture->getSize().y / rows;

        std::cout << "[Player] New Sprite Sheet. Frame Size: " << frameW << "x" << frameH << std::endl;

        m_anims.resize(rows);
        for (int r = 0; r < rows; ++r) {
            for (int c = 0; c < cols; ++c) {
                m_anims[r].frames.push_back(sf::IntRect(
                    sf::Vector2i(c * frameW, r * frameH), 
                    sf::Vector2i(frameW, frameH)
                ));
            }
        }
        
        m_sprite.setOrigin(sf::Vector2f(frameW / 2.f, frameH - 2.f)); // center bottom
        
        // Target visual size: 32px (Bigger and smoother)
        float desiredSize = 32.f;
        float scale = desiredSize / (float)frameW;
        m_sprite.setScale(sf::Vector2f(scale, scale));
    }
    
    // Set initial position (center of map roughly)
    // 40 tiles * 16 = 640. Center ~ 320. 
    // Map gen: Col 20 is solid (type 1). Spawning at 19 to avoid being stuck.
    m_position = sf::Vector2f(19 * 16.f, 15 * 16.f);
}

void Player::update(float dt, const Map& map) {
    handleInput();

    // Move
    if (m_moving) {
        // Normalize
        float len = std::sqrt(m_velocity.x * m_velocity.x + m_velocity.y * m_velocity.y);
        if (len > 0.f) m_velocity /= len;

        // Determine direction row for animation
        // New Sprite Sheet Layout (from Prompt):
        // Row 0: Down
        // Row 1: Left
        // Row 2: Right
        // Row 3: Up
        
        if (std::abs(m_velocity.x) > std::abs(m_velocity.y)) {
             // X Movement
             m_dirRow = (m_velocity.x < 0) ? 1 : 2; // Left=1, Right=2
        } else {
             // Y Movement
             m_dirRow = (m_velocity.y < 0) ? 3 : 0; // Up=3, Down=0
        }

        // Apply movement
        sf::Vector2f nextPos = m_position;
        nextPos.x += m_velocity.x * m_moveSpeed * dt;
        if (!checkCollision(nextPos, map)) m_position.x = nextPos.x;

        nextPos = m_position; // reset to current valid x
        nextPos.y += m_velocity.y * m_moveSpeed * dt;
        if (!checkCollision(sf::Vector2f(m_position.x, nextPos.y), map)) m_position.y = nextPos.y;
    }

    // Jump Logic
    if (m_jumping) {
        m_jumpTimer -= dt;
        float t = 1.0f - std::max(0.f, m_jumpTimer) / JUMP_DURATION; // 0..1
        // parabola
        m_verticalOffset = -JUMP_HEIGHT * 4.f * t * (1.f - t);
        
        if (m_jumpTimer <= 0.f) {
            m_jumping = false;
            m_jumpTimer = 0.f;
            m_verticalOffset = 0.f;
        }
    }

    updateAnimation(dt);
}

void Player::handleInput() {
    m_velocity = sf::Vector2f(0.f, 0.f);
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Left))  m_velocity.x = -1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Right)) m_velocity.x =  1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Up))    m_velocity.y = -1.f;
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Down))  m_velocity.y =  1.f;

    m_moving = (m_velocity.x != 0.f || m_velocity.y != 0.f);

    // Jump
    if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Space)) {
        if (!m_jumping && m_jumpTimer <= 0.f) { // Simple debounce
            m_jumping = true; 
            m_jumpTimer = JUMP_DURATION;
        }
    }
}

bool Player::checkCollision(sf::Vector2f newPos, const Map& map) {
    // 8x8 hitbox at bottom center
    float hx = newPos.x - 4.f; // sprite origin is center, so -4
    float hy = newPos.y - 8.f; // origin is bottom, so -8
    float hw = 8.f;
    float hh = 8.f;

    auto isSolidLocal = [&](float x, float y) {
        int t = map.getTileAt(x, y);
        
        // Use Map's central definition of solidity
        if (map.isSolid(t)) return true;

        // OOB is solid
        if (x < 0 || y < 0 || x >= Map::COLS * Map::TILE_SIZE || y >= Map::ROWS * Map::TILE_SIZE) return true;
        return false;
    };

    return isSolidLocal(hx, hy) || isSolidLocal(hx + hw, hy) || 
           isSolidLocal(hx, hy + hh) || isSolidLocal(hx + hw, hy + hh);
}

void Player::updateAnimation(float dt) {
    if (m_anims.empty()) return;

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
    // Sprite origin is bottom center.
    m_sprite.setPosition(sf::Vector2f(std::round(m_position.x), std::round(m_position.y + m_verticalOffset)));
    target.draw(m_sprite);
}

sf::Vector2f Player::getPosition() const {
    return m_position;
}

void Player::setPosition(sf::Vector2f pos) {
    m_position = pos;
}

sf::Vector2f Player::getCenter() const {
    // Position is bottom center of sprite
    return sf::Vector2f(m_position.x, m_position.y - 8.f);
}
