#pragma once
#include <SFML/Graphics.hpp>
#include "Map.hpp"
#include <memory>
#include <vector>

class Player {
public:
    Player();

    void update(float dt, const Map& map);
    void draw(sf::RenderTarget& target);

    sf::Vector2f getPosition() const;
    void setPosition(sf::Vector2f pos);

    // Camera helper
    sf::Vector2f getCenter() const;

private:
    void handleInput();
    void updateAnimation(float dt);
    bool checkCollision(sf::Vector2f newPos, const Map& map);

    std::shared_ptr<sf::Texture> m_texture;
    sf::Sprite m_sprite;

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
    float m_moveSpeed;

    // Jump
    bool m_jumping;
    float m_jumpTimer;
    float m_verticalOffset; // For visual jump
    
    // Constants
    const float JUMP_DURATION = 0.36f;
    const float JUMP_HEIGHT = 8.f;
};
