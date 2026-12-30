#!/usr/bin/env python3
"""Checks the disk image against boot/layout.inc."""
import re, struct, sys
from pathlib import Path

build = Path(sys.argv[1])
layout = {k: int(v, 0) for k, v in re.findall(
    r"%define\s+(\w+)\s+(0x[0-9A-Fa-f]+|\d+)", Path("boot/layout.inc").read_text())}
image = (build / "baresnake.img").read_bytes()
stage1, stage2, kernel = ((build / n).read_bytes()
                          for n in ("stage1.bin", "stage2.bin", "kernel.bin"))
entry = struct.unpack_from("<I", (build / "kernel.elf").read_bytes(), 24)[0]

def check(ok, what):
    if not ok:
        sys.exit("image check failed: " + what)

def at(lba, data):
    return image[lba * 512:lba * 512 + len(data)] == data

check(len(stage1) == 512 and stage1[510:] == b"\x55\xaa", "boot sector")
check(len(stage2) == layout["STAGE2_SECTORS"] * 512, "stage 2 size")
check(struct.unpack_from("<H", stage2)[0] == layout["STAGE2_MAGIC"], "stage 2 magic")
check(len(kernel) <= layout["KERNEL_MAX_SECTORS"] * 512, "kernel too large")
check(at(0, stage1) and at(layout["STAGE2_LBA"], stage2) and at(layout["KERNEL_LBA"], kernel),
      "disk placement")
check(entry == layout["KERNEL_ADDR"] == layout["KERNEL_SEGMENT"] * 16, "load address")
print("image checks passed")
