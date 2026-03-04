/* 
 * MyCoolOS Nihai Linker Script (Limine v10 - FORCE ALIGN)
 */
OUTPUT_FORMAT(elf64-x86-64)
ENTRY(kmain)

PHDRS
{
    limine_requests PT_LOAD FLAGS(6); /* RW */
    text            PT_LOAD FLAGS(5); /* RX */
    rodata          PT_LOAD FLAGS(4); /* R  */
    data            PT_LOAD FLAGS(6); /* RW */
}

SECTIONS
{
    . = 0xffffffff80000000;

    .limine_requests : ALIGN(0x1000) {
        __requests_start = .;
        KEEP(*(.limine_requests_start))
        KEEP(*(.limine_requests))
        KEEP(*(.limine_requests_end))
        . = ALIGN(0x1000); /* Segmenti tam 4KB'a tamamla */
    } :limine_requests

    . = 0xffffffff80001000;
    .text : ALIGN(0x1000) {
        *(.text .text.*)
        . = ALIGN(0x1000);
    } :text

    . = 0xffffffff80002000;
    .rodata : ALIGN(0x1000) {
        *(.rodata .rodata.*)
        BYTE(0) /* Boş kalmasın, offset bozulmasın */
        . = ALIGN(0x1000);
    } :rodata

    . = 0xffffffff80003000;
    .data : ALIGN(0x1000) {
        *(.data .data.*)
        . = ALIGN(0x1000);
    } :data

    .bss : ALIGN(0x1000) {
        *(.bss .bss.*)
        *(COMMON)
        BYTE(0) /* Boş kalmasın */
        . = ALIGN(0x1000);
    } :data

    /DISCARD/ : {
        *(.note .note.*)
        *(.eh_frame*)
        *(.comment)
    }
}
