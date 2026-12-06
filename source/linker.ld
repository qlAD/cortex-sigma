OUTPUT_ARCH(riscv)
ENTRY(_start)

PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0x80000000;

    .text : {
        KEEP(*(.text.boot))
        *(.text .text.*)
    } :text

    .rodata : {
        *(.rodata .rodata.* .srodata .srodata.*)
    } :text

    . = ALIGN(0x1000);
    __kernel_rw_start = .;

    .data : {
        *(.data .data.* .sdata .sdata.*)
    } :data

    .bss ALIGN(8) (NOLOAD) : {
        __bss_start = .;
        *(.bss .bss.* .sbss .sbss.*)
        *(COMMON)
        . = ALIGN(8);
        __bss_end = .;
    } :data

    .stack ALIGN(16) (NOLOAD) : {
        __boot_stack_base = .;
        . += 3 * 4096;
        __stack_top = .;
    } :data

    __kernel_end = ALIGN(0x1000);
}