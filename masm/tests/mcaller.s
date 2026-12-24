.text
.globl triple_add
.globl _start
_start:
addi sp, sp, -32
addi t4, zero, 79
sb t4, 0(sp)
addi t4, zero, 75
sb t4, 1(sp)
addi t4, zero, 58
sb t4, 2(sp)
addi a0, zero, 7
jal ra, triple_add
addi t0, zero, 10
div t1, a0, t0
rem t2, a0, t0
addi t1, t1, 48
addi t2, t2, 48
sb t1, 3(sp)
sb t2, 4(sp)
addi t0, zero, 10
sb t0, 5(sp)
addi t3, zero, 21
beq a0, t3, val_ok
addi t4, zero, 66
sb t4, 0(sp)
addi t4, zero, 65
sb t4, 1(sp)
addi t4, zero, 68
sb t4, 2(sp)
addi t4, zero, 33
sb t4, 3(sp)
addi a0, zero, 1
addi a1, sp, 0
addi a2, zero, 5
addi a7, zero, 16
ecall
addi a0, zero, 1
jal zero, do_exit
val_ok:
addi a0, zero, 1
addi a1, sp, 0
addi a2, zero, 6
addi a7, zero, 16
ecall
addi a0, zero, 0
do_exit:
addi a7, zero, 2
ecall
