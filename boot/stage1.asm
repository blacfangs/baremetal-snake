; BareSnake stage 1: the 512-byte BIOS boot sector. Loads stage 2.
%include "boot/layout.inc"
bits 16
org STAGE1_ADDR

start:
    jmp 0x0000:canonical        ; some BIOSes enter at 07C0:0000
canonical:
    cli
    xor ax, ax
    mov ds, ax
    mov es, ax
    mov ss, ax
    mov sp, STAGE1_ADDR
    sti
    cld
    mov [boot_drive], dl

    mov ah, 0x41                ; INT 13h extensions present?
    mov bx, 0x55AA
    int 0x13
    jc no_extensions
    cmp bx, 0xAA55
    jne no_extensions
    test cx, 1
    jz no_extensions

    mov si, dap
    mov dl, [boot_drive]
    call disk_read
    jc disk_failed
    cmp word [STAGE2_ADDR], STAGE2_MAGIC
    jne bad_stage2
    mov dl, [boot_drive]
    jmp 0x0000:STAGE2_ADDR + 2

no_extensions:
    mov si, msg_ext
    jmp fail
disk_failed:
    mov si, msg_disk
    jmp fail
bad_stage2:
    mov si, msg_bad
fail:
    call print
halt:
    cli
    hlt
    jmp halt

%include "boot/disk.asm"

boot_drive: db 0
msg_ext:    db "No INT13h extensions", 0
msg_disk:   db "Stage 1 disk error", 0
msg_bad:    db "Bad stage 2", 0

align 4
dap:
    db 16, 0
    dw STAGE2_SECTORS
    dw STAGE2_ADDR, 0x0000      ; offset, segment
    dd STAGE2_LBA, 0

times 510 - ($ - $$) db 0
dw 0xAA55
