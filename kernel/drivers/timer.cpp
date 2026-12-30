/* PIT channel 0, polled. Interrupts stay disabled: a tick is counted each
 * time the down-counter reloads. */
#include "timer.h"
#include "io.h"

namespace {
constexpr uint16_t CHANNEL0 = 0x40;
constexpr uint16_t COMMAND = 0x43;
constexpr uint8_t RATE_GENERATOR = 0x34;   /* ch 0, lo/hi byte, mode 2 */
constexpr uint8_t LATCH_CHANNEL0 = 0x00;
constexpr uint32_t PIT_HZ = 1193182;
constexpr uint16_t DIVISOR = (PIT_HZ + TIMER_HZ / 2) / TIMER_HZ;

uint32_t ticks;
uint16_t previous;

uint16_t read_counter() {
    outb(COMMAND, LATCH_CHANNEL0);
    const uint8_t low = inb(CHANNEL0);
    const uint8_t high = inb(CHANNEL0);
    return static_cast<uint16_t>(low | (high << 8));
}
}

void timer_init() {
    outb(COMMAND, RATE_GENERATOR);
    outb(CHANNEL0, DIVISOR & 0xFF);
    outb(CHANNEL0, DIVISOR >> 8);
    ticks = 0;
    previous = read_counter();
}

void timer_poll() {
    const uint16_t current = read_counter();
    if (current > previous) ++ticks;
    previous = current;
}

uint32_t timer_ticks() { return ticks; }
