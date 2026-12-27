/* linker.ld — firmware memory layout inside the 32 KiB system memory.
 * 0x0000-0x5FFF: text + rodata + data + bss (weights live in .rodata)
 * 0x5F00-0x5FFF: stack (grows down from 0x6000)
 * 0x6000-0x6FFF: input batch buffer (4 x 784 bytes), testbench filled
 * 0x7000-0x7FEF: firmware output buffer
 * 0x7FF0-0x7FFF: testbench magic / control words
 */
OUTPUT_ARCH(riscv)
ENTRY(_start)

MEMORY
{
    RAM (rwx) : ORIGIN = 0x00000000, LENGTH = 0x6000
}

PHDRS
{
    text PT_LOAD FLAGS(5); /* R-X */
    data PT_LOAD FLAGS(6); /* RW- */
}

SECTIONS
{
    .text : {
        *(.text.init)
        *(.text .text.*)
    } > RAM :text

    .rodata : ALIGN(4) {
        *(.rodata .rodata.*)
        *(.srodata .srodata.*)
    } > RAM :text

    .data : ALIGN(4) {
        __global_pointer$ = . + 0x800;
        *(.data .data.*)
        *(.sdata .sdata.*)
    } > RAM :data

    .bss : ALIGN(4) {
        __bss_start = .;
        *(.bss .bss.*)
        *(.sbss .sbss.*)
        *(COMMON)
        __bss_end = .;
    } > RAM :data

    __stack_top = ORIGIN(RAM) + LENGTH(RAM) - 0x10;
    ASSERT(. <= 0x5F00, "firmware text+data exceeds stack region")
}
