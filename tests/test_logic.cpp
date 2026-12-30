/* Host-side tests for the hardware-independent code. */
#include <cstdio>
#include <cstdlib>
#include "keyboard.h"
#include "game/snake.h"

#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); std::exit(1); } } while (0)

static SnakeGame g;

static void feed_one() {    /* put food ahead of a right-moving head and eat it */
    g.set_food({static_cast<int8_t>(g.head().x + 1), g.head().y});
    CHECK(g.step() == StepResult::Ate);
}

int main() {
    g.reset(1);
    const Point start = g.head();
    g.set_food({0, 0});
    CHECK(g.length() == START_LENGTH && g.score() == 0);
    CHECK(g.step() == StepResult::Moved && g.head().x == start.x + 1);
    g.turn(Direction::Left);                        /* reversal ignored */
    CHECK(g.step() == StepResult::Moved && g.head().x == start.x + 2);

    feed_one();
    CHECK(g.length() == START_LENGTH + 1 && g.score() == 1);

    g.reset(2); g.set_food({0, 0});                 /* wall */
    int steps = 0;
    while (g.step() != StepResult::Died) ++steps;
    CHECK(steps == BOARD_WIDTH - 1 - BOARD_WIDTH / 2);

    g.reset(3); feed_one();                         /* self: length 5 */
    g.set_food({0, 0});
    g.turn(Direction::Down); g.turn(Direction::Left);
    CHECK(g.step() == StepResult::Moved);
    CHECK(g.step() == StepResult::Moved);
    g.turn(Direction::Up);
    CHECK(g.step() == StepResult::Died);

    g.reset(4); g.set_food({0, 0});                 /* chasing the tail is legal */
    g.turn(Direction::Down); g.turn(Direction::Left);
    CHECK(g.step() == StepResult::Moved && g.step() == StepResult::Moved);
    g.turn(Direction::Up);
    CHECK(g.step() == StepResult::Moved);

    for (uint32_t seed = 1; seed < 5000; ++seed) {  /* food never on the snake */
        g.reset(seed);
        CHECK(!g.occupied(g.food()));
        CHECK(g.food().x >= 0 && g.food().x < BOARD_WIDTH);
        CHECK(g.food().y >= 0 && g.food().y < BOARD_HEIGHT);
    }

    ScancodeDecoder d;
    CHECK(d.feed(0x11) == Key::Up && d.feed(0x91) == Key::None);
    CHECK(d.feed(0xE0) == Key::None && d.feed(0x4B) == Key::Left);
    CHECK(d.feed(0xE0) == Key::None && d.feed(0xCB) == Key::None);
    CHECK(d.feed(0xE0) == Key::None && d.feed(0x1F) == Key::None);
    CHECK(d.feed(0x1F) == Key::Down && d.feed(0x01) == Key::Escape);
    CHECK(d.feed(0xE1) == Key::None && d.feed(0x1D) == Key::None && d.feed(0x45) == Key::None);
    std::puts("logic tests passed");
}
