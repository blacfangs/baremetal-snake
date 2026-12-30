#ifndef BARESNAKE_TIMER_H
#define BARESNAKE_TIMER_H
#include "types.h"

constexpr uint32_t TIMER_HZ = 100;

void timer_init();
void timer_poll();          /* must run more often than every 10 ms */
uint32_t timer_ticks();
#endif
