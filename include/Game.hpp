#pragma once
#include <SFML/Graphics.hpp>
#include "Map.hpp"
#include "Player.hpp"

class Game {
public:
    Game();
    void run();

private:
    void processEvents();
    void update(sf::Time dt);
    void render();

    sf::RenderWindow m_window;
    sf::RenderTexture m_renderTexture;
    
    Map m_map;
    Player m_player;
    sf::Clock m_clock;

    // Consts
    static const unsigned int RTW = 240;
    static const unsigned int RTH = 160;
    static const unsigned int SCALE = 3;
};
