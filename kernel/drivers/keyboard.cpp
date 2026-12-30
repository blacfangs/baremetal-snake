/* Polled PS/2 keyboard. Relies on the controller's set 1 translation,
 * which a PC BIOS leaves enabled. */
#include "keyboard.h"
#include "io.h"

namespace {
constexpr uint16_t DATA_PORT = 0x60;
constexpr uint16_t STATUS_PORT = 0x64;
constexpr uint8_t OUTPUT_FULL = 0x01;
constexpr uint8_t FROM_MOUSE = 0x20;
ScancodeDecoder decoder;
}

void keyboard_init() {
    /* Discard bytes left from boot; bounded in case no controller exists. */
    for (int i = 0; i < 32 && (inb(STATUS_PORT) & OUTPUT_FULL); ++i) inb(DATA_PORT);
}

Key keyboard_poll() {
    const uint8_t status = inb(STATUS_PORT);
    if (!(status & OUTPUT_FULL)) return Key::None;
    const uint8_t data = inb(DATA_PORT);
    if (status & FROM_MOUSE) return Key::None;
    return decoder.feed(data);
}
