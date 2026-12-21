
OUTPUT_FORMAT(elf64-x86-64)

ENTRY(kernelMain)

/* Define the program headers so the bootloader gives us the right MMU permissions */
PHDRS
{
    limine_requests PT_LOAD FLAGS((1 << 1) | (1 << 2));
    text PT_LOAD FLAGS((1 << 0) | (1 << 2));
    rodata PT_LOAD FLAGS((1 << 2));
    data PT_LOAD FLAGS((1 << 1) | (1 << 2));
}

SECTIONS
{
    . = 0xffffffff80000000;

    K_MEMORY_START_PTR = .;

    /* Define a section containing Limine requests with its own PHDR */
    .limine_requests : {
        KEEP(*(.limine_requests_start))
        KEEP(*(.limine_requests))
        KEEP(*(.limine_requests_end))
    } :limine_requests

    /* Move to the next memory page */
    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .text : {
        *(.text .text.*)
    } :text

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .rodata : {
        *(.rodata .rodata.*)
    } :rodata

    /* Add a .note.gnu.build-id output section in case a build ID flag */
    /* is added to the linker command */
    .note.gnu.build-id : {
        *(.note.gnu.build-id)
    } :rodata

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    /* The Global Offset Table(basically a table with addresses of */
    /* global variables/functions) */
    .got : {
        *(.got)
    } :data

    .got.plt : {
        *(.got.plt)
    } :data

    .data : {
        *(.data .data.*)
    } :data

    .bss : {
        *(.bss .bss.*)
        *(COMMON)
    } :data

    K_MEMORY_END_PTR = .;

    /* Discard .note.* and .eh_frame* since they may cause issues on some hosts */
    /DISCARD/ : {
        *(.eh_frame*)
        *(.note .note.*)
    }
}