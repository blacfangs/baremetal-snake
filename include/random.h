#ifndef BARESNAKE_RANDOM_H
#define BARESNAKE_RANDOM_H
#include "types.h"

/* xorshift32: small and fast, not suitable for security. */
class Random {
public:
    void seed(uint32_t value) { state_ = value ? value : 0x2545F491u; }
    uint32_t next();
private:
    uint32_t state_;    /* no initializer: that would need a global constructor */
};
#endif
