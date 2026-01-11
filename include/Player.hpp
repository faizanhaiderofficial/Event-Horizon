#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <memory>
#include "Projectile.hpp"
#include "ParticleSystem.hpp" 

class Map; 

class Player {
public:
    Player();

    void update(float dt, Map& map, ParticleSystem& particles);
    void draw(sf::RenderTarget& target);
    
    sf::Vector2f getCenter() const;
    void setPosition(sf::Vector2f pos);

    void setAstronautMode(bool enable);
    bool isAstronaut() const { return m_isAstronaut; }

private:
    void handleInput(float dt);
    void updateAnimation(float dt);
    bool checkCollision(sf::Vector2f newPos, const Map& map);
    void shoot();

    // Visuals
    std::shared_ptr<sf::Texture> m_texture; // Ship
    std::shared_ptr<sf::Texture> m_astroTexture; // Astronaut
    sf::Sprite m_sprite;
    
    bool m_isAstronaut;
    
    // Projectiles
    std::vector<Projectile> m_projectiles;
    float m_shootTimer;

    // Animation
    struct AnimSet { std::vector<sf::IntRect> frames; float frameTime = 0.12f; };
    std::vector<AnimSet> m_anims;
    int m_dirRow; // 0=down, 1=left, 2=right, 3=up (mapped from velocity)
    size_t m_animFrame;
    float m_animTimer;
    bool m_moving;

    // Movement
    sf::Vector2f m_position;
    sf::Vector2f m_velocity;
    sf::Vector2f m_acceleration;
    float m_maxSpeed;
    float m_friction;
    float m_accelRate;
    float m_currentRotation;

    // Jump
    bool m_jumping;
    float m_jumpTimer;
    float m_verticalOffset; // For visual jump
    
    // Constants
    const float JUMP_DURATION = 0.36f;
    const float JUMP_HEIGHT = 8.f;
};
