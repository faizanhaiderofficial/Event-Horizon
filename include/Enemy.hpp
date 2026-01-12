#pragma once
#include <SFML/Graphics.hpp>
#include <memory>
#include "ResourceManager.hpp"

class Enemy {
public:
    Enemy(sf::Vector2f startPos, int type);

    void update(float dt, sf::Vector2f playerPos);
    void draw(sf::RenderTarget& target);
    
    sf::Vector2f getPosition() const { return m_position; }
    sf::FloatRect getBounds() const;
    bool isDead() const { return m_isDead; }
    void takeDamage(int amount);

private:
    std::shared_ptr<sf::Texture> m_texture;
    sf::Sprite m_sprite;
    
    sf::Vector2f m_position;
    sf::Vector2f m_velocity;
    
    int m_type;
    int m_health;
    bool m_isDead;
    float m_rotation;
};
