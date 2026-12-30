/* Runs the unmodified kernel and drivers on a Linux host against fake ports
 * and a page mapped at 0xB8000. It does not test the boot code. */
#include <sys/mman.h>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <string>
#include "io.h"

extern "C" void kernel_main();

namespace {
std::deque<uint8_t> keys;
std::string marks;
uint16_t pit = 11932;
bool high_byte;
long polls;
int stage;

void require(bool ok, const char* what) {
    if (ok) return;
    std::printf("SIM FAIL: %s\nlog: %s\n", what, marks.c_str());
    std::exit(1);
}
void dump() {
    const uint16_t* v = reinterpret_cast<const uint16_t*>(0xB8000);
    for (int y = 0; y < 25; ++y) {
        for (int x = 0; x < 80; ++x) std::putchar(v[y * 80 + x] & 0xFF);
        std::putchar('\n');
    }
}
}

void outb(uint16_t, uint8_t) {}

uint8_t inb(uint16_t port) {
    require(++polls < 1000000, "expected event never happened");
    if (port == 0x64) return keys.empty() ? 0 : 1;
    if (port == 0x60) { uint8_t k = keys.front(); keys.pop_front(); return k; }
    if (port == 0x40) {
        const uint8_t byte = high_byte ? pit >> 8 : pit & 0xFF;
        if (high_byte) pit = pit > 1000 ? pit - 1000 : 11932;
        high_byte = !high_byte;
        return byte;
    }
    return 0;
}

/* Each boot or game marker drives the next scripted key press. */
void debug_log(const char* text) {
    const std::string m = text;
    marks += m + " ";
    polls = 0;
    if (m == "TITLE") keys = {0xE0, 0x48};                        /* Up */
    else if (m == "GAMEOVER") { require(stage == 1, "order"); dump(); keys = {0x13}; }
    else if (m == "PLAY") {
        if (++stage == 2) keys = {0x01};                          /* Esc */
        if (stage == 3) {
            require(marks.find("KERNEL TITLE PLAY") == 0, "boot order");
            require(marks.find("GAMEOVER PLAY SHELL PLAY") != std::string::npos, "state order");
            dump();
            std::printf("kernel simulation passed: %s\n", marks.c_str());
            std::exit(0);
        }
    } else if (m == "SHELL") keys = {0x1C};                       /* Enter */
}

int main() {
    void* page = mmap(reinterpret_cast<void*>(0xB8000), 4096, PROT_READ | PROT_WRITE,
                      MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    require(page == reinterpret_cast<void*>(0xB8000), "cannot map VGA page");
    kernel_main();
}
