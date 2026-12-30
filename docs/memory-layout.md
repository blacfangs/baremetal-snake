# Memory layout

| Physical address | Use |
|---|---|
| 0x00000-0x004FF | BIOS vectors and data |
| below 0x7C00 | real-mode stack (grows down) |
| 0x07C00-0x07DFF | stage 1 |
| 0x07E00-0x085FF | stage 2 (including GDT) |
| 0x10000-0x17FFF | kernel image (32 KiB limit) |
| after the image | kernel .bss |
| below 0x90000 | protected-mode stack (grows down) |
| 0xB8000 | VGA text buffer |

The linker rejects a kernel whose `.bss` passes 0x80000, leaving 64 KiB for the stack. The load address appears in both `boot/layout.inc` and `kernel/linker.ld`; `make test` checks that they agree.

GDT: null, 0x08 flat ring-0 code, 0x10 flat ring-0 data.
