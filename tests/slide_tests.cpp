#include "slide.h"

#include <algorithm>
#include <cstdio>
#include <random>

namespace {

int failures = 0;

#define CHECK(condition) \
    do { \
        if (!(condition)) { \
            ++failures; \
            std::printf("FAILED %s:%d: %s\n", __FILE__, __LINE__, #condition); \
        } \
    } while (false)

const sf::Vector2f SCREEN(1920.f, 1080.f);
const float FRAME = 1.f / 60.f;
const float TOLERANCE = 0.01f;

bool onScreen(const sf::FloatRect& bounds)
{
    return bounds.left >= -TOLERANCE && bounds.top >= -TOLERANCE
        && bounds.left + bounds.width <= SCREEN.x + TOLERANCE
        && bounds.top + bounds.height <= SCREEN.y + TOLERANCE;
}

sf::Event clickAt(sf::Vector2f point)
{
    sf::Event event;
    event.type = sf::Event::MouseButtonPressed;
    event.mouseButton.button = sf::Mouse::Left;
    event.mouseButton.x = static_cast<int>(point.x);
    event.mouseButton.y = static_cast<int>(point.y);
    return event;
}

sf::Vector2f centreOf(const sf::FloatRect& bounds)
{
    return sf::Vector2f(bounds.left + bounds.width / 2.f, bounds.top + bounds.height / 2.f);
}

void randomSpotStaysFullyOnScreen()
{
    std::mt19937 rng(1);
    RandomSpotAnimationSlide slide;
    slide.enter(SCREEN, rng);

    float minLeft = SCREEN.x, maxRight = 0.f;
    for (int jump = 0; jump < 5000; ++jump) {
        slide.update(1.f);
        sf::FloatRect bounds = slide.targetBounds();
        CHECK(onScreen(bounds));
        minLeft = std::min(minLeft, bounds.left);
        maxRight = std::max(maxRight, bounds.left + bounds.width);
    }

    // The whole width is in use, including the margin next to each edge.
    CHECK(minLeft < 5.f);
    CHECK(maxRight > SCREEN.x - 5.f);
}

void randomSpotTimerRestartsWhenEntered()
{
    std::mt19937 rng(2);
    RandomSpotAnimationSlide slide;
    slide.enter(SCREEN, rng);
    slide.update(0.9f);

    slide.enter(SCREEN, rng);
    sf::FloatRect start = slide.targetBounds();
    CHECK(centreOf(start) == SCREEN / 2.f);

    slide.update(0.5f);
    CHECK(slide.targetBounds() == start);

    slide.update(0.6f);
    CHECK(slide.targetBounds() != start);
}

void checkSideToSideSweep(SideToSideCircleAnimationSlide& slide)
{
    CHECK(slide.targetBounds().left < 1.f);

    float minLeft = SCREEN.x, maxRight = 0.f;
    for (int frame = 0; frame < 60 * 120; ++frame) {
        slide.update(FRAME);
        sf::FloatRect bounds = slide.targetBounds();
        CHECK(onScreen(bounds));
        minLeft = std::min(minLeft, bounds.left);
        maxRight = std::max(maxRight, bounds.left + bounds.width);
    }

    CHECK(minLeft < 1.f);
    CHECK(maxRight > SCREEN.x - 1.f);
}

void sideToSideStaysOnScreenAfterReentry()
{
    std::mt19937 rng(3);
    SideToSideCircleAnimationSlide slide;
    slide.enter(SCREEN, rng);
    checkSideToSideSweep(slide);

    // Leave the slide while the circle is heading left, somewhere mid screen.
    for (int frame = 0; frame < 200; ++frame) {
        slide.update(FRAME);
    }
    slide.enter(SCREEN, rng);
    checkSideToSideSweep(slide);
}

void lineSweepsTheWholeWidth()
{
    std::mt19937 rng(4);
    RandomSpotWithLineAnimationSlide slide;
    slide.enter(SCREEN, rng);

    float minLeft = SCREEN.x, maxRight = 0.f;
    for (int frame = 0; frame < 60 * 30; ++frame) {
        slide.update(FRAME);
        sf::FloatRect line = slide.lineBounds();
        CHECK(onScreen(line));
        CHECK(onScreen(slide.targetBounds()));
        minLeft = std::min(minLeft, line.left);
        maxRight = std::max(maxRight, line.left + line.width);
    }

    CHECK(minLeft < 1.f);
    CHECK(maxRight > SCREEN.x - 1.f);
}

void clickingATileRemovesOnlyThatTile()
{
    std::mt19937 rng(5);
    CountTilesAnimationSlide slide;
    slide.enter(SCREEN, rng);

    for (int frame = 0; frame < 60; ++frame) {
        slide.update(FRAME);
    }
    std::size_t before = slide.activeTiles().size();
    CHECK(before >= 3);
    for (const auto& tile : slide.activeTiles()) {
        CHECK(onScreen(tile.getGlobalBounds()));
    }

    sf::FloatRect clicked = slide.activeTiles()[1].getGlobalBounds();
    slide.handleEvent(clickAt(centreOf(clicked)));

    CHECK(slide.activeTiles().size() == before - 1);
    for (const auto& tile : slide.activeTiles()) {
        CHECK(tile.getGlobalBounds() != clicked);
    }

    slide.enter(SCREEN, rng);
    CHECK(slide.activeTiles().empty());
}

}

int main()
{
    randomSpotStaysFullyOnScreen();
    randomSpotTimerRestartsWhenEntered();
    sideToSideStaysOnScreenAfterReentry();
    lineSweepsTheWholeWidth();
    clickingATileRemovesOnlyThatTile();

    if (failures > 0) {
        std::printf("%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
