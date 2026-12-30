# Boot process

| Disk sectors (LBA) | Contents |
|---|---|
| 0 | stage 1, 512 bytes, ends in `55 AA` |
| 1-4 | stage 2, 2048 bytes, starts with magic `0x5332` |
| 5-68 | kernel, at most 64 sectors (32 KiB) |

The image is padded to 1 MiB. Constants live in `boot/layout.inc`.

1. The BIOS loads stage 1 at 0x7C00 with the drive number in DL.
2. Stage 1 normalises CS, sets DS/ES/SS=0 and SP=0x7C00, checks for INT 13h extensions, reads stage 2 to 0x7E00 and checks its magic.
3. Stage 2 selects text mode 3 and reads the kernel to 1000:0000. The Makefile passes the exact sector count as `KERNEL_SECTORS`.
4. A20 is tested, then enabled if needed by BIOS INT 15h, port 0x92 or the keyboard controller.
5. Interrupts off, GDT loaded, CR0.PE set, far jump, segments and ESP initialised, jump to 0x10000.
6. `kernel/entry.asm` zeroes `.bss` and calls `kernel_main`.

Errors print a message with the BIOS and halt.
