#pragma once
#include <SFML/Graphics.hpp>

struct Projectile {
    sf::Vector2f position;
    sf::Vector2f velocity;
    float lifetime;
    bool active;
};
