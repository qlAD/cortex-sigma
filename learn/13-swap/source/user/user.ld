OUTPUT_ARCH(riscv)
ENTRY(_user_start)

SECTIONS {
    . = 0x20000000;

    .text : {
        KEEP(*(.text.user))
        *(.rodata .rodata.*)
    }

    ASSERT(ADDR(.text) == _user_start, "user entry must start the image")
    ASSERT(SIZEOF(.text) <= 4096, "user image exceeds one page")
}