; Real-mode helpers shared by both stages.

; disk_read: DS:SI = disk address packet, DL = drive. CF set on failure.
; The BIOS may overwrite the packet's sector count, so it is saved per attempt.
disk_read:
    mov di, 3
.attempt:
    push word [si + 2]
    mov ah, 0x42
    int 0x13
    pop word [si + 2]
    jnc .done
    xor ah, ah              ; reset the disk system, then retry
    int 0x13
    dec di
    jnz .attempt
    stc
.done:
    ret

; print: DS:SI = zero-terminated string, written with the BIOS teletype call.
print:
    lodsb
    test al, al
    jz .done
    mov ah, 0x0E
    mov bx, 0x0007
    int 0x10
    jmp print
.done:
    ret
