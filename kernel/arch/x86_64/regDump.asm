
CPU X64
DEFAULT REL


SECTION .text


%include "include/utils.inc"
EXTERN __dumpRegisters


GLOBAL dumpRegisters
dumpRegisters:
    pushfq
    pushall
    cld

    mov rdi, rsp ; First argument
    call __dumpRegisters

    popall
    popfq

    ret
