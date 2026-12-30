; First bytes of the kernel image (linked at 0x10000).
bits 32
section .text.entry
global _start
extern kernel_main
extern __bss_start
extern __bss_end

_start:
    cld
    mov edi, __bss_start        ; .bss is not stored on disk: zero it
    mov ecx, __bss_end
    sub ecx, edi
    xor eax, eax
    rep stosb
    call kernel_main
.halt:
    cli
    hlt
    jmp .halt
