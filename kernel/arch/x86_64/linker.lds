
OUTPUT_ARCH(i386:x86-64)
OUTPUT_FORMAT(elf64-x86-64)

ENTRY(kernelMain)

/* Define the program headers so the bootloader gives us the right MMU permissions */
PHDRS
{
    limine_requests PT_LOAD FLAGS((1 << 2) | (1 << 1));
    text PT_LOAD FLAGS((1 << 2) | (1 << 0));
    rodata PT_LOAD FLAGS((1 << 2));
    data PT_LOAD FLAGS((1 << 2) | (1 << 1));
}

SECTIONS
{
    . = 0xffffffff80000000;

    K_MEMORY_START = .;

    .limine_requests : {
        K_LIMINE_REQUESTS_START = .;

        KEEP(*(.limine_requests_start))
        KEEP(*(.limine_requests))
        KEEP(*(.limine_requests_end))

        K_LIMINE_REQUESTS_END = .;
    } :limine_requests

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .text : {
        K_TEXT_START = .;

        *(.text .text.*)

        K_TEXT_END = .;
    } :text

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .rodata : {
        K_RODATA_START = .;

        *(.rodata .rodata.*)

        K_RODATA_END = .;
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
        K_DATA_START = .;

        *(.data .data.*)

        K_DATA_END = .;
    } :data

    .bss : {
        *(.bss .bss.*)
        *(COMMON)
    } :data

    /* Discard .note.* and .eh_frame* since they may cause issues on some hosts */
    /DISCARD/ : {
        *(.eh_frame*)
        *(.note .note.*)
    }

    K_MEMORY_END = .;
}