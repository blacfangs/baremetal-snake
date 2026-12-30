#ifndef BARESNAKE_VGA_H
#define BARESNAKE_VGA_H
#include "types.h"

constexpr int VGA_WIDTH = 80;
constexpr int VGA_HEIGHT = 25;

enum VgaColor : uint8_t {
    BLACK, BLUE, GREEN, CYAN, RED, MAGENTA, BROWN, LIGHT_GREY,
    DARK_GREY, LIGHT_BLUE, LIGHT_GREEN, LIGHT_CYAN, LIGHT_RED, PINK, YELLOW, WHITE
};

constexpr uint8_t vga_color(VgaColor fg, VgaColor bg = BLACK) {
    return static_cast<uint8_t>(fg | (bg << 4));
}

void vga_init();
void vga_clear();
void vga_put_char(int x, int y, char character, uint8_t color);
void vga_write_string(int x, int y, const char* text, uint8_t color);
void vga_write_number(int x, int y, uint32_t value, uint8_t color);
void vga_set_cursor(int x, int y);
void vga_hide_cursor();
#endif
