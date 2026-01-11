#include "../include/Game.hpp"
#include "../include/ResourceManager.hpp"
#include <iostream>
#include <cmath>
#include <algorithm> // for clamp

Game::Game() 
    : m_player()
    , m_map()
    , m_stationSprite(m_stationTx)

    , m_font(ResourceManager::get().getFont("assets/arial.ttf"))
    , m_uiText(*m_font)
    , m_splashText(*m_font)
{
    m_window.create(sf::VideoMode({RTW * SCALE, RTH * SCALE}), "OOP Project");
    m_window.setFramerateLimit(144); // Reasonable limit

    if (!m_renderTexture.resize({RTW, RTH})) {
        std::cerr << "Failed to create render texture!" << std::endl;
    }
    
    // Init State
    m_state = State::Flying;
    
    // Load Station & Interior Assets
    if (!m_stationTx.loadFromFile("assets/station.png")) std::cerr << "Failed to load station!" << std::endl;
    // Sprites already set to textures in initializer list, but textures were empty then.
    // Calling setTexture again might be needed if loadFromFile changes internal handle? 
    // Usually SFML sprites hold pointer to texture. 
    // loadFromFile modifies content. Pointer stays same? Yes.
    // BUT SFML 3 Sprite(Texture&) logic might need refresh? 
    // Safe to call setTexture again or just rely on ref. 
    // Let's call setTexture just in case.
    m_stationSprite.setTexture(m_stationTx);
    
    m_stationSprite.setOrigin(sf::Vector2f(m_stationTx.getSize().x/2.f, m_stationTx.getSize().y/2.f));
    
    // Scale Station to be reasonable (e.g. 150px wide)
    if (m_stationTx.getSize().x > 0) {
        float stationTargetSize = 150.f;
        float sScale = stationTargetSize / (float)m_stationTx.getSize().x;
        m_stationSprite.setScale(sf::Vector2f(sScale, sScale));
    }
    
    m_stationSprite.setPosition(sf::Vector2f(320.f, 320.f)); 
    
    m_stationSprite.setPosition(sf::Vector2f(320.f, 320.f)); 

    
    // UI Init
    // Font loaded in initializer list
    
    m_uiText.setCharacterSize(24);
    m_uiText.setFillColor(sf::Color::White);
    m_uiText.setOutlineColor(sf::Color::Black);
    m_uiText.setOutlineThickness(1.f);
    
    m_splashText.setCharacterSize(60);
    m_splashText.setFillColor(sf::Color::Yellow);
    m_splashText.setOutlineColor(sf::Color::Black);
    m_splashText.setOutlineThickness(2.f);
    m_splashText.setString("THE SPACE STATION");
    // Center logic needs to be dynamic or roughly centered
    // Bounds check later
    
    m_splashTimer = 0.f;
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
    
    // State Machine Update
    if (m_state == State::Flying) {
        // Update Particles
        auto blackholes = m_map.getBlackholeLocations();
        m_particles.update(delta, blackholes);

        m_player.update(delta, m_map, m_particles);
        
        // Check Docking
        sf::Vector2f stationPos = m_stationSprite.getPosition();
        sf::Vector2f playerPos = m_player.getCenter();
        float dist = std::sqrt(std::pow(stationPos.x - playerPos.x, 2) + std::pow(stationPos.y - playerPos.y, 2));
        
        // Docking Zone Logic
        if (dist < 100.f) {
             // Show Prompt is handled in render
             if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::E)) {
                 std::cout << "Docking Sequence Init..." << std::endl;
                 m_state = State::TransitionToStation;
                 m_splashTimer = 3.0f; // 3 Seconds Splash
             }
        }

    } else if (m_state == State::TransitionToStation) {
        m_splashTimer -= delta;
        if (m_splashTimer <= 0.f) {
             m_state = State::Station;
             m_map.setMode(Map::Mode::Station);
             m_player.setAstronautMode(true);
             m_player.setPosition(sf::Vector2f(320.f, 224.f)); // Center of Hub
        }
        
    } else if (m_state == State::Station) {
        // Update Astronaut
        m_player.update(delta, m_map, m_particles); 
        
        // Undock
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Key::Q)) { 
             std::cout << "Undocking..." << std::endl;
             std::cout << "Undocking..." << std::endl;
             m_state = State::Flying;
             m_map.setMode(Map::Mode::Space);
             m_player.setAstronautMode(false);
             m_player.setPosition(m_stationSprite.getPosition() + sf::Vector2f(0.f, 80.f)); 
        }
    }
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
    if (m_state == State::Flying || m_state == State::TransitionToStation) {
        m_map.draw(m_renderTexture);
        
        // Draw Docking Zone
        sf::Vector2f sPos = m_stationSprite.getPosition();
        sf::CircleShape zone(100.f);
        zone.setOrigin(sf::Vector2f(100.f, 100.f));
        zone.setPosition(sPos);
        zone.setFillColor(sf::Color(0, 255, 0, 50)); // Transparent Green
        zone.setOutlineColor(sf::Color(0, 255, 0, 150));
        zone.setOutlineThickness(2.f);
        m_renderTexture.draw(zone);
        
        m_renderTexture.draw(m_stationSprite); 
        m_particles.draw(m_renderTexture);
        m_player.draw(m_renderTexture);
        
    } else { // Station Mode
        m_renderTexture.clear(sf::Color(20, 20, 30)); 

        m_map.draw(m_renderTexture); 
        m_player.draw(m_renderTexture); 
    }
    
    // UI Pass (Screen Space)
    m_renderTexture.setView(m_renderTexture.getDefaultView());
    sf::Vector2f screenCenter(RTW / 2.f, RTH / 2.f);

    // 1. Splash Screen
    if (m_state == State::TransitionToStation) {
        // Dim Background (FS Quad)
        sf::RectangleShape dimmer(sf::Vector2f((float)RTW, (float)RTH));
        dimmer.setFillColor(sf::Color(0, 0, 0, 150));
        m_renderTexture.draw(dimmer);
        
        // Text
        sf::FloatRect bounds = m_splashText.getLocalBounds();
        m_splashText.setOrigin(sf::Vector2f(bounds.position.x + bounds.size.x/2.f, bounds.position.y + bounds.size.y/2.f));
        m_splashText.setPosition(screenCenter);
        
        // Pulse effect
        float scale = 1.f + std::sin(m_splashTimer * 5.f) * 0.1f;
        m_splashText.setScale(sf::Vector2f(scale, scale));
        
        m_renderTexture.draw(m_splashText);
    }
    
    // 2. Gameplay Prompts (Screen Space for readability)
    if (m_state == State::Flying) {
         sf::Vector2f sPos = m_stationSprite.getPosition();
         sf::Vector2f pPos = m_player.getCenter();
         float dist = std::sqrt(std::pow(sPos.x - pPos.x, 2) + std::pow(sPos.y - pPos.y, 2));
         if (dist < 100.f) {
             m_uiText.setString("Press E to Dock");
             sf::FloatRect bounds = m_uiText.getLocalBounds();
             m_uiText.setOrigin(sf::Vector2f(bounds.position.x + bounds.size.x/2.f, bounds.position.y + bounds.size.y/2.f));
             m_uiText.setPosition(sf::Vector2f(RTW / 2.f, RTH - 100.f)); // Bottom center
             m_renderTexture.draw(m_uiText);
         }
    } else if (m_state == State::Station) {
             m_uiText.setString("Press Q to Undock");
             sf::FloatRect bounds = m_uiText.getLocalBounds();
             m_uiText.setOrigin(sf::Vector2f(bounds.position.x + bounds.size.x/2.f, bounds.position.y + bounds.size.y/2.f));
             // Top center
             m_uiText.setPosition(sf::Vector2f(RTW / 2.f, 50.f)); 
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
