# BareSnake OS

A two-stage BIOS bootloader and a freestanding C++17 kernel that boots straight into Snake. No GRUB, no host OS underneath.

> **Verification status:** game logic, scancode decoding and the kernel main loop are tested on a Linux host. **The image has not yet been assembled with NASM, built with i686-elf GCC, or booted in QEMU or on hardware.** Run `make test` to do that. See PROJECT_STATE.md.

## Features
Continuous movement, arrows and WASD, growth and score, speed-up, wall and self collision, win state, restart, quit to a kernel screen, coloured 80x25 display with incremental redraw.

## Prerequisites (Debian/Ubuntu)
```sh
sudo apt update
sudo apt install build-essential bison flex libgmp-dev libmpc-dev libmpfr-dev \
     texinfo wget nasm qemu-system-x86 gdb python3
```
`qemu-system-x86` provides `qemu-system-i386`.

## Cross-compiler
The host `gcc` is **not** a substitute. Build `i686-elf` binutils and GCC (takes a while):
```sh
export PREFIX="$HOME/opt/cross" TARGET=i686-elf
export PATH="$PREFIX/bin:$PATH"
mkdir -p ~/src && cd ~/src
wget https://ftp.gnu.org/gnu/binutils/binutils-2.42.tar.xz
wget https://ftp.gnu.org/gnu/gcc/gcc-13.3.0/gcc-13.3.0.tar.xz
tar xf binutils-2.42.tar.xz && tar xf gcc-13.3.0.tar.xz

mkdir build-binutils && cd build-binutils
../binutils-2.42/configure --target=$TARGET --prefix="$PREFIX" --with-sysroot --disable-nls --disable-werror
make -j"$(nproc)" && make install
cd ..

mkdir build-gcc && cd build-gcc
../gcc-13.3.0/configure --target=$TARGET --prefix="$PREFIX" --disable-nls --enable-languages=c,c++ --without-headers
make -j"$(nproc)" all-gcc all-target-libgcc
make install-gcc install-target-libgcc
```
Add `export PATH="$HOME/opt/cross/bin:$PATH"` to `~/.profile`.

## Build and run
| Command | Effect |
|---|---|
| `make` or `make image` | build `build/baresnake.img` |
| `make run` | boot it in QEMU |
| `make test` | host tests, image checks, headless QEMU boot test |
| `make test-host` | host tests only (needs just `g++`) |
| `make debug` | QEMU paused with a GDB stub |
| `make clean` | delete `build/` |

Manual run: `qemu-system-i386 -drive format=raw,file=build/baresnake.img`

## Controls
| Key | Action |
|---|---|
| Arrows / WASD | start and steer |
| Enter / Space | start from the title screen |
| R / Enter / Space | restart after game over |
| Enter / R / Space | return to the game from the kernel screen |
| Esc | quit to the kernel screen |

## Architecture
```
BIOS -> stage1 (sector 0) -> stage2 (sectors 1-4) -> kernel (sector 5+, at 0x10000)
kernel.cpp (screens, rendering) -> game/snake.cpp (rules)
                                -> drivers/ (VGA, keyboard, PIT)
```
* **Bootloader:** stage 1 sets up segments and stack, saves the drive number and loads stage 2 with INT 13h AH=42h (3 attempts). Stage 2 loads the kernel, enables A20 and switches modes. See [docs/boot-process.md](docs/boot-process.md).
* **Memory layout:** [docs/memory-layout.md](docs/memory-layout.md).
* **Protected mode:** `cli`, `lgdt`, set CR0.PE, far jump to selector 0x08, reload data segments with 0x10, stack at 0x90000.
* **Kernel:** freestanding, no interrupts, one polling loop. See [docs/architecture.md](docs/architecture.md).
* **VGA:** writes character/attribute words to 0xB8000 with bounds checks; the hardware cursor is hidden.
* **Keyboard:** polls ports 0x64/0x60 and decodes scancode set 1, including E0-prefixed arrows; releases are ignored.
* **Timer:** PIT channel 0 at about 100 Hz. The loop latches the counter and counts a tick each time it reloads.
* **Snake:** ring buffer of fixed size plus an occupancy map; food goes on a randomly chosen free cell; up to two turns are queued and reversals rejected.

## Debugging
Run `make debug`, then in another terminal:
```sh
gdb build/kernel.elf -ex 'target remote :1234' -ex 'break kernel_main' -ex continue
```
The kernel prints markers (`KERNEL`, `TITLE`, `PLAY`, ...) to QEMU's debug console. GDB's disassembly of the 16-bit boot code is unreliable; use `objdump -D -b binary -mi8086` on the stage binaries.

## Known limitations
* Legacy BIOS with INT 13h extensions only: no UEFI, no CHS fallback, so it will not boot as a floppy.
* No IDT: a CPU exception triple-faults and reboots the machine.
* The polled timer loses ticks if the loop stalls for over 10 ms (the game just slows briefly).
* The keyboard must deliver set 1 codes (PS/2 or BIOS USB emulation).
* The random generator (xorshift32, seeded from the CPU timestamp counter at start) is predictable and has slight modulo bias. Requires a CPU with `rdtsc`.
* "Quit" does not power off the machine.
* The linker may warn about an RWX segment; this is expected for a flat kernel image.
