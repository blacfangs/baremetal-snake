#include "keyboard.h"

Key ScancodeDecoder::feed(uint8_t code) {
    if (skip_) { --skip_; return Key::None; }
    if (code == 0xE1) { skip_ = 2; return Key::None; }    /* Pause key */
    if (code == 0xE0) { extended_ = true; return Key::None; }

    const bool extended = extended_;
    extended_ = false;
    if (code & 0x80) return Key::None;                    /* key release */

    switch (code) {
        case 0x48: return Key::Up;      /* arrows (E0) and keypad */
        case 0x50: return Key::Down;
        case 0x4B: return Key::Left;
        case 0x4D: return Key::Right;
    }
    if (code == 0x1C) return Key::Restart;                /* either Enter */
    if (extended) return Key::None;
    switch (code) {
        case 0x11: return Key::Up;      /* W */
        case 0x1F: return Key::Down;    /* S */
        case 0x1E: return Key::Left;    /* A */
        case 0x20: return Key::Right;   /* D */
        case 0x01: return Key::Escape;
        case 0x13:                      /* R */
        case 0x39: return Key::Restart; /* Space */
        default:   return Key::None;
    }
}
