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
    
    bool hasWon() const { return m_hasWon; }
    bool isDead() const { return m_isDead; } // Added accessor
    void die(); // Public method to kill player
    void takeDamage(int damage); // Added takeDamage method
    
    // Bullet Collision Logic
    // Returns indices of killed enemies (or handles it internally if we pass vector)
    // Actually, passing vector is easiest for now.
    // Forward declare Enemy? Or include Enemy.hpp? 
    // Enemy.hpp includes ResourceManager, harmless.
    // But circular dependency if Enemy includes Player (it doesn't).
    // Let's forward declare class Enemy; in header.
    void checkBulletCollisions(std::vector<class Enemy>& enemies, ParticleSystem& particles);
    
    const sf::Sprite& getSprite() const { return m_sprite; }

private:
    void handleInput(float dt);
    void updateAnimation(float dt);
    bool checkCollision(sf::Vector2f newPos, const Map& map);
    void shoot();

    // Visuals
    std::shared_ptr<sf::Texture> m_texture; // Ship

    sf::Sprite m_sprite;
    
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
    
    // Death
    bool m_isDead;
    bool m_hasWon;
    float m_deadTimer;

    float m_verticalOffset; // For visual jump
};
