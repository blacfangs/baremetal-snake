/* Host replacement for include/io.h, used only by tests/sim.cpp. */
#ifndef BARESNAKE_IO_H
#define BARESNAKE_IO_H
#include <stdint.h>
void outb(uint16_t port, uint8_t value);
uint8_t inb(uint16_t port);
inline uint32_t read_tsc_low() { return 12345; }
void debug_log(const char* text);
#endif
