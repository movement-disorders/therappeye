#include "slide.h"

#include <algorithm>
#include <cmath>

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
    // NOTE: starting with the timer full spawns the first tile right away.
    this->sinceSpawn = this->spawnInterval;
}

void CountTilesAnimationSlide::spawnTile()
{
    bool large = std::uniform_int_distribution<int>(0, 1)(*this->rng) == 0;
    float side = this->scaled(large ? 50.f : 35.f);

    sf::RectangleShape tile(sf::Vector2f(side, side));
    tile.setFillColor(large ? sf::Color::Green : sf::Color::Magenta);

    std::uniform_real_distribution<float> x(0.f, this->screen.x - side);
    tile.setPosition(x(*this->rng), 0.f);

    this->tiles.push_back(tile);
}

void CountTilesAnimationSlide::handleEvent(const sf::Event& event)
{
    if (event.type != sf::Event::MouseButtonPressed || event.mouseButton.button != sf::Mouse::Left)
        return;

    sf::Vector2f click(static_cast<float>(event.mouseButton.x), static_cast<float>(event.mouseButton.y));

    for (auto tile = this->tiles.begin(); tile != this->tiles.end(); ++tile) {
        if (tile->getGlobalBounds().contains(click)) {
            this->tiles.erase(tile);
            break;
        }
    }
}

void CountTilesAnimationSlide::update(float dt)
{
    if (this->tiles.size() < this->maxTiles) {
        this->sinceSpawn += dt;
        if (this->sinceSpawn >= this->spawnInterval) {
            this->spawnTile();
            this->sinceSpawn = 0.f;
        }
    }

    float fall = this->scaled(300.f) * dt;
    for (auto& tile : this->tiles) {
        tile.move(0.f, fall);
    }

    float bottom = this->screen.y;
    this->tiles.erase(
        std::remove_if(this->tiles.begin(), this->tiles.end(),
                       [bottom](const sf::RectangleShape& tile) { return tile.getPosition().y > bottom; }),
        this->tiles.end());
}

void CountTilesAnimationSlide::draw(sf::RenderTarget& target) const
{
    for (const auto& tile : this->tiles) {
        target.draw(tile);
    }
}
