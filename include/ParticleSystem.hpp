#pragma once
#include <SFML/Graphics.hpp>
#include <vector>
#include <cmath>

struct Particle {
    sf::Vector2f position;
    sf::Vector2f velocity;
    sf::Color color;
    float lifetime;
    float maxLifetime;
};

class ParticleSystem {
public:
    ParticleSystem();
    
    void addParticle(sf::Vector2f pos, sf::Vector2f vel, sf::Color color, float lifetime);
    void update(float dt, const std::vector<sf::Vector2f>& blackholes);
    void draw(sf::RenderTarget& target);
    
    void spawnExplosion(sf::Vector2f pos, int count, sf::Color color);

private:
    std::vector<Particle> m_particles;
    sf::VertexArray m_vertices;
};
