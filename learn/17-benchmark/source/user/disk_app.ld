OUTPUT_ARCH(riscv)
ENTRY(_disk_start)

PHDRS {
    text PT_LOAD FLAGS(5);
    data PT_LOAD FLAGS(6);
}

SECTIONS {
    . = 0x20000000;
    .text : { *(.text.app) *(.rodata.app) } :text

    . = 0x20004000;
    .data : { *(.data.app) } :data
    .bss (NOLOAD) : { *(.bss.app) } :data
    /DISCARD/ : { *(.riscv.attributes) }

    ASSERT(SIZEOF(.text) <= 4096, "disk app code exceeds a page")
    ASSERT(ADDR(.bss) + SIZEOF(.bss) <= 0x20005000, "disk app data exceeds a page")
}
