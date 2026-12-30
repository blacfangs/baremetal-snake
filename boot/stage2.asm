; BareSnake stage 2: load kernel, enable A20, enter protected mode.
; KERNEL_SECTORS is supplied by the Makefile (nasm -DKERNEL_SECTORS=n).
%include "boot/layout.inc"
%ifndef KERNEL_SECTORS
%error "KERNEL_SECTORS is not defined"
%endif
bits 16
org STAGE2_ADDR

    dw STAGE2_MAGIC
entry:
    mov [boot_drive], dl
    mov ax, 0x0003              ; 80x25 colour text mode
    int 0x10

    mov si, dap
    mov dl, [boot_drive]
    call disk_read
    jc disk_failed

    call enable_a20
    jc a20_failed

    cli
    lgdt [gdt_descriptor]
    mov eax, cr0
    or eax, 1
    mov cr0, eax
    jmp CODE_SEL:protected_mode

disk_failed:
    mov si, msg_disk
    jmp fail
a20_failed:
    mov si, msg_a20
fail:
    call print
halt:
    cli
    hlt
    jmp halt

; CF clear once A20 is on. Tries nothing, then BIOS, port 0x92, keyboard controller.
enable_a20:
    call a20_check
    jnc .done
    mov ax, 0x2401
    int 0x15
    call a20_check
    jnc .done
    in al, 0x92
    or al, 0x02
    and al, 0xFE                ; bit 0 would reset the machine
    out 0x92, al
    call a20_check
    jnc .done
    call kbc_wait
    mov al, 0xD1                ; write controller output port
    out 0x64, al
    call kbc_wait
    mov al, 0xDF
    out 0x60, al
    call kbc_wait
    call a20_check
.done:
    ret

kbc_wait:
    mov cx, 0xFFFF
.poll:
    in al, 0x64
    test al, 0x02
    jz .done
    loop .poll
.done:
    ret

; With A20 off, FFFF:0510 aliases 0000:0500.
a20_check:
    push ds
    push es
    cli
    xor ax, ax
    mov ds, ax
    not ax
    mov es, ax
    mov al, [0x0500]
    mov ah, [es:0x0510]
    mov byte [0x0500], 0x00
    mov byte [es:0x0510], 0xFF
    mov bl, [0x0500]
    mov [es:0x0510], ah
    mov [0x0500], al
    sti
    pop es
    pop ds
    cmp bl, 0xFF
    je .off
    clc
    ret
.off:
    stc
    ret

bits 32
protected_mode:
    mov ax, DATA_SEL
    mov ds, ax
    mov es, ax
    mov fs, ax
    mov gs, ax
    mov ss, ax
    mov esp, PM_STACK_TOP
    mov eax, KERNEL_ADDR
    jmp eax
bits 16

%include "boot/disk.asm"
%include "boot/gdt.asm"

boot_drive: db 0
msg_disk:   db "Kernel disk error", 0
msg_a20:    db "A20 enable failed", 0

align 4
dap:
    db 16, 0
    dw KERNEL_SECTORS
    dw 0x0000, KERNEL_SEGMENT
    dd KERNEL_LBA, 0

times STAGE2_SECTORS * 512 - ($ - $$) db 0
