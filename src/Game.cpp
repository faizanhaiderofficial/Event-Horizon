#include "../include/Game.hpp"
#include <iostream>
#include <cmath>
#include <algorithm> // for clamp

Game::Game() 
    : m_player()
    , m_map()
{
    m_window.create(sf::VideoMode({RTW * SCALE, RTH * SCALE}), "Pokemon Clone (Refactored)");
    m_window.setFramerateLimit(144); // Reasonable limit

    if (!m_renderTexture.resize({Map::COLS * Map::TILE_SIZE, Map::ROWS * Map::TILE_SIZE})) {
        std::cerr << "Failed to create render texture!" << std::endl;
    }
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
    m_player.update(dt.asSeconds(), m_map);
}

void Game::render() {
    // 1. Clear off-screen buffer
    m_renderTexture.clear(sf::Color::Black);

    // 2. Draw world elements to off-screen buffer (Full map)
    m_map.draw(m_renderTexture);
    m_player.draw(m_renderTexture);

    m_renderTexture.display();

    // 3. Setup Camera View
    // The view should show a 240x160 area centered on the player
    sf::View view;
    view.setSize(sf::Vector2f((float)RTW, (float)RTH));
    
    // Locked camera (centered on map)
    sf::Vector2f camCenter = sf::Vector2f(320.f, 240.f); 
    // sf::Vector2f camCenter = m_player.getCenter();
    float halfW = RTW / 2.f;
    float halfH = RTH / 2.f;
    
    // Clamp to map bounds
    float mapW = (float)(Map::COLS * Map::TILE_SIZE);
    float mapH = (float)(Map::ROWS * Map::TILE_SIZE);
    
    float minX = halfW;
    float minY = halfH;
    float maxX = mapW - halfW;
    float maxY = mapH - halfH;

    camCenter.x = std::clamp(camCenter.x, minX, std::max(minX, maxX));
    camCenter.y = std::clamp(camCenter.y, minY, std::max(minY, maxY));
    view.setCenter(camCenter);

    // 4. Render the visible portion of the texture to the window
    // We interpret the 'view' as defining which part of the texture we want.
    // However, SFML views work on drawing.
    // To achieve the cropped effect + visual scaling:
    // We can draw the texture using a specific TextureRect corresponding to the camera.

    sf::Sprite renderSprite(m_renderTexture.getTexture());
    
    // Calculate top-left of the view in the texture
    int texLeft = (int)std::round(camCenter.x - halfW);
    int texTop  = (int)std::round(camCenter.y - halfH);
    
    // Clamp again (integer level)
    texLeft = std::clamp(texLeft, 0, (int)mapW - (int)RTW);
    texTop  = std::clamp(texTop,  0, (int)mapH - (int)RTH);

    renderSprite.setTextureRect(sf::IntRect(sf::Vector2i(texLeft, texTop), sf::Vector2i((int)RTW, (int)RTH)));
    renderSprite.setScale(sf::Vector2f((float)SCALE, (float)SCALE));
    
    m_window.clear(sf::Color::Black);
    m_window.draw(renderSprite);
    m_window.display();
}
