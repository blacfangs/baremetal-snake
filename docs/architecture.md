# Kernel architecture

| Module | Interface | Hardware access |
|---|---|---|
| `kernel.cpp` | screen states and drawing | through drivers, plus RDTSC and the debug port |
| `game/snake` | `reset`, `turn`, `step` | none |
| `drivers/vga` | `vga_*` | 0xB8000, ports 0x3D4/0x3D5 |
| `drivers/scancode` | `ScancodeDecoder::feed` | none |
| `drivers/keyboard` | `keyboard_init`, `keyboard_poll` | ports 0x60/0x64 |
| `drivers/timer` | `timer_init`, `timer_poll`, `timer_ticks` | ports 0x40/0x43 |

Entry convention: 32-bit protected mode, flat segments, interrupts off, stack at 0x90000, no arguments.

States: Title -> Playing -> Over -> Playing; Esc leads to Shell, which returns to Playing.

No global constructors are allowed (the linker script enforces this), so globals must be constant-initialised or left in `.bss`.

Speed: one step every 12 ticks, one tick faster per 5 food, minimum 5.
