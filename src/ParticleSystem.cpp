#include "../include/ParticleSystem.hpp"
#include <algorithm>
#include <cstdint>
#include "../include/ResourceManager.hpp"

ParticleSystem::ParticleSystem() 
    : m_vertices(sf::PrimitiveType::Points)
    , m_explosionTexture(ResourceManager::get().getTextureWithMask("assets/explosion.png", sf::Color::Black))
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
    spawnEnhancedExplosion(pos, color);
}

void ParticleSystem::spawnEnhancedExplosion(sf::Vector2f pos, sf::Color color) {
    // 0. The BIG Animation
    AnimatedParticle anim;
    anim.position = pos;
    anim.timer = 0.f;
    anim.maxTime = 1.0f; // 1 second for 16 frames? 16 FPS. 
    anim.currentFrame = 0;
    anim.totalFrames = 16;
    anim.rotation = (float)(rand() % 360);
    anim.scale = 1.0f; // Standard size
    m_explosions.push_back(anim);

    // 1. Core Flash (Bright, short lived)
    for (int i = 0; i < 100; ++i) {
        float angle = (float)(rand() % 360) * 3.14159f / 180.f;
        float speed = (float)(rand() % 80 + 40); // slightly reduced
        sf::Vector2f vel(std::cos(angle) * speed * 2.f, std::sin(angle) * speed * 2.f);
        addParticle(pos, vel, sf::Color::White, 0.4f);
    }

    // 2. High Speed Debris (Massive spread)
    for (int i = 0; i < 200; ++i) {
        float angle = (float)(rand() % 360) * 3.14159f / 180.f;
        float speed = (float)(rand() % 300 + 100); // reduced from 400+200
        sf::Vector2f vel(std::cos(angle) * speed, std::sin(angle) * speed);
        float life = 1.0f + (float)(rand() % 15) / 10.f;
        addParticle(pos, vel, color, life);
    }
    
    // 3. Slow Dust/Smoke (Lingering cloud)
    for (int i = 0; i < 150; ++i) {
        float angle = (float)(rand() % 360) * 3.14159f / 180.f;
        float speed = (float)(rand() % 80 + 20);
        sf::Vector2f vel(std::cos(angle) * speed, std::sin(angle) * speed);
        float life = 2.0f + (float)(rand() % 20) / 10.f;
        addParticle(pos, vel, sf::Color(100, 100, 100, 150), life);
    }
    
    // 4. Fire/Orange secondary (to make it look fiery)
    for (int i = 0; i < 100; ++i) {
        float angle = (float)(rand() % 360) * 3.14159f / 180.f;
        float speed = (float)(rand() % 200 + 50);
        sf::Vector2f vel(std::cos(angle) * speed, std::sin(angle) * speed);
        float life = 0.8f + (float)(rand() % 10) / 10.f;
        addParticle(pos, vel, sf::Color(255, 100, 0, 200), life);
    }
}

void ParticleSystem::update(float dt, const std::vector<Map::GravitySource>& gravitySources) {
    for (auto& p : m_particles) {
        p.lifetime -= dt;

        // Gravity from Sources
        for (const auto& grav : gravitySources) {
            sf::Vector2f toSource = grav.position - p.position;
            float distSq = toSource.x * toSource.x + toSource.y * toSource.y;
            float dist = std::sqrt(distSq);

            // Gravity Radius
            if (dist < 300.f && dist > 5.f) {
                float force = grav.strength / distSq;
                
                // Spiral tangent (only for blackholes? or all?)
                // Let's make all rotate a bit, looks cool.
                sf::Vector2f tangent(-toSource.y, toSource.x);
                p.velocity += (toSource / dist) * force * dt * 2.f; // Pull in
                p.velocity += (tangent / dist) * force * dt * 0.5f; // Spin
            }
        }

        p.position += p.velocity * dt;
    }

    // Remove dead particles
    m_particles.erase(std::remove_if(m_particles.begin(), m_particles.end(), 
        [](const Particle& p) { return p.lifetime <= 0.f; }), m_particles.end());
        
    // Update Explosions
    for (auto& ax : m_explosions) {
        ax.timer += dt;
        // 16 frames total. 
        float frameDuration = ax.maxTime / (float)ax.totalFrames;
        ax.currentFrame = (int)(ax.timer / frameDuration);
    }
    
    m_explosions.erase(std::remove_if(m_explosions.begin(), m_explosions.end(),
        [](const AnimatedParticle& a) { return a.currentFrame >= a.totalFrames; }), m_explosions.end());
}

void ParticleSystem::draw(sf::RenderTarget& target) {
    // Draw Debris (Points)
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
    
    // Draw Explosions (Sprites)
    if (m_explosionTexture) {
         sf::Sprite sprite(*m_explosionTexture);
         int cols = 4;
         int rows = 4;
         sf::Vector2u sz = m_explosionTexture->getSize();
         int w = sz.x / cols;
         int h = sz.y / rows;
         
         for (const auto& ax : m_explosions) {
             if (ax.currentFrame >= ax.totalFrames) continue;
             
             int c = ax.currentFrame % cols;
             int r = ax.currentFrame / cols;
             
             sprite.setTextureRect(sf::IntRect(sf::Vector2i(c * w, r * h), sf::Vector2i(w, h)));
             sprite.setOrigin(sf::Vector2f(w/2.f, h/2.f));
             sprite.setPosition(ax.position);
             sprite.setRotation(sf::degrees(ax.rotation));
             sprite.setScale(sf::Vector2f(ax.scale, ax.scale));
             
             target.draw(sprite);
         }
    }
}
