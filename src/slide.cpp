#include "slide.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace {

const float TARGET_RADIUS = 25.f;

sf::CircleShape makeTarget(float radius)
{
    sf::CircleShape circle(radius);
    // NOTE: with the origin in the middle, the position of the circle is its centre.
    circle.setOrigin(radius, radius);
    circle.setFillColor(sf::Color::Green);
    return circle;
}

}

sf::Vector2f Slide::randomCentre(float radius)
{
    std::uniform_real_distribution<float> x(radius, this->screen.x - radius);
    std::uniform_real_distribution<float> y(radius, this->screen.y - radius);
    return sf::Vector2f(x(*this->rng), y(*this->rng));
}


void RandomSpotAnimationSlide::onEnter()
{
    this->circle = makeTarget(this->scaled(TARGET_RADIUS));
    this->circle.setPosition(this->screen / 2.f);
    this->sinceJump = 0.f;
}

void RandomSpotAnimationSlide::update(float dt)
{
    this->sinceJump += dt;
    if (this->sinceJump >= this->jumpInterval) {
        this->sinceJump = std::fmod(this->sinceJump, this->jumpInterval);
        this->circle.setPosition(this->randomCentre(this->circle.getRadius()));
    }
}

void RandomSpotAnimationSlide::draw(sf::RenderTarget& target) const
{
    target.draw(this->circle);
}


void SideToSideCircleAnimationSlide::onEnter()
{
    float radius = this->scaled(TARGET_RADIUS);

    this->circle = makeTarget(radius);
    this->circle.setPosition(radius, this->screen.y / 2.f);
    this->velocity = this->scaled(720.f);
}

void SideToSideCircleAnimationSlide::update(float dt)
{
    float radius = this->circle.getRadius();
    float x = this->circle.getPosition().x + this->velocity * dt;

    if (x > this->screen.x - radius) {
        x = this->screen.x - radius;
        this->velocity = -this->velocity;
    } else if (x < radius) {
        x = radius;
        this->velocity = -this->velocity;
    }

    this->circle.setPosition(x, this->circle.getPosition().y);
}

void SideToSideCircleAnimationSlide::draw(sf::RenderTarget& target) const
{
    target.draw(this->circle);
}


void RandomSpotWithLineAnimationSlide::onEnter()
{
    RandomSpotAnimationSlide::onEnter();

    float thickness = std::max(1.f, this->scaled(1.f));

    this->line = sf::RectangleShape(sf::Vector2f(thickness, this->screen.y));
    this->line.setFillColor(sf::Color::Red);
    this->line.setPosition(0.f, 0.f);
    this->lineVelocity = this->scaled(500.f);
}

void RandomSpotWithLineAnimationSlide::update(float dt)
{
    RandomSpotAnimationSlide::update(dt);

    float maxX = this->screen.x - this->line.getSize().x;
    float x = this->line.getPosition().x + this->lineVelocity * dt;

    if (x > maxX) {
        x = maxX;
        this->lineVelocity = -this->lineVelocity;
    } else if (x < 0.f) {
        x = 0.f;
        this->lineVelocity = -this->lineVelocity;
    }

    this->line.setPosition(x, 0.f);
}

void RandomSpotWithLineAnimationSlide::draw(sf::RenderTarget& target) const
{
    RandomSpotAnimationSlide::draw(target);
    target.draw(this->line);
}


void CountTilesAnimationSlide::onEnter()
{
    this->tiles.clear();
    this->hitCount = 0;
    this->missedCount = 0;
    this->wrongCount = 0;
    this->streak = 0;
    this->speedLevel = MIN_LEVEL;
    this->hover = false;
    this->pointerKnown = false;
    // NOTE: starting with the timer full spawns the first tile right away.
    this->sinceSpawn = this->spawnInterval();
}

std::string CountTilesAnimationSlide::status() const
{
    return "Hits " + std::to_string(this->hitCount)
         + "   Missed " + std::to_string(this->missedCount)
         + "   Wrong " + std::to_string(this->wrongCount)
         + "   Level " + std::to_string(this->speedLevel)
         + (this->hover ? "   Picking by hover" : "   Picking by click");
}

// NOTE: level 5 falls as fast as the game did before it had levels.
float CountTilesAnimationSlide::fallSpeed() const
{
    return this->scaled(100.f + 40.f * this->speedLevel);
}

float CountTilesAnimationSlide::spawnInterval() const
{
    return 1.2f - 0.1f * this->speedLevel;
}

void CountTilesAnimationSlide::spawnTile()
{
    Tile tile;
    tile.target = std::uniform_int_distribution<int>(0, 1)(*this->rng) == 0;

    float side = this->scaled(tile.target ? 50.f : 35.f);
    tile.shape.setSize(sf::Vector2f(side, side));
    tile.shape.setFillColor(tile.target ? sf::Color::Green : sf::Color::Magenta);

    std::uniform_real_distribution<float> x(0.f, this->screen.x - side);
    tile.shape.setPosition(x(*this->rng), 0.f);

    this->tiles.push_back(tile);
}

