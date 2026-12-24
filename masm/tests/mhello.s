.text
.globl _start
_start:
addi sp, sp, -64
addi t0, zero, 72
sb t0, 0(sp)
addi t0, zero, 101
sb t0, 1(sp)
addi t0, zero, 108
sb t0, 2(sp)
addi t0, zero, 108
sb t0, 3(sp)
addi t0, zero, 111
sb t0, 4(sp)
addi t0, zero, 32
sb t0, 5(sp)
addi t0, zero, 102
sb t0, 6(sp)
addi t0, zero, 114
sb t0, 7(sp)
addi t0, zero, 111
sb t0, 8(sp)
addi t0, zero, 109
sb t0, 9(sp)
addi t0, zero, 32
sb t0, 10(sp)
addi t0, zero, 109
sb t0, 11(sp)
addi t0, zero, 97
sb t0, 12(sp)
addi t0, zero, 115
sb t0, 13(sp)
addi t0, zero, 109
sb t0, 14(sp)
addi t0, zero, 33
sb t0, 15(sp)
addi t0, zero, 10
sb t0, 16(sp)
addi t1, zero, 6
addi t2, zero, 3
add t2, t2, t2
beq t1, t2, branch_ok
addi t0, zero, 66
sb t0, 0(sp)
addi t0, zero, 82
sb t0, 1(sp)
addi t0, zero, 65
sb t0, 2(sp)
addi t0, zero, 78
sb t0, 3(sp)
addi t0, zero, 67
sb t0, 4(sp)
addi t0, zero, 72
sb t0, 5(sp)
addi t0, zero, 95
sb t0, 6(sp)
addi t0, zero, 70
sb t0, 7(sp)
addi t0, zero, 65
sb t0, 8(sp)
addi t0, zero, 73
sb t0, 9(sp)
addi t0, zero, 76
sb t0, 10(sp)
addi t0, zero, 33
sb t0, 11(sp)
addi t0, zero, 10
sb t0, 12(sp)
addi a0, zero, 1
addi a1, sp, 0
addi a2, zero, 13
addi a7, zero, 16
ecall
addi a0, zero, 1
jal zero, do_exit
branch_ok:
addi a0, zero, 1
addi a1, sp, 0
addi a2, zero, 17
addi a7, zero, 16
ecall
addi a0, zero, 0
do_exit:
addi a7, zero, 2
ecall
