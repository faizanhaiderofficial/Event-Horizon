#include "../include/Game.hpp"
#include "../include/ResourceManager.hpp"
#include <iostream>
#include <cmath>
#include <algorithm> // for clamp

Game::Game() 
    : m_player()
    , m_map()
    , m_font(ResourceManager::get().getFont("assets/arial.ttf"))
    , m_uiText(*m_font)
    , m_splashText(*m_font)
{
    m_window.create(sf::VideoMode({RTW * SCALE, RTH * SCALE}), "The Last Sentinel: Seed of Tomorrow");
    m_window.setFramerateLimit(144); // Reasonable limit

    if (!m_renderTexture.resize({RTW, RTH})) {
        std::cerr << "Failed to create render texture!" << std::endl;
    }
    
    // Init State
    m_enemySpawnTimer = 0.f;
    // No state machine needed if always flying, but keeping explicit for clarity? 
    // Or just implicit. Let's keep it simple.
    
    // UI Init
    m_uiText.setCharacterSize(24);
    m_uiText.setFillColor(sf::Color::White);
    m_uiText.setOutlineColor(sf::Color::Black);
    m_uiText.setOutlineThickness(1.f);

    m_splashText.setCharacterSize(60);
    m_splashText.setFillColor(sf::Color::Yellow);
    m_splashText.setOutlineColor(sf::Color::Black);
    m_splashText.setOutlineThickness(2.f);
}

void Game::run() {
    while (m_window.isOpen()) {
        processEvents();
        sf::Time dt = m_clock.restart();
        update(dt);
        render();
    }
}

void Game::processEvents() {
    while (const std::optional event = m_window.pollEvent()) {
        if (event->is<sf::Event::Closed>()) {
            m_window.close();
        }
    }
}

void Game::update(sf::Time dt) {
    float delta = dt.asSeconds();
    
    // Update Particles
    auto gravitySources = m_map.getGravitySources();
    m_particles.update(delta, gravitySources);

    m_player.update(delta, m_map, m_particles);
    m_player.checkBulletCollisions(m_enemies, m_particles);
    
    // Progressive Difficulty & Enemy Spawning
    
    // 1. Calculate Progression (0.0 = Far, 1.0 = At Earth)
    sf::Vector2f targetPos = m_map.getEarthPosition();
    sf::Vector2f playerPos = m_player.getCenter();
    float distToObj = std::sqrt(std::pow(targetPos.x - playerPos.x, 2) + std::pow(targetPos.y - playerPos.y, 2));
    
    // Max distance approx 5000-8000 depending on spawn. Let's create a normalized factor.
    // If dist > 4000, difficulty is min. If dist < 500, difficulty is max.
    float diffFactor = 1.0f - ((distToObj - 500.f) / 3500.f); 
    if (diffFactor < 0.f) diffFactor = 0.f;
    if (diffFactor > 1.0f) diffFactor = 1.0f;
    
    // 2. Determine Max Enemies (2 -> 8)
    int maxEnemies = 2 + (int)(diffFactor * 6);
    
    // 3. Determine Spawn Rate (5.0s -> 1.5s)
    float spawnRate = 5.0f - (diffFactor * 3.5f);
    
    m_enemySpawnTimer += delta;
    if (m_enemySpawnTimer > spawnRate) { 
        m_enemySpawnTimer = 0.f;
        
        // Only spawn if below cap
        if (m_enemies.size() < maxEnemies) {
            // Random Edge Spawn (relative to player)
            sf::Vector2f pPos = m_player.getCenter();
            float angle = (float)(rand() % 360) * 3.14159f / 180.f;
            float dist = 600.f; // Safe distance
            sf::Vector2f spawnPos = pPos + sf::Vector2f(std::cos(angle) * dist, std::sin(angle) * dist);
            
            m_enemies.emplace_back(spawnPos, rand() % 4);
        }
    }
    
    // Update Enemies
    for (auto& enemy : m_enemies) {
        enemy.update(delta, m_player.getCenter());
        
        // Player vs Enemy Collision
        sf::FloatRect pBounds = m_player.getSprite().getGlobalBounds();
        sf::FloatRect eBounds = enemy.getBounds();
        
        if (eBounds.findIntersection(pBounds) && !m_player.isDead()) {
             // Damage Player (Instant kill for now?)
             // Let's just Push player and kill enemy? Or kill both?
             // Enemy behaves like a kamikaze
             m_particles.spawnExplosion(enemy.getPosition(), 20, sf::Color::Red);
             m_player.die(); 
             enemy.takeDamage(999); // Destroy enemy too
        }
    }
    
    // Clean up dead enemies
    m_enemies.erase(std::remove_if(m_enemies.begin(), m_enemies.end(), 
        [](const Enemy& e) { return e.isDead(); }), m_enemies.end());
}

