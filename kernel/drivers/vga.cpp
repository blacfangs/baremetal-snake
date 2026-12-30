#include "vga.h"
#include "io.h"

namespace {
volatile uint16_t* const VGA_MEMORY = reinterpret_cast<volatile uint16_t*>(0xB8000);
constexpr uint16_t CRTC_INDEX = 0x3D4;
constexpr uint16_t CRTC_DATA = 0x3D5;
constexpr uint8_t CURSOR_START = 0x0A;
constexpr uint8_t CURSOR_HIGH = 0x0E;
constexpr uint8_t CURSOR_LOW = 0x0F;
constexpr uint8_t CURSOR_DISABLE = 0x20;

void crtc_write(uint8_t reg, uint8_t value) {
    outb(CRTC_INDEX, reg);
    outb(CRTC_DATA, value);
}
}

void vga_init() {
    vga_hide_cursor();
    vga_clear();
}

void vga_clear() {
    for (int y = 0; y < VGA_HEIGHT; ++y)
        for (int x = 0; x < VGA_WIDTH; ++x)
            vga_put_char(x, y, ' ', vga_color(LIGHT_GREY));
}

void vga_put_char(int x, int y, char character, uint8_t color) {
    if (x < 0 || x >= VGA_WIDTH || y < 0 || y >= VGA_HEIGHT) return;
    VGA_MEMORY[y * VGA_WIDTH + x] =
        static_cast<uint16_t>(static_cast<uint8_t>(character) | (color << 8));
}

void vga_write_string(int x, int y, const char* text, uint8_t color) {
    while (*text) vga_put_char(x++, y, *text++, color);
}

void vga_write_number(int x, int y, uint32_t value, uint8_t color) {
    char digits[11];
    int i = 10;
    digits[i] = '\0';
    do {
        digits[--i] = static_cast<char>('0' + value % 10);
        value /= 10;
    } while (value);
    vga_write_string(x, y, &digits[i], color);
}

void vga_set_cursor(int x, int y) {
    const uint16_t position = static_cast<uint16_t>(y * VGA_WIDTH + x);
    crtc_write(CURSOR_HIGH, static_cast<uint8_t>(position >> 8));
    crtc_write(CURSOR_LOW, static_cast<uint8_t>(position));
}

void vga_hide_cursor() { crtc_write(CURSOR_START, CURSOR_DISABLE); }
