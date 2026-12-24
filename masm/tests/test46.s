# test46.s —— 规格 46 条指令全覆盖正例（全部用立即数/数值偏移，确保 pass3 当场编码 46 条）
# 验证命令：make 后用 ./masm test46.s，输出应与 GNU as(riscv64) 逐条一致（本机测试脚本按 RISC-V 位域独立计算核对）
.text
.globl main
main:
    # R 型算术 10 条（opcode=0x33）
    add  a0, a1, a2
    sub  t0, t1, t2
    sll  a3, a4, a5
    slt  s0, s1, s2
    sltu s3, s4, s5
    xor  t3, t4, t5
    srl  a6, a7, s0
    sra  s6, s7, s8
    or   ra, sp, gp
    and  tp, a0, t6

    # I 型算术 6 条 + 移位 3 条（opcode=0x13）
    addi a0, a1, -1
    slti a2, a3, 2047
    sltiu a4, a5, 16
    xori a6, a7, -2048
    ori  s1, s2, 0x55
    andi s3, s4, -16
    slli a0, a1, 63
    srli a2, a3, 32
    srai a4, a5, 40

    # 加载 7 条（opcode=0x03）
    lb   t0, 0(sp)
    lh   t1, -2(sp)
    lw   t2, 4(sp)
    ld   a0, 8(sp)
    lbu  a3, 1(gp)
    lhu  a4, 3(gp)
    lwu  a5, 16(sp)

    # 存储 4 条（opcode=0x23）
    sb   t3, -1(sp)
    sh   t4, 2(sp)
    sw   t5, 4(sp)
    sd   a0, 8(sp)

    # 分支 6 条（opcode=0x63，数值字节偏移需 2 字节对齐）
    beq  a0, a1, 16
    bne  a0, a1, -8
    blt  t0, t1, 2046
    bge  t2, t3, -2048
    bltu s0, s1, 12
    bgeu s2, s3, -14

    # 跳转 2 条：jal J 型（label 留层6，这里测数值偏移）+ jalr I 型
    jal  ra, 16
    jalr zero, 0(ra)

    # U 型 2 条
    lui   a0, 0x12345
    auipc a1, 0x10

    # M 扩展 5 条（funct7=0x01，不含 mulh/mulhsu/mulhu）
    mul  a0, a1, a2
    div  a3, a4, a5
    divu s0, s1, s2
    rem  t0, t1, t2
    remu a6, a7, s3

    # 系统指令 1 条：ecall 无操作数，机器码 0x00000073（不含 ebreak）
    ecall
