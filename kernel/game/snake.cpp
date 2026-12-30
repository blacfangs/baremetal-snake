#include "snake.h"

namespace {
bool opposite(Direction a, Direction b) {
    return (a == Direction::Up && b == Direction::Down) ||
           (a == Direction::Down && b == Direction::Up) ||
           (a == Direction::Left && b == Direction::Right) ||
           (a == Direction::Right && b == Direction::Left);
}
}

void SnakeGame::reset(uint32_t seed) {
    random_.seed(seed);
    for (int i = 0; i < BOARD_CELLS; ++i) used_[i] = false;
    head_ = 0;
    length_ = 0;
    score_ = 0;
    direction_ = Direction::Right;
    queued_count_ = 0;
    for (int i = START_LENGTH - 1; i >= 0; --i)
        push_head({static_cast<int8_t>(BOARD_WIDTH / 2 - i),
                   static_cast<int8_t>(BOARD_HEIGHT / 2)});
    place_food();
}

Point SnakeGame::segment(int i) const {
    return body_[(head_ - i + BOARD_CELLS) % BOARD_CELLS];
}

void SnakeGame::push_head(Point p) {
    head_ = (head_ + 1) % BOARD_CELLS;
    body_[head_] = p;
    used_[index(p)] = true;
    ++length_;
}

/* Checking against the last queued direction rules out 180-degree turns. */
void SnakeGame::turn(Direction direction) {
    const Direction last = queued_count_ ? queued_[queued_count_ - 1] : direction_;
    if (queued_count_ == 2 || direction == last || opposite(direction, last)) return;
    queued_[queued_count_++] = direction;
}

/* Picks the n-th free cell, so it always terminates. */
void SnakeGame::place_food() {
    int n = static_cast<int>(random_.next() % static_cast<uint32_t>(BOARD_CELLS - length_));
    for (int i = 0; i < BOARD_CELLS; ++i) {
        if (used_[i] || n--) continue;
        food_ = {static_cast<int8_t>(i % BOARD_WIDTH), static_cast<int8_t>(i / BOARD_WIDTH)};
        return;
    }
}

StepResult SnakeGame::step() {
    if (queued_count_) {
        direction_ = queued_[0];
        queued_[0] = queued_[1];
        --queued_count_;
    }
    Point next = head();
    switch (direction_) {
        case Direction::Up:    --next.y; break;
        case Direction::Down:  ++next.y; break;
        case Direction::Left:  --next.x; break;
        case Direction::Right: ++next.x; break;
    }
    if (next.x < 0 || next.x >= BOARD_WIDTH || next.y < 0 || next.y >= BOARD_HEIGHT)
        return StepResult::Died;

    const bool eating = next == food_;
    if (!eating) {                      /* the tail moves out of the way first */
        used_[index(segment(length_ - 1))] = false;
        --length_;
    }
    if (used_[index(next)]) return StepResult::Died;
    push_head(next);
    if (!eating) return StepResult::Moved;

    ++score_;
    if (length_ == BOARD_CELLS) return StepResult::Won;
    place_food();
    return StepResult::Ate;
}
