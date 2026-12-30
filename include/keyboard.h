#ifndef BARESNAKE_KEYBOARD_H
#define BARESNAKE_KEYBOARD_H
#include "types.h"

enum class Key : uint8_t { None, Up, Down, Left, Right, Escape, Restart };

/* Scancode set 1 decoder, free of hardware access so it can be unit tested. */
class ScancodeDecoder {
public:
    Key feed(uint8_t code);     /* returns a key only for presses */
private:
    bool extended_ = false;
    uint8_t skip_ = 0;
};

void keyboard_init();
Key keyboard_poll();
#endif
