#include "slide.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <random>
#include <vector>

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

sf::Event moveTo(sf::Vector2f point)
{
    sf::Event event;
    event.type = sf::Event::MouseMoved;
    event.mouseMove.x = static_cast<int>(point.x);
    event.mouseMove.y = static_cast<int>(point.y);
    return event;
}

sf::Event press(sf::Keyboard::Key key)
{
    sf::Event event;
    event.type = sf::Event::KeyPressed;
    event.key = sf::Event::KeyEvent();
    event.key.code = key;
    return event;
}

// Lets the game run until a tile of the wanted kind is falling, and returns its centre.
sf::Vector2f waitForTile(CountTilesAnimationSlide& slide, bool target)
{
    for (int frame = 0; frame < 60 * 20; ++frame) {
        for (const auto& tile : slide.activeTiles()) {
            if (tile.target == target)
                return centreOf(tile.shape.getGlobalBounds());
        }
        slide.update(FRAME);
    }
    CHECK(!"no tile of the wanted kind appeared");
    return sf::Vector2f();
}

void pickTile(CountTilesAnimationSlide& slide, bool target)
{
    slide.handleEvent(clickAt(waitForTile(slide, target)));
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

void tilesScoreGreenPicksAndMagentaPicksSeparately()
{
    std::mt19937 rng(5);
    CountTilesAnimationSlide slide;
    slide.enter(SCREEN, rng);

    waitForTile(slide, true);
    waitForTile(slide, false);
    for (const auto& tile : slide.activeTiles()) {
        CHECK(onScreen(tile.shape.getGlobalBounds()));
    }

    std::size_t before = slide.activeTiles().size();
    pickTile(slide, true);
    CHECK(slide.hits() == 1);
    CHECK(slide.wrong() == 0);
    CHECK(slide.activeTiles().size() == before - 1);

    pickTile(slide, false);
    CHECK(slide.hits() == 1);
    CHECK(slide.wrong() == 1);
    CHECK(slide.activeTiles().size() == before - 2);

    // Tiles are still near the top, so a click in the bottom corner lands on nothing.
    slide.handleEvent(clickAt(sf::Vector2f(3.f, SCREEN.y - 3.f)));
    CHECK(slide.hits() == 1);
    CHECK(slide.wrong() == 1);
    CHECK(slide.missed() == 0);

    slide.enter(SCREEN, rng);
    CHECK(slide.activeTiles().empty());
    CHECK(slide.hits() == 0);
    CHECK(slide.wrong() == 0);
}

void onlyGreenTilesCountAsMissed()
{
    std::mt19937 rng(6);
    CountTilesAnimationSlide slide;
    slide.enter(SCREEN, rng);

    int greenGone = 0, magentaGone = 0;
    for (int frame = 0; frame < 60 * 60; ++frame) {
        std::vector<CountTilesAnimationSlide::Tile> before = slide.activeTiles();
        slide.update(FRAME);

        // Nothing is picked here, so a tile that is no longer there fell off the bottom.
        for (const auto& old : before) {
            bool still = false;
            for (const auto& tile : slide.activeTiles()) {
                still = still || tile.shape.getPosition().x == old.shape.getPosition().x;
            }
            if (!still)
                (old.target ? greenGone : magentaGone)++;
        }
        for (const auto& tile : slide.activeTiles()) {
            CHECK(onScreen(sf::FloatRect(tile.shape.getPosition().x, 0.f, tile.shape.getSize().x, 1.f)));
        }
    }

    CHECK(greenGone > 0);
    CHECK(magentaGone > 0);
    CHECK(slide.missed() == greenGone);
    CHECK(slide.wrong() == 0);
    CHECK(slide.hits() == 0);
}

void tileLevelFollowsThePlayer()
{
    std::mt19937 rng(7);
    CountTilesAnimationSlide slide;
    slide.enter(SCREEN, rng);
    CHECK(slide.level() == CountTilesAnimationSlide::MIN_LEVEL);

    pickTile(slide, true);
    pickTile(slide, true);
    CHECK(slide.level() == 1);
    pickTile(slide, true);
    CHECK(slide.level() == 2);

    // A magenta pick drops a level and breaks the run of hits.
    pickTile(slide, true);
    pickTile(slide, true);
    pickTile(slide, false);
    CHECK(slide.level() == 1);
    pickTile(slide, true);
    CHECK(slide.level() == 1);

    for (int i = 0; i < 3 * 20; ++i) {
        pickTile(slide, true);
    }
    CHECK(slide.level() == CountTilesAnimationSlide::MAX_LEVEL);

    // Letting green tiles reach the bottom drops a level each time, down to the first.
    int startMissed = slide.missed();
    for (int frame = 0; frame < 60 * 120 && slide.missed() < startMissed + 20; ++frame) {
        int missedBefore = slide.missed();
        int levelBefore = slide.level();
        slide.update(FRAME);
        if (slide.missed() == missedBefore + 1)
            CHECK(slide.level() == std::max(levelBefore - 1, CountTilesAnimationSlide::MIN_LEVEL));
    }
    CHECK(slide.missed() == startMissed + 20);
    CHECK(slide.level() == CountTilesAnimationSlide::MIN_LEVEL);
}

void hoverPicksTilesOnlyWhenSwitchedOn()
{
    std::mt19937 rng(8);
    CountTilesAnimationSlide slide;
    slide.enter(SCREEN, rng);

    slide.handleEvent(moveTo(waitForTile(slide, true)));
    slide.update(FRAME);
    CHECK(!slide.pickingByHover());
    CHECK(slide.hits() == 0);

    slide.handleEvent(press(sf::Keyboard::H));
    CHECK(slide.pickingByHover());
    slide.update(FRAME);
    CHECK(slide.hits() == 1);

    // A resting pointer also picks a tile that falls onto it.
    slide.handleEvent(moveTo(waitForTile(slide, true) + sf::Vector2f(0.f, 120.f)));
    for (int frame = 0; frame < 60 * 3 && slide.hits() < 2; ++frame) {
        slide.update(FRAME);
    }
    CHECK(slide.hits() == 2);

    slide.handleEvent(press(sf::Keyboard::H));
    CHECK(!slide.pickingByHover());
}

void pursuitPathsStayOnScreenAndMoveSmoothly()
{
    typedef PursuitPathAnimationSlide::Path Path;

    std::mt19937 rng(9);
    PursuitPathAnimationSlide slide;
    slide.enter(SCREEN, rng);

    const Path expected[] = { Path::Vertical, Path::Diagonal, Path::Circle, Path::FigureEight };
    for (Path path : expected) {
        CHECK(slide.path() == path);

        sf::FloatRect first = slide.targetBounds();
        sf::Vector2f previous = centreOf(first);
        float left = first.left, right = first.left + first.width;
        float top = first.top, bottom = first.top + first.height;

        int frames = static_cast<int>(slide.lapSeconds() * 60.f);
        for (int frame = 0; frame < frames; ++frame) {
            // Changing speed part way round must not make the dot jump.
            if (frame == frames / 3)
                slide.handleEvent(press(sf::Keyboard::Up));
            if (frame == frames / 2)
                slide.handleEvent(press(sf::Keyboard::Down));

            slide.update(FRAME);
            sf::FloatRect bounds = slide.targetBounds();
            sf::Vector2f centre = centreOf(bounds);
            CHECK(onScreen(bounds));
            CHECK(std::hypot(centre.x - previous.x, centre.y - previous.y) < 25.f);
            previous = centre;

            left = std::min(left, bounds.left);
            right = std::max(right, bounds.left + bounds.width);
            top = std::min(top, bounds.top);
            bottom = std::max(bottom, bounds.top + bounds.height);
        }

        float width = right - left, height = bottom - top;
        switch (path)
        {
        case Path::Vertical:
            CHECK(width < first.width + 1.f);
            CHECK(height > 0.8f * SCREEN.y);
            break;
        case Path::Circle:
            CHECK(std::abs(width - height) < 2.f);
            CHECK(height > 0.8f * SCREEN.y);
            break;
        case Path::Diagonal:
        case Path::FigureEight:
            CHECK(width > 0.8f * SCREEN.x);
            CHECK(height > 0.8f * SCREEN.y);
            break;
        }

        slide.handleEvent(press(sf::Keyboard::Space));
    }
    CHECK(slide.path() == Path::Vertical);

    float usual = slide.lapSeconds();
    for (int i = 0; i < 20; ++i) {
        slide.handleEvent(press(sf::Keyboard::Up));
    }
    float fastest = slide.lapSeconds();
    for (int i = 0; i < 40; ++i) {
        slide.handleEvent(press(sf::Keyboard::Down));
    }
    CHECK(fastest < usual);
    CHECK(slide.lapSeconds() > usual);

    slide.handleEvent(press(sf::Keyboard::Space));
    slide.enter(SCREEN, rng);
    CHECK(slide.path() == Path::Vertical);
    CHECK(slide.lapSeconds() == usual);
}

int countSwitches(PacedSaccadeAnimationSlide& slide, int seconds)
{
    int switches = 0;
    for (int frame = 0; frame < 60 * seconds; ++frame) {
        int before = slide.activeTarget();
        slide.update(FRAME);
        if (slide.activeTarget() != before)
            ++switches;
    }
    return switches;
}

// Seconds between one switch and the next, measured in whole frames.
std::vector<float> gapsBetweenSwitches(PacedSaccadeAnimationSlide& slide, int seconds)
{
    std::vector<float> gaps;
    int framesSinceSwitch = 0;
    for (int frame = 0; frame < 60 * seconds; ++frame) {
        int before = slide.activeTarget();
        slide.update(FRAME);
        ++framesSinceSwitch;
        if (slide.activeTarget() != before) {
            gaps.push_back(framesSinceSwitch * FRAME);
            framesSinceSwitch = 0;
        }
    }
    return gaps;
}

void pacedJumpsCannotBeAnticipatedByDefault()
{
    std::mt19937 rng(11);
    PacedSaccadeAnimationSlide slide;
    slide.enter(SCREEN, rng);

    CHECK(slide.hasRandomTiming());
    CHECK(slide.jumpsPerMinute() == 60);

    // At 60 per minute the steady gap is one second.
    std::vector<float> gaps = gapsBetweenSwitches(slide, 120);
    float shortest = *std::min_element(gaps.begin(), gaps.end());
    float longest = *std::max_element(gaps.begin(), gaps.end());
    CHECK(shortest >= PacedSaccadeAnimationSlide::SHORTEST_GAP_FACTOR - 2.f * FRAME);
    CHECK(longest <= PacedSaccadeAnimationSlide::LONGEST_GAP_FACTOR + 2.f * FRAME);
    CHECK(longest - shortest > 0.5f);
    // The tempo is still the average.
    CHECK(std::abs(static_cast<int>(gaps.size()) - 120) <= 12);

    slide.handleEvent(press(sf::Keyboard::R));
    CHECK(!slide.hasRandomTiming());
    gaps = gapsBetweenSwitches(slide, 30);
    CHECK(gaps.size() >= 29);
    for (float gap : gaps) {
        CHECK(std::abs(gap - 1.f) <= 2.f * FRAME);
    }

    slide.handleEvent(press(sf::Keyboard::R));
    CHECK(slide.hasRandomTiming());
}

void pacedJumpsKeepTheChosenTempo()
{
    std::mt19937 rng(10);
    PacedSaccadeAnimationSlide slide;
    slide.enter(SCREEN, rng);
    slide.handleEvent(press(sf::Keyboard::R));

    CHECK(!slide.hasRandomTiming());
    CHECK(slide.jumpsPerMinute() == 60);
    CHECK(std::abs(countSwitches(slide, 30) - 30) <= 1);

    slide.handleEvent(press(sf::Keyboard::Up));
    slide.handleEvent(press(sf::Keyboard::Up));
    CHECK(slide.jumpsPerMinute() == 80);
    CHECK(std::abs(countSwitches(slide, 30) - 40) <= 1);

    for (int i = 0; i < 30; ++i) {
        slide.handleEvent(press(sf::Keyboard::Up));
    }
    CHECK(slide.jumpsPerMinute() == PacedSaccadeAnimationSlide::MAX_TEMPO);
    for (int i = 0; i < 30; ++i) {
        slide.handleEvent(press(sf::Keyboard::Down));
    }
    CHECK(slide.jumpsPerMinute() == PacedSaccadeAnimationSlide::MIN_TEMPO);

    // Side by side at first, one above the other after Space.
    sf::Vector2f a = centreOf(slide.targetBounds(0)), b = centreOf(slide.targetBounds(1));
    CHECK(a.y == b.y);
    CHECK(b.x - a.x > 0.5f * SCREEN.x);
    CHECK(onScreen(slide.targetBounds(0)) && onScreen(slide.targetBounds(1)));

    slide.handleEvent(press(sf::Keyboard::Space));
    a = centreOf(slide.targetBounds(0));
    b = centreOf(slide.targetBounds(1));
    CHECK(slide.isVertical());
    CHECK(a.x == b.x);
    CHECK(b.y - a.y > 0.5f * SCREEN.y);
    CHECK(onScreen(slide.targetBounds(0)) && onScreen(slide.targetBounds(1)));

    slide.enter(SCREEN, rng);
    CHECK(slide.jumpsPerMinute() == 60);
    CHECK(!slide.isVertical());
    CHECK(slide.hasRandomTiming());
    CHECK(slide.activeTarget() == 0);
}

}

int main()
{
    randomSpotStaysFullyOnScreen();
    randomSpotTimerRestartsWhenEntered();
    sideToSideStaysOnScreenAfterReentry();
    lineSweepsTheWholeWidth();
    tilesScoreGreenPicksAndMagentaPicksSeparately();
    onlyGreenTilesCountAsMissed();
    tileLevelFollowsThePlayer();
    hoverPicksTilesOnlyWhenSwitchedOn();
    pursuitPathsStayOnScreenAndMoveSmoothly();
    pacedJumpsCannotBeAnticipatedByDefault();
    pacedJumpsKeepTheChosenTempo();

    if (failures > 0) {
        std::printf("%d check(s) failed\n", failures);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
