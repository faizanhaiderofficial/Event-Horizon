#include "../include/Enemy.hpp"
#include <cmath>

Enemy::Enemy(sf::Vector2f startPos, int type)
    : m_type(type)
    , m_position(startPos)
    , m_isDead(false)
    , m_rotation(0.f)
    , m_texture(ResourceManager::get().getTexture("assets/alien_sprites.png"))
    , m_sprite(*m_texture)
{
    // SIMPLIFIED: Use full texture for now to ensure visibility
    // The texture is 64x64 with 4 ships in 2x2 grid
    // For now, just show one quarter based on type
    
    sf::Vector2u texSize = m_texture->getSize();
    int halfW = texSize.x / 2;
    int halfH = texSize.y / 2;
    
    // Pick quadrant based on type (0=top-left, 1=top-right, 2=bottom-left, 3=bottom-right)
    int tx = (type % 2) * halfW;
    int ty = (type / 2) * halfH;
    
    m_sprite.setTextureRect(sf::IntRect({tx, ty}, {halfW, halfH}));
    m_sprite.setOrigin({halfW / 2.f, halfH / 2.f});
    m_sprite.setScale({0.08f, 0.08f}); // Much smaller to match player ship size
    
    // Stats
    m_health = 1 + type; // Stronger variants
    m_velocity = sf::Vector2f(0.f, 0.f);
}

void Enemy::update(float dt, sf::Vector2f playerPos) {
    if (m_isDead) return;

    // AI: Simple Chase
    sf::Vector2f dir = playerPos - m_position;
    float len = std::sqrt(dir.x*dir.x + dir.y*dir.y);
    
    float speed = 80.f + (m_type * 10.f); // Different speeds
    
    if (len > 0.f) {
        dir /= len;
        m_velocity = dir * speed;
        
        // Rotate towards player
        float angle = std::atan2(dir.y, dir.x) * 180.f / 3.14159f;
        m_rotation = angle + 90.f; // +90 if sprite faces up, 0 if right. Assuming up-facing like player. 
        // Actually player ref says sprite faces up. Let's assume aliens do too.
    }
    
    m_position += m_velocity * dt;
    m_sprite.setPosition(m_position);
    m_sprite.setRotation(sf::degrees(m_rotation));
}

void Enemy::draw(sf::RenderTarget& target) {
    if (!m_isDead) target.draw(m_sprite);
}

sf::FloatRect Enemy::getBounds() const {
    return m_sprite.getGlobalBounds();
}

void Enemy::takeDamage(int amount) {
    m_health -= amount;
    if (m_health <= 0) m_isDead = true;
}
