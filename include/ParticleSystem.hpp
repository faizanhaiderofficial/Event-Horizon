#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>
#include "Map.hpp" // For GravitySource definition

struct Particle {
    sf::Vector2f position;
    sf::Vector2f velocity;
    sf::Color color;
    float lifetime;
    float maxLifetime;
};

struct AnimatedParticle {
    sf::Vector2f position;
    float timer;
    float maxTime;
    int currentFrame;
    int totalFrames;
    float rotation;
    float scale;
};

class ParticleSystem {
public:
    ParticleSystem();
    
    void addParticle(sf::Vector2f pos, sf::Vector2f vel, sf::Color color, float lifetime);
    void update(float dt, const std::vector<class Map::GravitySource>& gravitySources);
    void draw(sf::RenderTarget& target);
    
    void spawnExplosion(sf::Vector2f pos, int count, sf::Color color);
    void spawnEnhancedExplosion(sf::Vector2f pos, sf::Color color);

private:
    std::vector<Particle> m_particles;
    std::vector<AnimatedParticle> m_explosions;
    sf::VertexArray m_vertices;
    
    std::shared_ptr<sf::Texture> m_explosionTexture;
};
