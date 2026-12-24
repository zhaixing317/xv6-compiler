.text
.globl triple_add
triple_add:
addi t0, zero, 0
addi t1, zero, 0
addi t2, zero, 3
loop_top:
add t0, t0, a0
addi t1, t1, 1
bne t1, t2, loop_top
addi a0, t0, 0
jalr zero, 0(ra)
