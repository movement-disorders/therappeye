#ifndef SLIDE_H
#define SLIDE_H

#include <SFML/Graphics.hpp>

#include <random>
#include <string>
#include <vector>

class Slide {
public:
    virtual ~Slide() = default;

    // Called every time the slide becomes the active one.
    void enter(sf::Vector2f screenSize, std::mt19937& rng) {
        this->screen = screenSize;
        this->rng = &rng;
        this->onEnter();
    }

    // Text shown by the engine, so slides need neither a font nor a display.
    // Keep it ASCII: the name and what to do, the keys the slide reacts to, and live values such as a score.
    virtual std::string title() const = 0;
    virtual std::string controls() const { return ""; }
    virtual std::string status() const { return ""; }

    // Mouse coordinates in events are window pixels, which match what draw() uses.
    virtual void handleEvent(const sf::Event&) {}
    virtual void update(float dt) = 0;
    virtual void draw(sf::RenderTarget& target) const = 0;

protected:
    sf::Vector2f screen;
    std::mt19937* rng = nullptr;

    // Slides are re-entered when cycling, so this must reset every piece of state.
    virtual void onEnter() = 0;

    // Sizes and speeds are authored for a 1080px-high screen.
    float scaled(float value) const { return value * this->screen.y / 1080.f; }

    // A random centre that keeps a circle of the given radius fully on screen.
    sf::Vector2f randomCentre(float radius);
};

/**
 * Slide definitions
 */

class RandomSpotAnimationSlide : public Slide {
public:
    std::string title() const override { return "Random spot: look at the dot each time it jumps"; }
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    sf::FloatRect targetBounds() const { return this->circle.getGlobalBounds(); }

protected:
    void onEnter() override;

private:
    sf::CircleShape circle;
    float jumpInterval = 1.f;
    float sinceJump = 0.f;
};

class SideToSideCircleAnimationSlide : public Slide {
public:
    std::string title() const override { return "Side to side: follow the dot with your eyes"; }
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    sf::FloatRect targetBounds() const { return this->circle.getGlobalBounds(); }

protected:
    void onEnter() override;

private:
    sf::CircleShape circle;
    float velocity = 0.f;
};

class RandomSpotWithLineAnimationSlide : public RandomSpotAnimationSlide {
public:
    std::string title() const override { return "Random spot with line: look at the dot each time it jumps while the line sweeps"; }
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    sf::FloatRect lineBounds() const { return this->line.getGlobalBounds(); }

protected:
    void onEnter() override;

private:
    sf::RectangleShape line;
    float lineVelocity = 0.f;
};

//
// The idea for this Animation comes from Suraj Sharma playlist on SFML (the library we're using).
// Please check it out at https://www.youtube.com/playlist?list=PL6xSOsbVA1eb_QqMTTcql_3PdOiE928up
//
class CountTilesAnimationSlide : public Slide {
public:
    std::string title() const override { return "Tiles: click the falling tiles"; }
    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    const std::vector<sf::RectangleShape>& activeTiles() const { return this->tiles; }

protected:
    void onEnter() override;

private:
    std::vector<sf::RectangleShape> tiles;
    float spawnInterval = 10.f / 60.f;
    float sinceSpawn = 0.f;
    std::size_t maxTiles = 10;

    void spawnTile();
};

#endif
