#ifndef BARESNAKE_SNAKE_H
#define BARESNAKE_SNAKE_H
#include "random.h"
#include "types.h"

constexpr int BOARD_WIDTH = 78;
constexpr int BOARD_HEIGHT = 21;
constexpr int BOARD_CELLS = BOARD_WIDTH * BOARD_HEIGHT;
constexpr int START_LENGTH = 4;

struct Point { int8_t x, y; };
inline bool operator==(Point a, Point b) { return a.x == b.x && a.y == b.y; }

enum class Direction : uint8_t { Up, Down, Left, Right };
enum class StepResult : uint8_t { Moved, Ate, Died, Won };

/* Game rules only: no hardware access. */
class SnakeGame {
public:
    void reset(uint32_t seed);
    void turn(Direction direction);     /* up to two turns are queued */
    StepResult step();

    int length() const { return length_; }
    uint32_t score() const { return score_; }
    Point segment(int i) const;         /* 0 = head */
    Point head() const { return segment(0); }
    Point food() const { return food_; }
    bool occupied(Point p) const { return used_[index(p)]; }
    void set_food(Point p) { food_ = p; }   /* used by tests */

private:
    static int index(Point p) { return p.y * BOARD_WIDTH + p.x; }
    void push_head(Point p);
    void place_food();

    Point body_[BOARD_CELLS];           /* ring buffer */
    bool used_[BOARD_CELLS];
    int head_, length_;
    uint32_t score_;
    Point food_;
    Direction direction_;
    Direction queued_[2];
    int queued_count_;
    Random random_;
};
#endif