void CountTilesAnimationSlide::recordSuccess()
{
    this->streak++;
    if (this->streak == 3) {
        this->streak = 0;
        this->speedLevel = std::min(this->speedLevel + 1, MAX_LEVEL);
    }
}

void CountTilesAnimationSlide::recordFailure()
{
    this->streak = 0;
    this->speedLevel = std::max(this->speedLevel - 1, MIN_LEVEL);
}

void CountTilesAnimationSlide::pickAt(sf::Vector2f point)
{
    for (auto tile = this->tiles.begin(); tile != this->tiles.end(); ++tile) {
        if (!tile->shape.getGlobalBounds().contains(point))
            continue;

        if (tile->target) {
            this->hitCount++;
            this->recordSuccess();
        } else {
            this->wrongCount++;
            this->recordFailure();
        }
        this->tiles.erase(tile);
        return;
    }
}

void CountTilesAnimationSlide::handleEvent(const sf::Event& event)
{
    switch (event.type)
    {
    case sf::Event::MouseMoved:
        this->pointer = sf::Vector2f(static_cast<float>(event.mouseMove.x), static_cast<float>(event.mouseMove.y));
        this->pointerKnown = true;
        break;
    case sf::Event::MouseLeft:
        this->pointerKnown = false;
        break;
    case sf::Event::MouseButtonPressed:
        if (event.mouseButton.button == sf::Mouse::Left) {
            this->pointer = sf::Vector2f(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));
            this->pointerKnown = true;
            this->pickAt(this->pointer);
        }
        break;
    case sf::Event::KeyPressed:
        if (event.key.code == sf::Keyboard::H)
            this->hover = !this->hover;
        break;
    default:
        break;
    }
}

void CountTilesAnimationSlide::update(float dt)
{
    if (this->tiles.size() < this->maxTiles) {
        this->sinceSpawn += dt;
        if (this->sinceSpawn >= this->spawnInterval()) {
            this->spawnTile();
            this->sinceSpawn = 0.f;
        }
    }

    float fall = this->fallSpeed() * dt;
    for (auto& tile : this->tiles) {
        tile.shape.move(0.f, fall);
    }

    // NOTE: tiles move under a resting pointer too, so hovering is checked every frame
    //       rather than only when the mouse moves.
    if (this->hover && this->pointerKnown)
        this->pickAt(this->pointer);

    float bottom = this->screen.y;
    int missedTargets = 0;
    this->tiles.erase(
        std::remove_if(this->tiles.begin(), this->tiles.end(),
                       [bottom, &missedTargets](const Tile& tile) {
                           if (tile.shape.getPosition().y <= bottom)
                               return false;
                           if (tile.target)
                               missedTargets++;
                           return true;
                       }),
        this->tiles.end());

    for (int i = 0; i < missedTargets; i++) {
        this->missedCount++;
        this->recordFailure();
    }
}

void CountTilesAnimationSlide::draw(sf::RenderTarget& target) const
{
    for (const auto& tile : this->tiles) {
        target.draw(tile.shape);
    }
}


namespace {

const float TWO_PI = 6.28318530718f;

// Seconds for the dot to go once around its path, slowest first.
const float LAP_SECONDS[] = { 16.f, 12.f, 10.f, 8.f, 6.f, 5.f, 4.f };
const std::size_t LAP_COUNT = sizeof(LAP_SECONDS) / sizeof(LAP_SECONDS[0]);
const std::size_t DEFAULT_LAP = 3;

const char* pathName(PursuitPathAnimationSlide::Path path)
{
    switch (path)
    {
    case PursuitPathAnimationSlide::Path::Vertical:    return "up and down";
    case PursuitPathAnimationSlide::Path::Diagonal:    return "diagonal";
    case PursuitPathAnimationSlide::Path::Circle:      return "circle";
    case PursuitPathAnimationSlide::Path::FigureEight: return "figure of eight";
    }
    return "";
}

}

void PursuitPathAnimationSlide::onEnter()
{
    this->circle = makeTarget(this->scaled(TARGET_RADIUS));
    this->current = Path::Vertical;
    this->speedIndex = DEFAULT_LAP;
    this->phase = 0.f;
    this->placeTarget();
}

float PursuitPathAnimationSlide::lapSeconds() const
{
    return LAP_SECONDS[this->speedIndex];
}

std::string PursuitPathAnimationSlide::status() const
{
    return std::string("Path: ") + pathName(this->current)
         + "   One lap every " + std::to_string(static_cast<int>(this->lapSeconds())) + " s";
}

