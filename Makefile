CROSS    ?= i686-elf-
CXX      := $(CROSS)g++
LD       := $(CROSS)ld
OBJCOPY  := $(CROSS)objcopy
NASM     ?= nasm
QEMU     ?= qemu-system-i386
HOSTCXX  ?= g++
PYTHON   ?= python3

BUILD    := build
IMAGE    := $(BUILD)/baresnake.img
LAYOUT   := boot/layout.inc
layout    = $(shell awk '$$2=="$(1)" {print $$3}' $(LAYOUT))
STAGE2_LBA := $(call layout,STAGE2_LBA)
KERNEL_LBA := $(call layout,KERNEL_LBA)
KERNEL_MAX := $(call layout,KERNEL_MAX_SECTORS)

CXXFLAGS := -std=c++17 -O2 -g -Wall -Wextra -ffreestanding -fno-exceptions -fno-rtti \
            -fno-stack-protector -fno-pic -fno-pie -fno-asynchronous-unwind-tables \
            -fno-threadsafe-statics -fno-tree-loop-distribute-patterns \
            -mgeneral-regs-only -march=i686 -Iinclude -Ikernel -MMD -MP

SOURCES  := kernel/kernel.cpp kernel/drivers/vga.cpp kernel/drivers/keyboard.cpp \
            kernel/drivers/scancode.cpp kernel/drivers/timer.cpp \
            kernel/game/snake.cpp kernel/lib/random.cpp kernel/lib/memory.cpp
OBJECTS  := $(BUILD)/kernel/entry.o $(SOURCES:%.cpp=$(BUILD)/%.o)

.PHONY: all image clean run debug test test-host check-tools
all: image
image: $(IMAGE)

check-tools:
	@for t in $(NASM) $(CXX) $(LD) $(OBJCOPY); do \
	  command -v $$t >/dev/null || { echo "missing tool: $$t (see README)"; exit 1; }; done
	@$(CXX) -dumpmachine | grep -qx i686-elf || { echo "$(CXX) is not an i686-elf compiler"; exit 1; }

$(BUILD)/%.o: %.cpp | check-tools
	@mkdir -p $(@D)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(BUILD)/kernel/entry.o: kernel/entry.asm | check-tools
	@mkdir -p $(@D)
	$(NASM) -f elf32 $< -o $@

$(BUILD)/kernel.elf: $(OBJECTS) kernel/linker.ld
	$(LD) -T kernel/linker.ld -o $@ $(OBJECTS)

$(BUILD)/kernel.bin: $(BUILD)/kernel.elf
	$(OBJCOPY) -O binary $< $@

$(BUILD)/stage1.bin: boot/stage1.asm boot/disk.asm $(LAYOUT) | check-tools
	@mkdir -p $(@D)
	$(NASM) -f bin $< -o $@

$(BUILD)/stage2.bin: boot/stage2.asm boot/disk.asm boot/gdt.asm $(LAYOUT) $(BUILD)/kernel.bin
	@size=$$(wc -c < $(BUILD)/kernel.bin); sectors=$$(( (size + 511) / 512 )); \
	if [ $$sectors -gt $(KERNEL_MAX) ]; then \
	  echo "kernel needs $$sectors sectors, limit is $(KERNEL_MAX)"; exit 1; fi; \
	echo "kernel: $$size bytes, $$sectors sectors"; \
	$(NASM) -f bin -DKERNEL_SECTORS=$$sectors $< -o $@

$(IMAGE): $(BUILD)/stage1.bin $(BUILD)/stage2.bin $(BUILD)/kernel.bin
	rm -f $@
	truncate -s 1M $@
	dd if=$(BUILD)/stage1.bin of=$@ conv=notrunc status=none
	dd if=$(BUILD)/stage2.bin of=$@ bs=512 seek=$(STAGE2_LBA) conv=notrunc status=none
	dd if=$(BUILD)/kernel.bin of=$@ bs=512 seek=$(KERNEL_LBA) conv=notrunc status=none

run: $(IMAGE)
	$(QEMU) -drive format=raw,file=$(IMAGE)

# Waits for: gdb build/kernel.elf -ex 'target remote :1234'
debug: $(IMAGE)
	$(QEMU) -drive format=raw,file=$(IMAGE) -s -S -debugcon stdio

test-host:
	@mkdir -p $(BUILD)/host
	$(HOSTCXX) -std=c++17 -Wall -Wextra -Iinclude -Ikernel tests/test_logic.cpp \
	  kernel/game/snake.cpp kernel/lib/random.cpp kernel/drivers/scancode.cpp -o $(BUILD)/host/logic
	$(BUILD)/host/logic
	$(HOSTCXX) -std=c++17 -Wall -Wextra -Itests/fake -Iinclude -Ikernel tests/sim.cpp \
	  $(filter-out %/memory.cpp,$(SOURCES)) -o $(BUILD)/host/sim
	$(BUILD)/host/sim

test: test-host $(IMAGE)
	$(PYTHON) scripts/check_image.py $(BUILD)
	$(PYTHON) scripts/smoke.py $(QEMU) $(IMAGE)

clean:
	rm -rf $(BUILD)

-include $(OBJECTS:.o=.d)
