OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    ram (rwx) : ORIGIN = 0x80000000, LENGTH = 128M
}

SECTIONS
{
    . = ORIGIN(ram);

    .text : ALIGN(4) {
        *(.text.init)
        *(.text .text.*)
        *(.rodata .rodata.*)
    } > ram

    .data : ALIGN(8) {
        *(.data .data.*)
    } > ram

    .bss : ALIGN(8) {
        *(.bss .bss.*)
        *(COMMON)
    } > ram

    . = ALIGN(16);
    . += 0x4000;
    _stack_top = .;
}

