#include "engine.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <iostream>

namespace {

// No font is bundled, so one that ships with the operating system is used.
const char* const FONT_CANDIDATES[] = {
    "/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/dejavu/DejaVuSans.ttf",
    "/usr/share/fonts/dejavu-sans-fonts/DejaVuSans.ttf",
    "/usr/share/fonts/TTF/DejaVuSans.ttf",
    "/usr/share/fonts/truetype/liberation/LiberationSans-Regular.ttf",
    "/usr/share/fonts/liberation-sans/LiberationSans-Regular.ttf",
    "/System/Library/Fonts/Supplemental/Arial.ttf",
    "/System/Library/Fonts/Helvetica.ttc",
    "/Library/Fonts/Arial.ttf",
    "C:/Windows/Fonts/arial.ttf",
};

}

void Engine::initSlides()
{
    this->slides.push_back(std::make_unique<RandomSpotAnimationSlide>());
    this->slides.push_back(std::make_unique<SideToSideCircleAnimationSlide>());
    this->slides.push_back(std::make_unique<RandomSpotWithLineAnimationSlide>());
    this->slides.push_back(std::make_unique<CountTilesAnimationSlide>());
    this->slides.push_back(std::make_unique<PursuitPathAnimationSlide>());
    this->slides.push_back(std::make_unique<PacedSaccadeAnimationSlide>());
}

void Engine::initWindow()
{
    this->window.create(sf::VideoMode::getDesktopMode(), "Eye Therapy", sf::Style::Fullscreen);
    this->window.setFramerateLimit(60);
    // NOTE: a held key must not cycle slides or flip a slide option on every repeat.
    this->window.setKeyRepeatEnabled(false);
}

void Engine::initFont()
{
    std::vector<std::string> candidates;
    if (const char* chosen = std::getenv("THERAPPEYE_FONT"))
        candidates.push_back(chosen);
    candidates.insert(candidates.end(), std::begin(FONT_CANDIDATES), std::end(FONT_CANDIDATES));

    for (const auto& path : candidates) {
        std::error_code ignored;
        if (std::filesystem::is_regular_file(path, ignored) && this->font.loadFromFile(path)) {
            this->fontLoaded = true;
            return;
        }
    }

    std::cerr << "No usable font found, so on-screen text is disabled. "
                 "Set THERAPPEYE_FONT to the path of a .ttf file to enable it." << std::endl;
}

Engine::Engine() : rng(std::random_device{}())
{
    this->initSlides();
    this->initWindow();
    this->initFont();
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

// The window can change size while running, even in full screen: GNOME with fractional scaling
// switches the screen to the panel's own resolution a few seconds after a full screen window appears.
void Engine::fitToWindow()
{
    sf::Vector2f size(this->window.getSize());
    if (size == this->window.getView().getSize())
        return;

    // NOTE: SFML keeps the old view and stretches it over the new size. Slides and text are laid out
    //       in window pixels, so the view has to follow the window and the slide is laid out again.
    this->window.setView(sf::View(sf::FloatRect(0.f, 0.f, size.x, size.y)));
    this->enterCurrentSlide();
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
        case sf::Event::Resized:
            this->fitToWindow();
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

void Engine::renderText(const std::string& text, float x, float y)
{
    float unit = this->window.getSize().y / 1080.f;
    unsigned int size = static_cast<unsigned int>(std::max(12.f, std::round(22.f * unit)));

    sf::Text line(text, this->font, size);
    line.setFillColor(sf::Color(150, 150, 150));
    line.setPosition(std::round(x), std::round(y));
    this->window.draw(line);
}

void Engine::renderHud()
{
    if (!this->fontLoaded)
        return;

    const Slide& slide = *this->slides[this->currentSlide];
    float unit = this->window.getSize().y / 1080.f;
    float margin = 16.f * unit;
    float lineHeight = 32.f * unit;

    std::string heading = std::to_string(this->currentSlide + 1) + "/" + std::to_string(this->slides.size())
                        + "  " + slide.title();
    this->renderText(heading, margin, margin);

    std::string status = slide.status();
    if (!status.empty())
        this->renderText(status, margin, margin + lineHeight);

    std::string keys = slide.controls();
    if (!keys.empty())
        keys += "   ";
    keys += "N: next   Q: quit";
    this->renderText(keys, margin, this->window.getSize().y - margin - lineHeight);
}

void Engine::render()
{
    this->window.clear();
    // NOTE: text goes first so that the exercise is always drawn on top of it.
    this->renderHud();
    this->slides[this->currentSlide]->draw(this->window);
    this->window.display();
}
