
OUTPUT_FORMAT(elf64-x86-64)

ENTRY(kernelMain)

/* Define the program headers so the bootloader gives us the right MMU permissions */
PHDRS
{
    limineRequests PT_LOAD FLAGS((1 << 1) | (1 << 2));
    text PT_LOAD FLAGS((1 << 0) | (1 << 2));
    rodata PT_LOAD FLAGS((1 << 2));
    data PT_LOAD FLAGS((1 << 1) | (1 << 2));
}

SECTIONS
{
    . = 0xffffffff80000000;

    K_MEMORY_START_PTR = .;

    /* Define a section containing Limine requests and assign it to its own PHDR */
    .limineRequests : {
        KEEP(*(.limineRequestsStart))
        KEEP(*(.limineRequests))
        KEEP(*(.limineRequestsEnd))
    } :limineRequests

    /* Move to the next memory page */
    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .text : {
        *(.text .text.*)
    } :text

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .rodata : {
        *(.rodata .rodata.*)
    } :rodata

    /* Add a .note.gnu.build-id output section in case a build ID flag is added to the linker command */
    .note.gnu.build-id : {
        *(.note.gnu.build-id)
    } :rodata

    . = ALIGN(CONSTANT(MAXPAGESIZE));

    .data : {
        *(.data .data.*)
    } :data

    .bss : {
        *(.bss .bss.*)
        *(COMMON)
    } :data

    K_MEMORY_END_PTR = .;

    /* Discard .note.* and .eh_frame* since they may cause issues on some hosts */
    /* and the GOT, which is useless but some linkers create */
    /DISCARD/ : {
        *(.eh_frame*)
        *(.note .note.*)
        *(.got .got.*)
    }
}