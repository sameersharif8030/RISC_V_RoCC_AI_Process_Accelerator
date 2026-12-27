# start.S — minimal RV32IM/Zicsr bare-metal startup.
# Sets stack pointer, clears .bss, calls main, then exits via magic address.
    .section .text.init
    .globl _start
_start:
    .option push
    .option norelax
    la gp, __global_pointer$
    .option pop
    la sp, __stack_top
    # Zero .bss
    la t0, __bss_start
    la t1, __bss_end
    beq t0, t1, 2f
1:
    sw zero, 0(t0)
    addi t0, t0, 4
    bltu t0, t1, 1b
2:
    # Call main
    call main
    # main returns status in a0; store to magic and park
    li t2, 0x7FF0
    li t3, 0xD0E0BEEF
    sw t3, 0(t2)
    li t4, 0x7000
    sw t3, 0(t4)
    sw a0, 4(t4)
3:
    j 3b
    .size _start, .-_start
