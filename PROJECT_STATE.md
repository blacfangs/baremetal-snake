# Project state

**Decisions:** two-stage BIOS loader, LBA reads, 32-bit flat model, no interrupts, polled PIT and PS/2. Layout: docs/boot-process.md and docs/memory-layout.md. All planned files are written.

**Passed (Linux host, g++ 13.3, GNU ld 2.42):**
- `make test-host`: game rules, food placement, scancodes, and the real kernel and drivers against fake ports (title, play, game over, restart, quit, replay).
- Freestanding `-m32` kernel link: no undefined symbols, 5316 bytes, 11 of 64 sectors.
- Boot assembly translated to GNU `as`: stage 1 is 512 bytes with a valid signature, stage 2 is 2048.

**Not tested:** NASM assembly, i686-elf build, any boot, A20, the mode switch, real VGA/keyboard/PIT behaviour, GDB session, the toolchain install commands, `scripts/smoke.py` against QEMU.

**Next:** install the tools (README), run `make test`, then `make run` and play. If something fails, paste the full output.
