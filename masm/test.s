    .text
    .globl main
main:
    jal  zero, done         # 前向引用：done 还没定义
    addi a0, zero, 1
done:
    jalr zero, 0(ra)
