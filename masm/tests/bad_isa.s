# bad_isa.s —— 指令集负例：规格外被砍的 3 条 mulh 系列、未纳入规格的 ebreak、拼错指令名、ecall 多写操作数
# 预期：6 行全部报错（前 5 行 unknown instruction，第 6 行 ecall takes no operands），stdout 无任何机器码输出
mulh   a0, a1, a2
mulhsu a0, a1, a2
mulhu  a0, a1, a2
ebreak
ad     a0, a1, a2
ecall  a0
