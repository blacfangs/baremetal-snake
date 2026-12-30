#include "io.h"
#include "keyboard.h"
#include "timer.h"
#include "vga.h"
#include "game/snake.h"

namespace {
constexpr int BORDER_TOP = 1;
constexpr int BORDER_BOTTOM = BORDER_TOP + BOARD_HEIGHT + 1;
constexpr uint8_t TEXT = vga_color(WHITE);
constexpr uint8_t HINT = vga_color(LIGHT_GREY);
constexpr uint8_t WALL = vga_color(LIGHT_BLUE);
constexpr uint8_t HEAD = vga_color(YELLOW);
constexpr uint8_t BODY = vga_color(LIGHT_GREEN);
constexpr uint8_t FOOD = vga_color(LIGHT_RED);

enum class State { Title, Playing, Over, Shell };

SnakeGame game;     /* in .bss: too large to keep on the stack */

void centre(int y, const char* text, uint8_t color) {
    int length = 0;
    while (text[length]) ++length;
    vga_write_string((VGA_WIDTH - length) / 2, y, text, color);
}

void draw_cell(Point p, char c, uint8_t color) {
    vga_put_char(p.x + 1, p.y + BORDER_TOP + 1, c, color);
}

void draw_frame() {
    vga_clear();
    for (int x = 0; x < VGA_WIDTH; ++x) {
        const char c = (x == 0 || x == VGA_WIDTH - 1) ? '+' : '-';
        vga_put_char(x, BORDER_TOP, c, WALL);
        vga_put_char(x, BORDER_BOTTOM, c, WALL);
    }
    for (int y = BORDER_TOP + 1; y < BORDER_BOTTOM; ++y) {
        vga_put_char(0, y, '|', WALL);
        vga_put_char(VGA_WIDTH - 1, y, '|', WALL);
    }
    vga_write_string(1, 0, "BareSnake OS", BODY);
    centre(24, "Arrows/WASD: steer   Esc: quit", HINT);
}

void draw_score() {
    vga_write_string(66, 0, "Score: ", TEXT);
    vga_write_number(73, 0, game.score(), TEXT);
}

void show_title() {
    draw_frame();
    centre(10, "S N A K E", BODY);
    centre(13, "Press a direction, Enter or Space to start", TEXT);
    debug_log("TITLE");
}

void start_game() {
    game.reset(read_tsc_low());     /* key press timing provides the seed */
    draw_frame();
    draw_score();
    for (int i = game.length() - 1; i >= 0; --i)
        draw_cell(game.segment(i), i ? '#' : '@', i ? BODY : HEAD);
    draw_cell(game.food(), '*', FOOD);
    debug_log("PLAY");
}

void show_shell() {
    vga_clear();
    vga_write_string(0, 0, "BareSnake OS kernel", BODY);
    vga_write_string(0, 2, "Game closed. Press Enter to play again.", TEXT);
    vga_write_string(0, 3, "It is safe to power off the virtual machine.", HINT);
    debug_log("SHELL");
}

/* Redraws only the cells that changed. Returns false when the game ends. */
bool advance() {
    const Point old_head = game.head();
    const Point old_tail = game.segment(game.length() - 1);
    const StepResult result = game.step();

    if (result == StepResult::Died) {
        centre(11, " GAME OVER ", vga_color(WHITE, RED));
        centre(13, " R/Enter/Space: restart   Esc: quit ", TEXT);
        debug_log("GAMEOVER");
        return false;
    }
    if (result == StepResult::Moved && !game.occupied(old_tail))
        draw_cell(old_tail, ' ', HINT);
    draw_cell(old_head, '#', BODY);
    draw_cell(game.head(), '@', HEAD);
    if (result == StepResult::Ate) {
        draw_cell(game.food(), '*', FOOD);
        draw_score();
        debug_log("ATE");
    }
    if (result == StepResult::Won) {
        draw_score();
        centre(11, " YOU WIN  -  Enter to restart ", vga_color(BLACK, YELLOW));
        return false;
    }
    return true;
}

/* 8 moves/s at the start, one tick faster per 5 food, at most 20 moves/s. */
uint32_t step_interval() {
    const uint32_t faster = game.score() / 5;
    return faster < 7 ? 12 - faster : 5;
}

Direction to_direction(Key key) {
    switch (key) {
        case Key::Up:   return Direction::Up;
        case Key::Down: return Direction::Down;
        case Key::Left: return Direction::Left;
        default:        return Direction::Right;
    }
}
}

extern "C" void kernel_main() {
    debug_log("KERNEL");
    vga_init();
    keyboard_init();
    timer_init();

    State state = State::Title;
    uint32_t last_step = 0;
    show_title();

    for (;;) {
        timer_poll();
        const Key key = keyboard_poll();
        const bool steering = key >= Key::Up && key <= Key::Right;

        if (key == Key::Escape && state != State::Shell) {
            state = State::Shell;
            show_shell();
        } else if ((state == State::Title && (steering || key == Key::Restart)) ||
                   ((state == State::Over || state == State::Shell) && key == Key::Restart)) {
            start_game();
            if (steering) game.turn(to_direction(key));
            state = State::Playing;
            last_step = timer_ticks();
        } else if (state == State::Playing) {
            if (steering) game.turn(to_direction(key));
            if (timer_ticks() - last_step >= step_interval()) {
                last_step = timer_ticks();
                if (!advance()) state = State::Over;
            }
        }
    }
}
