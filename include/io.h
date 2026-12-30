#ifndef BARESNAKE_IO_H
#define BARESNAKE_IO_H
#include "types.h"

inline void outb(uint16_t port, uint8_t value) {
    asm volatile("outb %0, %1" : : "a"(value), "Nd"(port));
}
inline uint8_t inb(uint16_t port) {
    uint8_t value;
    asm volatile("inb %1, %0" : "=a"(value) : "Nd"(port));
    return value;
}
inline uint32_t read_tsc_low() {
    uint32_t low, high;
    asm volatile("rdtsc" : "=a"(low), "=d"(high));
    return low;
}
/* QEMU's -debugcon port; used for boot and test markers. */
inline void debug_log(const char* text) {
    while (*text) outb(0xE9, static_cast<uint8_t>(*text++));
    outb(0xE9, '\n');
}
#endif
