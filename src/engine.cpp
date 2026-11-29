#include "engine.h"

#include <algorithm>

void Engine::initSlides()
{
    this->slides.push_back(std::make_unique<RandomSpotAnimationSlide>());
    this->slides.push_back(std::make_unique<SideToSideCircleAnimationSlide>());
    this->slides.push_back(std::make_unique<RandomSpotWithLineAnimationSlide>());
    this->slides.push_back(std::make_unique<CountTilesAnimationSlide>());
}

void Engine::initWindow()
{
    this->window.create(sf::VideoMode::getDesktopMode(), "Eye Therapy", sf::Style::Fullscreen);
    this->window.setFramerateLimit(60);
}

Engine::Engine() : rng(std::random_device{}())
{
    this->initSlides();
    this->initWindow();
    this->enterCurrentSlide();
}

bool Engine::running() const
{
    return this->window.isOpen();
}

void Engine::enterCurrentSlide()
{
    this->slides[this->currentSlide]->enter(sf::Vector2f(this->window.getSize()), this->rng);
}

void Engine::updateSFMLEvents()
{
    sf::Event event;
    while (this->window.pollEvent(event)) {
        switch (event.type)
        {
        case sf::Event::KeyPressed:
            if (event.key.code == sf::Keyboard::Q) {
                this->window.close();
                continue;
            }
            if (event.key.code == sf::Keyboard::N) {
                this->nextSlide();
                continue;
            }
            break;
        case sf::Event::Closed:
            this->window.close();
            continue;
        default:
            break;
        }

        this->slides[this->currentSlide]->handleEvent(event);
    }
}

void Engine::update()
{
    this->updateSFMLEvents();

    // NOTE: a stalled frame (window dragged, machine suspended) must not turn into one huge step.
    float dt = std::min(this->frameClock.restart().asSeconds(), 0.1f);
    this->slides[this->currentSlide]->update(dt);
}

void Engine::nextSlide()
{
    this->currentSlide = (this->currentSlide + 1) % this->slides.size();
    this->enterCurrentSlide();
}

void Engine::render()
{
    this->window.clear();
    this->slides[this->currentSlide]->draw(this->window);
    this->window.display();
}