void PursuitPathAnimationSlide::placeTarget()
{
    // NOTE: the path stops a little short of the edges so the dot never touches them.
    float reachX = (this->screen.x / 2.f - this->circle.getRadius()) * 0.9f;
    float reachY = (this->screen.y / 2.f - this->circle.getRadius()) * 0.9f;

    sf::Vector2f offset;
    switch (this->current)
    {
    case Path::Vertical:
        offset = sf::Vector2f(0.f, reachY * std::sin(this->phase));
        break;
    case Path::Diagonal:
        offset = sf::Vector2f(reachX * std::sin(this->phase), reachY * std::sin(this->phase));
        break;
    case Path::Circle: {
        float radius = std::min(reachX, reachY);
        offset = sf::Vector2f(radius * std::sin(this->phase), -radius * std::cos(this->phase));
        break;
    }
    case Path::FigureEight:
        offset = sf::Vector2f(reachX * std::sin(this->phase), reachY * std::sin(2.f * this->phase));
        break;
    }

    this->circle.setPosition(this->screen / 2.f + offset);
}

void PursuitPathAnimationSlide::handleEvent(const sf::Event& event)
{
    if (event.type != sf::Event::KeyPressed)
        return;

    switch (event.key.code)
    {
    case sf::Keyboard::Space:
        this->current = static_cast<Path>((static_cast<int>(this->current) + 1) % 4);
        this->phase = 0.f;
        this->placeTarget();
        break;
    case sf::Keyboard::Up:
        if (this->speedIndex + 1 < LAP_COUNT)
            this->speedIndex++;
        break;
    case sf::Keyboard::Down:
        if (this->speedIndex > 0)
            this->speedIndex--;
        break;
    default:
        break;
    }
}

void PursuitPathAnimationSlide::update(float dt)
{
    // NOTE: the phase is accumulated, so changing the speed mid lap does not make the dot jump.
    this->phase = std::fmod(this->phase + TWO_PI * dt / this->lapSeconds(), TWO_PI);
    this->placeTarget();
}

void PursuitPathAnimationSlide::draw(sf::RenderTarget& target) const
{
    target.draw(this->circle);
}


void PacedSaccadeAnimationSlide::onEnter()
{
    float radius = this->scaled(TARGET_RADIUS);
    for (auto& target : this->targets) {
        target = makeTarget(radius);
        target.setOutlineColor(sf::Color(90, 90, 90));
        // NOTE: a negative thickness grows the outline inwards, keeping the size of the target.
        target.setOutlineThickness(-std::max(1.f, this->scaled(2.f)));
    }

    this->active = 0;
    this->tempo = 60;
    this->vertical = false;
    this->randomTiming = true;
    this->sinceSwitch = 0.f;
    this->chooseGapFactor();
    this->placeTargets();
}

std::string PacedSaccadeAnimationSlide::status() const
{
    return (this->randomTiming ? "About " : "") + std::to_string(this->tempo) + " jumps per minute   "
         + (this->randomTiming ? "random timing   " : "steady timing   ")
         + (this->vertical ? "vertical" : "horizontal");
}

void PacedSaccadeAnimationSlide::chooseGapFactor()
{
    this->gapFactor = this->randomTiming
        ? std::uniform_real_distribution<float>(SHORTEST_GAP_FACTOR, LONGEST_GAP_FACTOR)(*this->rng)
        : 1.f;
}

void PacedSaccadeAnimationSlide::placeTargets()
{
    sf::Vector2f centre = this->screen / 2.f;
    sf::Vector2f reach = this->vertical ? sf::Vector2f(0.f, this->screen.y * 0.35f)
                                        : sf::Vector2f(this->screen.x * 0.35f, 0.f);

    this->targets[0].setPosition(centre - reach);
    this->targets[1].setPosition(centre + reach);
}

void PacedSaccadeAnimationSlide::handleEvent(const sf::Event& event)
{
    if (event.type != sf::Event::KeyPressed)
        return;

    switch (event.key.code)
    {
    case sf::Keyboard::Space:
        this->vertical = !this->vertical;
        this->placeTargets();
        break;
    case sf::Keyboard::R:
        this->randomTiming = !this->randomTiming;
        // NOTE: the wait starts again, so time already spent on a longer gap does not cut the next ones short.
        this->sinceSwitch = 0.f;
        this->chooseGapFactor();
        break;
    case sf::Keyboard::Up:
        this->tempo = std::min(this->tempo + 10, MAX_TEMPO);
        break;
    case sf::Keyboard::Down:
        this->tempo = std::max(this->tempo - 10, MIN_TEMPO);
        break;
    default:
        break;
    }
}

void PacedSaccadeAnimationSlide::update(float dt)
{
    this->sinceSwitch += dt;
    while (this->sinceSwitch >= this->gap()) {
        this->sinceSwitch -= this->gap();
        this->active = 1 - this->active;
        this->chooseGapFactor();
    }
}

void PacedSaccadeAnimationSlide::draw(sf::RenderTarget& target) const
{
    for (int i = 0; i < 2; i++) {
        sf::CircleShape shape = this->targets[i];
        if (i != this->active)
            shape.setFillColor(sf::Color::Transparent);
        target.draw(shape);
    }
}
