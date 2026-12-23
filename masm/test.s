.text
.globl main
main:
    jal  zero, done         # 前向引用：done 还没定义
    add  a0, a1, a2
    sub  t0, t1, t2
    and  s0, s1, s2
    or   a3, a4, a5
    slli a0, a1, 2
    addi a0, zero, 1
    lw   a0, 8(sp)
    sw   a0, 8(sp)
    beq  a0, a1, 16
    lui  a0, 0x12345
    jal  ra, 16
    mul  a0, a1, a2
done:
    jalr zero, 0(ra)
