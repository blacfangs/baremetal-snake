/* GCC may emit calls to these even with -ffreestanding. */
#include "types.h"

extern "C" void* memset(void* dest, int value, size_t count) {
    auto* d = static_cast<uint8_t*>(dest);
    while (count--) *d++ = static_cast<uint8_t>(value);
    return dest;
}

extern "C" void* memmove(void* dest, const void* src, size_t count) {
    auto* d = static_cast<uint8_t*>(dest);
    auto* s = static_cast<const uint8_t*>(src);
    if (d < s) {
        while (count--) *d++ = *s++;
    } else {
        while (count--) d[count] = s[count];
    }
    return dest;
}

extern "C" void* memcpy(void* dest, const void* src, size_t count) {
    return memmove(dest, src, count);
}

extern "C" int memcmp(const void* a, const void* b, size_t count) {
    auto* x = static_cast<const uint8_t*>(a);
    auto* y = static_cast<const uint8_t*>(b);
    for (; count--; ++x, ++y)
        if (*x != *y) return *x - *y;
    return 0;
}
