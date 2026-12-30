#!/usr/bin/env python3
"""Boots the image in headless QEMU, presses keys, and watches debugcon."""
import shutil, subprocess, sys, tempfile, time
from pathlib import Path

qemu, image = sys.argv[1], sys.argv[2]
if not shutil.which(qemu):
    sys.exit("smoke test NOT run: " + qemu + " is not installed")

with tempfile.TemporaryDirectory() as tmp:
    log = Path(tmp) / "debug.log"
    vm = subprocess.Popen(
        [qemu, "-drive", "format=raw,file=" + image, "-display", "none",
         "-monitor", "stdio", "-debugcon", "file:" + str(log), "-no-reboot"],
        stdin=subprocess.PIPE, stdout=subprocess.DEVNULL, text=True)

    def expect(mark, count=1):
        end = time.time() + 30
        while time.time() < end:
            seen = log.read_text().split() if log.exists() else []
            if seen.count(mark) >= count:
                return
            if vm.poll() is not None:
                break
            time.sleep(0.05)
        sys.exit("smoke test failed waiting for %s; saw %s" % (mark, seen))

    def key(name):
        vm.stdin.write("sendkey %s\n" % name)
        vm.stdin.flush()

    try:
        expect("KERNEL"); expect("TITLE")
        key("up");  expect("PLAY")
        expect("GAMEOVER")          # moves unaided into the top wall
        key("r");   expect("PLAY", 2)
        key("esc"); expect("SHELL")
        key("ret"); expect("PLAY", 3)
        print("QEMU smoke test passed")
    finally:
        vm.kill()
