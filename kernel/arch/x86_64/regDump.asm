
CPU X64
DEFAULT REL


SECTION .text


%include "include/utils.inc"
EXTERN __dumpRegisters


GLOBAL dumpRegisters
dumpRegisters:
    pushall
    cld

    mov rdi, rsp ; First argument
    sub rsp, 8
    call __dumpRegisters
    add rsp, 8

    popall

    ret
