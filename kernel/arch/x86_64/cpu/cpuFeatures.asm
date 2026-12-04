
CPU X64
DEFAULT REL

SECTION .text

; Checking for cpuid avaiability may be useless in a Long Mode capable processor, but for now I'll still check
; https://osdev.wiki/wiki/CPUID
GLOBAL cpuidDetectSupport
cpuidDetectSupport:
    pushfq
    pushfq
    xor qword [rsp], 1 << 21
    popfq
    pushfq

    ; Now rax holds modified RFLAGS
    pop rax
    xor rax, [rsp]
    popfq
    and rax, 1 << 21

    ret


; See Intel manual volume 3A chapter 12.6
; We should expect at least SSE2
GLOBAL sseInit
sseInit:
    mov eax, 1
    cpuid

    ; SSE1 and SSE2(legacy SSE). See https://osdev.wiki/wiki/SSE
    test edx, 1 << 25
    jz .noSse
    test edx, 1 << 26
    jz .noSse
    test edx, 1 << 24 ; FXSR bit
    jz .noSse
    test edx, 1 << 19 ; CLFSH bit
    jz .noSse

    mov rax, cr0
    and ax, 0xFFFB ; Clear CR0.EM
    or ax, 2 ; Set CR0.MP
    mov cr0, rax

    mov rax, cr4
    or ax, 3 << 9 ; Set CR4.OSFXSR, CR4.OSXMMEXCPT
    mov cr4, rax

    ; TODO: Now MXCSR should be changed

    ; Check for XSAVE feature set support
    test ecx, 1 << 26
    jz .noXsave

    mov rax, cr4
    or rax, 1 << 18 ; Set CR4.OSXSAVE
    mov cr4, rax

    jmp .end

    .noSse:

    .noAvx:

    .noXsave:

    .end:
        ret