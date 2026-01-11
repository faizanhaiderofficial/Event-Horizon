#pragma once
#include <SFML/Graphics.hpp>
#include "Map.hpp"
#include "Player.hpp"
#include "ParticleSystem.hpp"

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
    sf::Clock m_clock;
    
    // Game State
    enum class State {
        Flying,
        TransitionToStation,
        Station
    };
    State m_state;
    
    sf::Texture m_stationTx;
    sf::Sprite m_stationSprite;


    // UI
    std::shared_ptr<sf::Font> m_font;
    sf::Text m_uiText;
    sf::Text m_splashText;
    float m_splashTimer;
    
    // Consts (HD Resolution)
    static const unsigned int RTW = 1280;
    static const unsigned int RTH = 720;
    static const unsigned int SCALE = 1;
    
    // Zoomed View dimensions (Gameplay Camera)
    static constexpr float VIEW_W = 426.f; // 1280 / 3
    static constexpr float VIEW_H = 240.f; // 720 / 3
};
