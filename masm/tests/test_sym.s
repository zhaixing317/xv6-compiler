.text
.globl ext_func
.globl main
main:
    beq a0, a1, local_fwd
    jal ra, ext_func
    jal zero, done
local_fwd:
    add x0, x31, t0
    lw a0, -16(sp)
    addi a1, a2, 0x7ff
done:
    ecall
