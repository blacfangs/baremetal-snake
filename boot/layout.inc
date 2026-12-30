; Shared boot layout. Keep in step with kernel/linker.ld and docs/memory-layout.md.
%define STAGE1_ADDR        0x7C00
%define STAGE2_ADDR        0x7E00
%define STAGE2_LBA         1
%define STAGE2_SECTORS     4
%define STAGE2_MAGIC       0x5332
%define KERNEL_LBA         5
%define KERNEL_MAX_SECTORS 64
%define KERNEL_SEGMENT     0x1000
%define KERNEL_ADDR        0x10000
%define PM_STACK_TOP       0x90000
%define CODE_SEL           0x08
%define DATA_SEL           0x10
