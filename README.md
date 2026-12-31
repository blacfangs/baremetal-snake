<picture>
  <source media="(max-width: 600px)" srcset="assets/readme/hero-narrow.svg">
  <img src="assets/readme/hero-wide.svg" width="100%" alt="BareSnake OS: a two-stage BIOS bootloader and freestanding C++17 kernel running Snake. Host tests pass; not yet booted.">
</picture>

<p align="center">
<img src="https://img.shields.io/badge/language-C%2B%2B17%20and%20x86%20asm-0000A8?style=flat-square&logo=cplusplus&logoColor=white" alt="language: C++17 and x86 asm">
<img src="https://img.shields.io/badge/target-i686%20legacy%20BIOS-00A8A8?style=flat-square" alt="target: i686 legacy BIOS">
<img src="https://img.shields.io/badge/boot%20test-pending-A85400?style=flat-square" alt="boot test: pending">
<a href="LICENSE"><img src="https://img.shields.io/badge/licence-MIT-00A800?style=flat-square" alt="licence: MIT"></a>
</p>

# BareSnake OS

No GRUB and no host operating system underneath. The BIOS loads 512 bytes, those load a second stage, and that enters protected mode and hands control to a freestanding C++ kernel. The kernel's one job is to run Snake.

<p align="center"><a href="#power-on-self-test">Status</a> · <a href="#from-reset-to-kernel_main">Boot path</a> · <a href="#memory-map">Memory</a> · <a href="#build-and-run">Build</a> · <a href="#controls">Controls</a> · <a href="#known-limitations">Limits</a></p>

## Power-on self-test

What has been checked, and what has not.

```text
[ PASS ]  game rules, food placement, scancode decoding    (Linux host)
[ PASS ]  kernel and drivers against fake I/O ports        (Linux host)
[ PASS ]  freestanding -m32 kernel link: 5316 bytes, 11 of 64 sectors
[ PASS ]  boot stages translated to GNU as: 512 B and 2048 B
[ ---- ]  NASM assembly and i686-elf build
[ ---- ]  boot in QEMU or on real hardware
```

> [!IMPORTANT]
> **The image has not yet been assembled with NASM, built with i686-elf GCC, or booted.** `make test` runs those checks. Details are in [PROJECT_STATE.md](PROJECT_STATE.md).

## What the game does

| Play | Screen |
|:--|:--|
| Continuous movement with arrows or WASD | Coloured 80×25 text display |
| Growth, score and speed-up | Incremental redraw |
| Wall and self collision, win state | Title, game over and kernel screens |
| Restart, or quit to the kernel screen | Hardware cursor hidden |

## From reset to `kernel_main`

```mermaid
flowchart TD
    A["BIOS loads sector 0 at 0x7C00"] --> B["Stage 1: set segments and stack,<br/>read stage 2 with INT 13h AH=42h, 3 attempts"]
    B --> C["Stage 2: text mode 3,<br/>load kernel to 0x10000"]
    C --> D["Enable A20"]
    D --> E["cli, lgdt, set CR0.PE,<br/>far jump to selector 0x08"]
    E --> F["entry.asm zeroes .bss"]
    F --> G["kernel_main: one polling loop"]
```

Data segments are reloaded with selector `0x10` and the stack starts at `0x90000`. The GDT is flat and ring 0: null, code (`0x08`) and data (`0x10`). Boot errors print a message through the BIOS and halt. Full walkthrough: [docs/boot-process.md](docs/boot-process.md).

## Memory map

<p align="center"><img src="assets/readme/memory-map.svg" width="640" alt="Memory map: BIOS data, stage 1 at 0x7C00, stage 2 at 0x7E00, kernel at 0x10000, stack below 0x90000, VGA at 0xB8000"></p>

The linker rejects a kernel whose `.bss` passes `0x80000`, leaving 64 KiB for the stack. See [docs/memory-layout.md](docs/memory-layout.md).

## Kernel anatomy

```text
kernel.cpp          screens and rendering
├── game/snake.cpp  rules, no hardware access
└── drivers/        VGA, keyboard, PIT
```

| Subsystem | How it works |
|:--|:--|
| **VGA** | Writes character and attribute words to `0xB8000` with bounds checks |
| **Keyboard** | Polls ports `0x64` and `0x60`; decodes scancode set 1, including E0 arrows; ignores releases |
| **Timer** | PIT channel 0 at about 100 Hz; the loop latches the counter and counts each reload |
| **Snake** | Fixed ring buffer plus occupancy map; food lands on a random free cell; two turns queue, reversals are rejected |

The kernel is freestanding and uses no interrupts. See [docs/architecture.md](docs/architecture.md).

## Build and run

Host tests need only `g++`:

```sh
git clone https://github.com/blacfangs/baremetal-snake.git
cd baremetal-snake
make test-host
```

For the bootable image you need the packages and cross-compiler below. The host `gcc` is **not** a substitute.

<details>
<summary><b>1. Packages (Debian or Ubuntu)</b></summary>

```sh
sudo apt update
sudo apt install build-essential bison flex libgmp-dev libmpc-dev libmpfr-dev \
     texinfo wget nasm qemu-system-x86 gdb python3
```

`qemu-system-x86` provides `qemu-system-i386`.
</details>

<details>
<summary><b>2. The i686-elf cross-compiler (takes a while)</b></summary>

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

Add `export PATH="$HOME/opt/cross/bin:$PATH"` to `~/.profile`. These install steps have not been tested yet.
</details>

| Command | Effect |
|:--|:--|
| `make` or `make image` | Build `build/baresnake.img` |
| `make run` | Boot it in QEMU |
| `make test` | Host tests, image checks, headless QEMU boot test |
| `make test-host` | Host tests only |
| `make debug` | QEMU paused with a GDB stub |
| `make clean` | Delete `build/` |

Manual run: `qemu-system-i386 -drive format=raw,file=build/baresnake.img`

## Controls

| Key | Action |
|:--|:--|
| <kbd>↑</kbd> <kbd>↓</kbd> <kbd>←</kbd> <kbd>→</kbd> or <kbd>W</kbd> <kbd>A</kbd> <kbd>S</kbd> <kbd>D</kbd> | Start and steer |
| <kbd>Enter</kbd> <kbd>Space</kbd> | Start from the title screen |
| <kbd>R</kbd> <kbd>Enter</kbd> <kbd>Space</kbd> | Restart after game over |
| <kbd>Enter</kbd> <kbd>R</kbd> <kbd>Space</kbd> | Return from the kernel screen |
| <kbd>Esc</kbd> | Quit to the kernel screen |

## Debugging

Run `make debug`, then in another terminal:

```sh
gdb build/kernel.elf -ex 'target remote :1234' -ex 'break kernel_main' -ex continue
```

The kernel prints markers (`KERNEL`, `TITLE`, `PLAY`, …) to QEMU's debug console. GDB's disassembly of 16-bit boot code is unreliable, so use `objdump -D -b binary -mi8086` on the stage binaries.

## Known limitations

- Legacy BIOS with INT 13h extensions only: no UEFI and no CHS fallback, so it will not boot as a floppy.
- No IDT: a CPU exception triple-faults and reboots the machine.
- The polled timer loses ticks if the loop stalls for over 10 ms; the game briefly slows.
- The keyboard must deliver set 1 codes (PS/2 or BIOS USB emulation).
- The random generator (xorshift32, seeded from the timestamp counter) is predictable, has slight modulo bias and needs `rdtsc`.
- Quit does not power off the machine.
- The linker may warn about an RWX segment, which is expected for a flat kernel image.

---

<sub>Released under the <a href="LICENSE">MIT licence</a>.</sub>
