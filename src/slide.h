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
// Green tiles are to be picked, magenta ones are to be left alone. The pace follows the player:
// three picks in a row raise the level, a green tile reaching the bottom or a magenta pick lowers it.
class CountTilesAnimationSlide : public Slide {
public:
    struct Tile {
        sf::RectangleShape shape;
        bool target;
    };

    static constexpr int MIN_LEVEL = 1;
    static constexpr int MAX_LEVEL = 10;

    std::string title() const override { return "Tiles: pick the green tiles, leave the magenta ones"; }
    std::string controls() const override { return "H: pick by click / by hover"; }
    std::string status() const override;

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    const std::vector<Tile>& activeTiles() const { return this->tiles; }
    int hits() const { return this->hitCount; }
    int missed() const { return this->missedCount; }
    int wrong() const { return this->wrongCount; }
    int level() const { return this->speedLevel; }
    bool pickingByHover() const { return this->hover; }

protected:
    void onEnter() override;

private:
    std::vector<Tile> tiles;
    float sinceSpawn = 0.f;
    std::size_t maxTiles = 10;

    int hitCount = 0;
    int missedCount = 0;
    int wrongCount = 0;
    int streak = 0;
    int speedLevel = MIN_LEVEL;

    bool hover = false;
    bool pointerKnown = false;
    sf::Vector2f pointer;

    float spawnInterval() const;
    float fallSpeed() const;

    void spawnTile();
    void pickAt(sf::Vector2f point);
    void recordSuccess();
    void recordFailure();
};

// Smooth pursuit along paths other than a straight horizontal sweep.
// The motion is sinusoidal, so the dot slows down where it turns instead of bouncing.
class PursuitPathAnimationSlide : public Slide {
public:
    enum class Path { Vertical, Diagonal, Circle, FigureEight };

    std::string title() const override { return "Pursuit paths: follow the dot with your eyes"; }
    std::string controls() const override { return "Space: change path   Up/Down: faster/slower"; }
    std::string status() const override;

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    sf::FloatRect targetBounds() const { return this->circle.getGlobalBounds(); }
    Path path() const { return this->current; }
    float lapSeconds() const;

protected:
    void onEnter() override;

private:
    sf::CircleShape circle;
    Path current = Path::Vertical;
    std::size_t speedIndex = 0;
    float phase = 0.f;

    void placeTarget();
};

// Two fixed targets that take turns being lit. Both places are known, so with a steady tempo
// the next jump can be anticipated. By default the time between jumps varies around the tempo,
// and the steady tempo, like looking back and forth to a metronome, is kept as an option.
class PacedSaccadeAnimationSlide : public Slide {
public:
    static constexpr int MIN_TEMPO = 20;
    static constexpr int MAX_TEMPO = 120;

    // With random timing each gap is the tempo's gap times a factor drawn between these two.
    // They are centred on 1, so the tempo stays the average.
    static constexpr float SHORTEST_GAP_FACTOR = 0.5f;
    static constexpr float LONGEST_GAP_FACTOR = 1.5f;

    std::string title() const override { return "Paced jumps: look at the filled dot each time it switches"; }
    std::string controls() const override { return "Space: horizontal/vertical   R: random/steady timing   Up/Down: faster/slower"; }
    std::string status() const override;

    void handleEvent(const sf::Event& event) override;
    void update(float dt) override;
    void draw(sf::RenderTarget& target) const override;

    sf::FloatRect targetBounds(int index) const { return this->targets[index].getGlobalBounds(); }
    int activeTarget() const { return this->active; }
    int jumpsPerMinute() const { return this->tempo; }
    bool isVertical() const { return this->vertical; }
    bool hasRandomTiming() const { return this->randomTiming; }

protected:
    void onEnter() override;

private:
    sf::CircleShape targets[2];
    int active = 0;
    int tempo = 60;
    bool vertical = false;
    bool randomTiming = true;
    float gapFactor = 1.f;
    float sinceSwitch = 0.f;

    float gap() const { return 60.f / this->tempo * this->gapFactor; }
    void chooseGapFactor();
    void placeTargets();
};

#endif