void Game::render() {
    m_renderTexture.clear(sf::Color::Black);
    
    // Camera View Logic (World Space)
    sf::Vector2f camCenter = m_player.getCenter();
    
    // Clamp camera to map bounds
    // Keep internal view size (Zoom) independent of Window Resolution
    float viewW = VIEW_W; 
    float viewH = VIEW_H;
    float mapW = (float)(Map::COLS * Map::TILE_SIZE);
    float mapH = (float)(Map::ROWS * Map::TILE_SIZE);

    if (camCenter.x < viewW/2) camCenter.x = viewW/2;
    if (camCenter.x > mapW - viewW/2) camCenter.x = mapW - viewW/2;
    if (camCenter.y < viewH/2) camCenter.y = viewH/2;
    if (camCenter.y > mapH - viewH/2) camCenter.y = mapH - viewH/2;

    sf::View view(camCenter, sf::Vector2f(viewW, viewH));
    m_renderTexture.setView(view);
    
    // Draw World
    m_map.draw(m_renderTexture);
    
    m_particles.draw(m_renderTexture);
    
    for (auto& enemy : m_enemies) {
        enemy.draw(m_renderTexture);
    }
    
    m_player.draw(m_renderTexture);
    
    // UI Pass (Screen Space)
    m_renderTexture.setView(m_renderTexture.getDefaultView());
    
    // UI Update (Mission Search)
    if (m_player.hasWon()) {
        m_splashText.setString("SANCTUARY REACHED\n  HUMANITY SAVED");
        m_splashText.setCharacterSize(40);
        m_splashText.setFillColor(sf::Color::Green);
        
        // Center text roughly
        float txtW = m_splashText.getLocalBounds().size.x;
        m_splashText.setPosition(sf::Vector2f(RTW/2.f - txtW/2.f, RTH/2.f - 50.f));
        
        m_renderTexture.draw(m_splashText);
    } else {
        // Calculate Signal Strength
        // Earth is randomized now
        sf::Vector2f targetPos = m_map.getEarthPosition();
        sf::Vector2f playerPos = m_player.getCenter();
        float dist = std::sqrt(std::pow(targetPos.x - playerPos.x, 2) + std::pow(targetPos.y - playerPos.y, 2));
        
        // Max dist on 400x400 map is approx 7000-8000 depending on corner
        // Let's say max recognizable signal is at 4000 units.
        float maxSignalDist = 4000.f;
        float signalStrength = 1.0f - (dist / maxSignalDist);
        if (signalStrength < 0.f) signalStrength = 0.f;
        if (signalStrength > 1.f) signalStrength = 1.f;
        
        int sigPercent = (int)(signalStrength * 100.f);
        
        std::string uiStr = "Mission: Deliver Ark to Sanctuary\nStatus: HULL CRITICAL | Hope: ACTIVE\n";
        uiStr += "Ark Signal Beacon: " + std::to_string(sigPercent) + "% ";
        
        // Add visual bar
        int bars = sigPercent / 10;
        uiStr += "[";
        for(int i=0; i<10; ++i) uiStr += (i < bars ? "|" : " ");
        uiStr += "]";

        if (rand() % 100 < 5) uiStr += " [!]"; // Flicker effect
        m_uiText.setString(uiStr);
        m_uiText.setPosition(sf::Vector2f(10.f, 10.f));
        m_renderTexture.draw(m_uiText);
    }

    m_renderTexture.display();
    
    // Draw to Window (Scaled)
    sf::Sprite sprite(m_renderTexture.getTexture());
    sprite.setScale(sf::Vector2f((float)SCALE, (float)SCALE));
    
    m_window.clear();
    m_window.draw(sprite);
    m_window.display();
}
