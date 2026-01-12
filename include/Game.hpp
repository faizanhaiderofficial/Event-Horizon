#pragma once
#include <SFML/Graphics.hpp>
#include "Map.hpp"
#include "Player.hpp"
#include "Player.hpp"
#include "ParticleSystem.hpp"
#include "Enemy.hpp"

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
    ParticleSystem m_particles;
    std::vector<Enemy> m_enemies;
    float m_enemySpawnTimer;
    
    sf::Clock m_clock;
    
    // UI
    std::shared_ptr<sf::Font> m_font;
    sf::Text m_uiText;
    sf::Text m_splashText;
    
    // Consts (HD Resolution)
    static const unsigned int RTW = 1280;
    static const unsigned int RTH = 720;
    static const unsigned int SCALE = 1;
    
    // Zoomed View dimensions (Gameplay Camera)
    static constexpr float VIEW_W = 426.f; // 1280 / 3
    static constexpr float VIEW_H = 240.f; // 720 / 3
};
