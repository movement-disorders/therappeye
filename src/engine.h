#ifndef ENGINE_H
#define ENGINE_H

#include <SFML/Graphics.hpp>

#include <cstddef>
#include <memory>
#include <random>
#include <string>
#include <vector>

#include "slide.h"

class Engine
{
private:
    //Variables
    sf::RenderWindow window;
    sf::Clock frameClock;
    std::mt19937 rng;
    sf::Font font;
    bool fontLoaded = false;

    std::vector<std::unique_ptr<Slide>> slides;
    std::size_t currentSlide = 0;

    //Initialization
    void initSlides();
    void initWindow();
    void initFont();

    void enterCurrentSlide();
    void fitToWindow();
    void renderText(const std::string& text, float x, float y);
    void renderHud();

public:
    //Constructors/Destructors
    Engine();

    //Accessors
    bool running() const;

    //Update
    void updateSFMLEvents();
    void update();

    void nextSlide();

    //Render
    void render();

};

#endif
