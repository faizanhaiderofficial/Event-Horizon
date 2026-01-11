#include "../include/ParticleSystem.hpp"
#include <algorithm>
#include <cstdint>

ParticleSystem::ParticleSystem() 
    : m_vertices(sf::PrimitiveType::Points)
{
}

void ParticleSystem::addParticle(sf::Vector2f pos, sf::Vector2f vel, sf::Color color, float lifetime) {
    Particle p;
    p.position = pos;
    p.velocity = vel;
    p.color = color;
    p.lifetime = lifetime;
    p.maxLifetime = lifetime;
    m_particles.push_back(p);
}

void ParticleSystem::spawnExplosion(sf::Vector2f pos, int count, sf::Color color) {
    for (int i = 0; i < count; ++i) {
        float angle = (float)(rand() % 360) * 3.14159f / 180.f;
        float speed = (float)(rand() % 100 + 50);
        sf::Vector2f vel(std::cos(angle) * speed, std::sin(angle) * speed);
        float life = 0.5f + (float)(rand() % 10) / 10.f;
        addParticle(pos, vel, color, life);
    }
}

void ParticleSystem::update(float dt, const std::vector<sf::Vector2f>& blackholes) {
    for (auto& p : m_particles) {
        p.lifetime -= dt;

        // Gravity from Blackholes
        for (const auto& bh : blackholes) {
            sf::Vector2f toHole = bh - p.position;
            float distSq = toHole.x * toHole.x + toHole.y * toHole.y;
            float dist = std::sqrt(distSq);

            // Accretion disk pull
            if (dist < 100.f && dist > 5.f) {
                float force = 10000.f / distSq;
                
                // Spiral tangent
                sf::Vector2f tangent(-toHole.y, toHole.x);
                p.velocity += (toHole / dist) * force * dt * 2.f; // Pull in
                p.velocity += (tangent / dist) * force * dt * 0.5f; // Spin
            }
        }

        p.position += p.velocity * dt;
    }

    // Remove dead particles
    m_particles.erase(std::remove_if(m_particles.begin(), m_particles.end(), 
        [](const Particle& p) { return p.lifetime <= 0.f; }), m_particles.end());
}

void ParticleSystem::draw(sf::RenderTarget& target) {
    m_vertices.resize(m_particles.size());
    
    for (size_t i = 0; i < m_particles.size(); ++i) {
        m_vertices[i].position = m_particles[i].position;
        
        // Fade out alpha
        sf::Color c = m_particles[i].color;
        float alphaRatio = m_particles[i].lifetime / m_particles[i].maxLifetime;
        c.a = (std::uint8_t)(alphaRatio * 255);
        m_vertices[i].color = c;
    }
    
    target.draw(m_vertices);
}
