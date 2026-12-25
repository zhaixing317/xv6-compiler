/* 层4：指令编码 —— 机器码缓冲、寄存器表、指令表、位域拼装、pass3 分派 */
#include "masm.h"

unsigned char code[MAX_CODE];
int ncode = 0;
Reloc relocs[MAX_RELOC];
int nreloc = 0;

/* 按名字在符号表中查下标（0 ~ nsym-1），找不到返回 -1；复用 symtab.c 的 name_eq，不重写比较逻辑 */
static int find_sym_index(const char *name, int len) {
    for (int i = 0; i < nsym; i++)
        if (name_eq(symtab[i].name, symtab[i].len, name, len)) return i;
    return -1;
}

/* 把 32 位机器码 w 按小端（低字节放前面低地址）拆成 4 字节追加到 code[] 尾部。
 * line/col 传当前指令行首位置，供容量不足时报 文件名:行:列: error。
 * 先判容量再落笔：成功返回 0 并把 ncode 加 4；剩余空间不足 4 字节时不写任何字节、ncode 不变，返回 1。 */
int emit_word(unsigned int w, int line, int col) {
    if (ncode + 4 > MAX_CODE) {
        fprintf(stderr, "%s:%d:%d: error: machine code buffer overflow (limit %d bytes)\n",
                src_name, line, col, MAX_CODE);
        return 1;
    }
    code[ncode]     = (unsigned char)(w & 0xFF);          /* 最低 8 位 → 当前最低地址 */
    code[ncode + 1] = (unsigned char)((w >> 8) & 0xFF);   /* 次低 8 位 */
    code[ncode + 2] = (unsigned char)((w >> 16) & 0xFF);  /* 次高 8 位 */
    code[ncode + 3] = (unsigned char)((w >> 24) & 0xFF);  /* 最高 8 位 → 最高地址 */
    ncode += 4;
    return 0;
}

typedef struct { const char *name; int len; int num; } RegName;

/* 寄存器 ABI 名 → 编号 映射表 */
static const RegName regs[] = {
    {"zero", 4, 0}, {"ra", 2, 1}, {"sp", 2, 2}, {"gp", 2, 3}, {"tp", 2, 4},
    {"t0", 2, 5}, {"t1", 2, 6}, {"t2", 2, 7},
    {"s0", 2, 8}, {"fp", 2, 8}, {"s1", 2, 9},
    {"a0", 2, 10}, {"a1", 2, 11}, {"a2", 2, 12}, {"a3", 2, 13}, {"a4", 2, 14},
    {"a5", 2, 15}, {"a6", 2, 16}, {"a7", 2, 17},
    {"s2", 2, 18}, {"s3", 2, 19}, {"s4", 2, 20}, {"s5", 2, 21}, {"s6", 2, 22},
    {"s7", 2, 23}, {"s8", 2, 24}, {"s9", 2, 25}, {"s10", 3, 26}, {"s11", 3, 27},
    {"t3", 2, 28}, {"t4", 2, 29}, {"t5", 2, 30}, {"t6", 2, 31},
};

/* 寄存器名 → 编号；x0~x31（标准无前导零写法）或 ABI 名查表，找不到返回 -1。
 * 非 static：层3 pass2 校验寄存器位时也调用，保证与编码层用同一张寄存器表。
 * x 后数字最多两位，限制 len 在 2~3，天然杜绝长数字串累加导致的有符号整数溢出（UB）。 */
int reg_num(const char *name, int len) {
    if (len >= 2 && name[0] == 'x') {
        if (len > 3) return -1;                         /* x001 / 超长串一律拒绝，不进数值累加 */
        if (name[1] < '0' || name[1] > '9') return -1;  /* x 后第二位必须是数字 */
        if (len == 2)
            return name[1] - '0';                       /* x0~x9：0~9 必在 0~31 内 */
        if (name[1] == '0') return -1;                  /* 拒绝 x01 前导零写法 */
        if (name[2] < '0' || name[2] > '9') return -1;  /* 第三位也必须是数字（拒绝 x1a） */
        int n = (name[1] - '0') * 10 + (name[2] - '0'); /* n 最大 99，不可能溢出 */
        return n <= 31 ? n : -1;                        /* 接受 x10~x31，拒绝 x32~x99 */
    }
    for (int i = 0; i < (int)(sizeof(regs) / sizeof(regs[0])); i++)
        if (name_eq(name, len, regs[i].name, regs[i].len))
            return regs[i].num;
    return -1;
}

/* R 型指令表：名字 → funct7 + funct3 */
typedef struct { const char *name; int len; int funct7; int funct3; } RInstr;

static const RInstr rinstrs[] = {
    {"add", 3, 0x00, 0}, {"sub", 3, 0x20, 0},
    {"sll", 3, 0x00, 1}, {"slt", 3, 0x00, 2}, {"sltu", 4, 0x00, 3},
    {"xor", 3, 0x00, 4}, {"srl", 3, 0x00, 5}, {"sra", 3, 0x20, 5},
    {"or", 2, 0x00, 6}, {"and", 3, 0x00, 7},
    /* M 扩展乘除：funct7 固定 0x01；规格 46 条只保留低 5 条（mulh/mulhsu/mulhu 不做） */
    {"mul", 3, 0x01, 0},
    {"div", 3, 0x01, 4}, {"divu", 4, 0x01, 5}, {"rem", 3, 0x01, 6}, {"remu", 4, 0x01, 7},
};

/* 查 R 型指令表，找到则把 funct7/funct3 写进 f7、f3 并返回 1，否则返回 0 */
static int find_rinstr(const char *name, int len, int *f7, int *f3) {
    for (int i = 0; i < (int)(sizeof(rinstrs) / sizeof(rinstrs[0])); i++)
        if (name_eq(name, len, rinstrs[i].name, rinstrs[i].len)) {
            *f7 = rinstrs[i].funct7;
            *f3 = rinstrs[i].funct3;
            return 1;
        }
    return 0;
}

/* R 型编码：6 个位域拼成 32 位机器码 */
static unsigned int encode_r(int funct7, int rs2, int rs1, int funct3, int rd, int opcode) {
    return ((unsigned int)funct7 << 25) |
           (rs2 << 20) |
           (rs1 << 15) |
           (funct3 << 12) |
           (rd << 7) |
           opcode;
}

/* I 型编码：imm[11:0] | rs1 | funct3 | rd | opcode
 * 立即数取低 12 位（imm 已是 32 位补码，负数高位自然为 1，等价符号扩展） */
static unsigned int encode_i(int imm, int rs1, int funct3, int rd, int opcode) {
    return (((unsigned int)imm & 0xFFF) << 20) |
           (rs1 << 15) |
           (funct3 << 12) |
           (rd << 7) |
           opcode;
}

/* S 型编码：imm[11:5] | rs2 | rs1 | funct3 | imm[4:0] | opcode（立即数拆两段） */
static unsigned int encode_s(int imm, int rs2, int rs1, int funct3, int opcode) {
    unsigned int u = (unsigned int)imm;   /* 转无符号，统一按 12 位补码取位 */
    return (((u >> 5) & 0x7F) << 25) |    /* 高 7 位 imm[11:5] */
           (rs2 << 20) |
           (rs1 << 15) |
           (funct3 << 12) |
           ((u & 0x1F) << 7) |            /* 低 5 位 imm[4:0] */
           opcode;
}

/* B 型编码：imm[12] | imm[10:5] | rs2 | rs1 | funct3 | imm[4:1] | imm[11] | opcode
 * offset 是字节偏移（2 字节对齐，offset[0] 恒为 0，故存 offset>>1 的 12 位） */
static unsigned int encode_b(int offset, int rs2, int rs1, int funct3, int opcode) {
    unsigned int u = (unsigned int)offset;
    return (((u >> 12) & 1) << 31) |      /* imm[12] 符号位 */
           (((u >> 5) & 0x3F) << 25) |    /* imm[10:5] */
           (rs2 << 20) |
           (rs1 << 15) |
           (funct3 << 12) |
           (((u >> 1) & 0xF) << 8) |      /* imm[4:1] */
           (((u >> 11) & 1) << 7) |       /* imm[11] */
           opcode;
}

/* U 型编码：imm[31:12]（20 位）| rd | opcode */
static unsigned int encode_u(int imm, int rd, int opcode) {
    return (((unsigned int)imm & 0xFFFFF) << 12) |
           (rd << 7) |
           opcode;
}

/* J 型编码：imm[20] | imm[10:1] | imm[11] | imm[19:12] | rd | opcode
 * offset 是字节偏移（2 字节对齐，offset[0] 恒为 0） */
static unsigned int encode_j(int offset, int rd, int opcode) {
    unsigned int u = (unsigned int)offset;
    return (((u >> 20) & 1) << 31) |       /* imm[20] 符号位 */
           (((u >> 1) & 0x3FF) << 21) |    /* imm[10:1] */
           (((u >> 11) & 1) << 20) |       /* imm[11] */
           (((u >> 12) & 0xFF) << 12) |    /* imm[19:12] */
           (rd << 7) |
           opcode;
}

/* 解析并校验立即数（规格 2.3：先验范围再取位，禁止超范围靠 & 掩码静默截断）。
 * 十进制（可带负号）按 [min_dec, max_dec] 校验；十六进制（0x，无负号）按无符号位模式 [0, max_hex] 校验。
 * even_only 非 0 时额外要求为 2 的倍数（B/J 数值偏移）。合法写 *out 返回 0；非法报错并返回 1（由 pass3 计入 errors）。 */
static int parse_imm(Token *t, int min_dec, int max_dec, int max_hex, int even_only, int *out) {
    const char *s = t->start;
    int len = t->len, i = 0, neg = 0, is_hex = 0;
    long long val = 0;

    if (s[0] == '-') { neg = 1; i = 1; }                              /* 记录前导负号并跳过 '-' */
    if (i + 1 < len && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) is_hex = 1;
    if (neg && is_hex) {
        fprintf(stderr, "%s:%d:%d: error: '-' is only allowed for decimal immediates\n", src_name, t->line, t->col);
        return 1;
    }
    if (is_hex) i += 2;                                               /* 跳过 0x / 0X */
    while (i < len) {
        char c = s[i++];
        int d = (c >= '0' && c <= '9') ? (c - '0') : (c >= 'a' && c <= 'f') ? (c - 'a' + 10) : (c - 'A' + 10);
        val = val * (is_hex ? 16 : 10) + d;
        if (val > 0x7FFFFFFFLL) break;   /* 防溢出护栏：合法上限最大仅 1048575，超过 2^31-1 立即停算，避免 long long 乘加溢出 UB */
    }
    if (neg) val = -val;                                              /* 对正数 long long 取负，无溢出 */
    int lo = is_hex ? 0 : min_dec;
    int hi = is_hex ? max_hex : max_dec;
    if (val < lo || val > hi || (even_only && (val % 2 != 0))) {
        fprintf(stderr, "%s:%d:%d: error: immediate out of range (allowed %d..%d%s)\n",
                src_name, t->line, t->col, lo, hi, even_only ? ", even only" : "");
        return 1;
    }
    *out = (int)val;   /* 已通过范围校验，强转 int 必定安全 */
    return 0;
}

/* I 型立即数算术指令表：名字 → funct3（opcode 统一 0x13） */
typedef struct { const char *name; int len; int funct3; } IInstr;

static const IInstr iinstrs[] = {
    {"addi", 4, 0}, {"slti", 4, 2}, {"sltiu", 5, 3},
    {"xori", 4, 4}, {"ori", 3, 6}, {"andi", 4, 7},
};

/* 查 I 型算术表，找到把 funct3 写进 f3 并返回 1 */
static int find_iinstr(const char *name, int len, int *f3) {
    for (int i = 0; i < (int)(sizeof(iinstrs) / sizeof(iinstrs[0])); i++)
        if (name_eq(name, len, iinstrs[i].name, iinstrs[i].len)) {
            *f3 = iinstrs[i].funct3;
            return 1;
        }
    return 0;
}

/* I 型移位指令表：名字 → funct3 + funct7（RV64 imm[11:6] 放 funct6，imm[5:0] 放 6 位 shamt；
 * f7 取 0x00/0x20 时其最低位为 0，f7<<5 只占 bit10 即机器码 bit30，不覆盖 shamt[5]） */
typedef struct { const char *name; int len; int funct3; int funct7; } ShiftInstr;

static const ShiftInstr shift_instrs[] = {
    {"slli", 4, 1, 0x00}, {"srli", 4, 5, 0x00}, {"srai", 4, 5, 0x20},
};

/* 查移位表，找到把 funct3/funct7 写进 f3/f7 并返回 1 */
static int find_shift(const char *name, int len, int *f3, int *f7) {
    for (int i = 0; i < (int)(sizeof(shift_instrs) / sizeof(shift_instrs[0])); i++)
        if (name_eq(name, len, shift_instrs[i].name, shift_instrs[i].len)) {
            *f3 = shift_instrs[i].funct3;
            *f7 = shift_instrs[i].funct7;
            return 1;
        }
    return 0;
}

/* I 型加载指令表：名字 → funct3（opcode 统一 0x03） */
typedef struct { const char *name; int len; int funct3; } LoadInstr;

static const LoadInstr load_instrs[] = {
    /* RV64 加载 funct3 顺序：lb=0 lh=1 lw=2 ld=3 lbu=4 lhu=5 lwu=6（依据 RISC-V spec LOAD opcode=0x03） */
    {"lb", 2, 0}, {"lh", 2, 1}, {"lw", 2, 2}, {"ld", 2, 3},
    {"lbu", 3, 4}, {"lhu", 3, 5}, {"lwu", 3, 6},
};

/* 查加载表，找到把 funct3 写进 f3 并返回 1 */
static int find_load(const char *name, int len, int *f3) {
    for (int i = 0; i < (int)(sizeof(load_instrs) / sizeof(load_instrs[0])); i++)
        if (name_eq(name, len, load_instrs[i].name, load_instrs[i].len)) {
            *f3 = load_instrs[i].funct3;
            return 1;
        }
    return 0;
}

/* jalr：opcode=0x67、funct3=0，语法 jalr rd, imm(rs1) */
static int is_jalr(const char *name, int len) {
    return name_eq(name, len, "jalr", 4);
}

/* S 型存储指令表：名字 → funct3（opcode 统一 0x23） */
typedef struct { const char *name; int len; int funct3; } StoreInstr;

static const StoreInstr store_instrs[] = {
    /* RV64 存储 funct3 顺序：sb=0 sh=1 sw=2 sd=3（依据 RISC-V spec STORE opcode=0x23） */
    {"sb", 2, 0}, {"sh", 2, 1}, {"sw", 2, 2}, {"sd", 2, 3},
};

/* 查存储表，找到把 funct3 写进 f3 并返回 1 */
static int find_store(const char *name, int len, int *f3) {
    for (int i = 0; i < (int)(sizeof(store_instrs) / sizeof(store_instrs[0])); i++)
        if (name_eq(name, len, store_instrs[i].name, store_instrs[i].len)) {
            *f3 = store_instrs[i].funct3;
            return 1;
        }
    return 0;
}

/* B 型分支指令表：名字 → funct3（opcode 统一 0x63） */
typedef struct { const char *name; int len; int funct3; } BranchInstr;

static const BranchInstr branch_instrs[] = {
    {"beq", 3, 0}, {"bne", 3, 1},
    {"blt", 3, 4}, {"bge", 3, 5}, {"bltu", 4, 6}, {"bgeu", 4, 7},
};

/* 查分支表，找到把 funct3 写进 f3 并返回 1 */
static int find_branch(const char *name, int len, int *f3) {
    for (int i = 0; i < (int)(sizeof(branch_instrs) / sizeof(branch_instrs[0])); i++)
        if (name_eq(name, len, branch_instrs[i].name, branch_instrs[i].len)) {
            *f3 = branch_instrs[i].funct3;
            return 1;
        }
    return 0;
}

/* lui / auipc：U 型，opcode 分别为 0x37 / 0x17 */
static int is_lui(const char *name, int len) { return name_eq(name, len, "lui", 3); }
static int is_auipc(const char *name, int len) { return name_eq(name, len, "auipc", 5); }

/* jal：J 型，opcode=0x6F，语法 jal rd, label */
static int is_jal(const char *name, int len) { return name_eq(name, len, "jal", 3); }

/* ecall：SYSTEM 指令，无操作数；opcode=0x73、funct3=0、rd=0、rs1=0、imm=0 → 0x00000073
 * （与 ebreak 的区别仅在 imm=1，本规格不含 ebreak） */
static int is_ecall(const char *name, int len) { return name_eq(name, len, "ecall", 5); }

/* 助记符 → 操作数格式类别（表驱动复用上方指令表，供层3 pass2 按位置区分操作数角色）。
 * 注意此处不复制指令名单，只组合调用已有 find 与 is 开头的查表函数：指令表改动时格式归类自动同步。 */
InstrFmt instr_format(const char *name, int len) {
    int a = 0, b = 0;   /* 这里只关心"是否命中表"，funct3/funct7 数值由 pass3 编码时自取 */
    if (find_rinstr(name, len, &a, &b))            return FMT_R;
    if (find_iinstr(name, len, &a))                return FMT_I_ARITH;
    if (find_shift(name, len, &a, &b))             return FMT_SHIFT;
    if (find_load(name, len, &a))                  return FMT_LOAD;
    if (find_store(name, len, &a))                 return FMT_STORE;
    if (find_branch(name, len, &a))                return FMT_BRANCH;
    if (is_lui(name, len) || is_auipc(name, len))  return FMT_U;
    if (is_jal(name, len))                         return FMT_JAL;
    if (is_jalr(name, len))                        return FMT_JALR;
    if (is_ecall(name, len))                       return FMT_ECALL;
    return FMT_UNKNOWN;
}

/* 第三遍：按指令类型分派，编码成 32 位机器码 */
int pass3(void) {
    printf("\n-- pass3: encode instructions --\n");
    int i = 0;
    int errors = 0;   /* 累计本文件编码阶段错误数：报错仍继续扫完以便一次列出全部错误，最后统一返回非 0 */
    while (i < ntok) {
        Token *t = &toks[i];
        int line = t->line;

        if (t->type == T_DIRECT) {                 /* 跳过 directive 行 */
            while (i < ntok && toks[i].line == line) i++;
            continue;
        }
        if (t->type == T_IDENT && i + 1 < ntok &&
            toks[i + 1].type == T_COLON && toks[i + 1].line == line) {
            /* 跳过标签定义：与 pass1 一致要求冒号与名字同行，并按整行跳过（独占一行由 pass1 保证） */
            while (i < ntok && toks[i].line == line) i++;
            continue;
        }

        int start = i;                             /* 收集这一行 token */
        while (i < ntok && toks[i].line == line) i++;
        int end = i;

        if (toks[start].type != T_IDENT) {
            fprintf(stderr, "%s:%d:%d: error: expected instruction\n", src_name,
                    toks[start].line, toks[start].col);
            errors++;
            continue;
        }

        int f7, f3;
        if (find_rinstr(toks[start].start, toks[start].len, &f7, &f3)) {
            /* R 型：op rd, rs1, rs2 —— 固定 6 个 token */
            if (end - start != 6) {
                fprintf(stderr, "%s:%d:%d: error: R-type needs 3 registers\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            if (toks[start + 2].type != T_COMMA ||
                toks[start + 4].type != T_COMMA) {
                fprintf(stderr, "%s:%d:%d: error: expected comma\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            int rd  = reg_num(toks[start + 1].start, toks[start + 1].len);
            int rs1 = reg_num(toks[start + 3].start, toks[start + 3].len);
            int rs2 = reg_num(toks[start + 5].start, toks[start + 5].len);
            if (rd < 0 || rs1 < 0 || rs2 < 0) {
                fprintf(stderr, "%s:%d:%d: error: unknown register\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            unsigned int word = encode_r(f7, rs2, rs1, f3, rd, 0x33);
            if (emit_word(word, line, toks[start].col)) { errors++; continue; }
            printf("line %d: %s %s, %s, %s = 0x%s\n", line,
                   slice_cstr(toks[start].start, toks[start].len),
                   slice_cstr(toks[start + 1].start, toks[start + 1].len),
                   slice_cstr(toks[start + 3].start, toks[start + 3].len),
                   slice_cstr(toks[start + 5].start, toks[start + 5].len), hex8_str(word));
        } else if (find_iinstr(toks[start].start, toks[start].len, &f3)) {
            /* I 型算术：op rd, rs1, imm —— 固定 6 个 token，末位是立即数 */
            if (end - start != 6) {
                fprintf(stderr, "%s:%d:%d: error: I-type needs rd, rs1, imm\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            if (toks[start + 2].type != T_COMMA ||
                toks[start + 4].type != T_COMMA) {
                fprintf(stderr, "%s:%d:%d: error: expected comma\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            if (toks[start + 5].type != T_NUMBER) {
                fprintf(stderr, "%s:%d:%d: error: I-type third operand must be immediate\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            int rd  = reg_num(toks[start + 1].start, toks[start + 1].len);
            int rs1 = reg_num(toks[start + 3].start, toks[start + 3].len);
            if (rd < 0 || rs1 < 0) {
                fprintf(stderr, "%s:%d:%d: error: unknown register\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            int imm;
            if (parse_imm(&toks[start + 5], -2048, 2047, 0xFFF, 0, &imm)) { errors++; continue; }
            unsigned int word = encode_i(imm, rs1, f3, rd, 0x13);
            if (emit_word(word, line, toks[start].col)) { errors++; continue; }
            printf("line %d: %s %s, %s, %s = 0x%s\n", line,
                   slice_cstr(toks[start].start, toks[start].len),
                   slice_cstr(toks[start + 1].start, toks[start + 1].len),
                   slice_cstr(toks[start + 3].start, toks[start + 3].len),
                   slice_cstr(toks[start + 5].start, toks[start + 5].len), hex8_str(word));
        } else if (find_shift(toks[start].start, toks[start].len, &f3, &f7)) {
            /* I 型移位：op rd, rs1, shamt —— 6 个 token，末位是移位量 */
            if (end - start != 6) {
                fprintf(stderr, "%s:%d:%d: error: shift needs rd, rs1, shamt\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            if (toks[start + 2].type != T_COMMA ||
                toks[start + 4].type != T_COMMA) {
                fprintf(stderr, "%s:%d:%d: error: expected comma\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            if (toks[start + 5].type != T_NUMBER) {
                fprintf(stderr, "%s:%d:%d: error: shift amount must be immediate\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            int rd  = reg_num(toks[start + 1].start, toks[start + 1].len);
            int rs1 = reg_num(toks[start + 3].start, toks[start + 3].len);
            if (rd < 0 || rs1 < 0) {
                fprintf(stderr, "%s:%d:%d: error: unknown register\n", src_name,
                        toks[start].line, toks[start].col);
                errors++;
                continue;
            }
            int shamt;
            if (parse_imm(&toks[start + 5], 0, 63, 0x3F, 0, &shamt)) { errors++; continue; }
            int imm = (f7 << 5) | (shamt & 0x3F);   /* funct6 左移 6 位（=f7<<5）+ 低 6 位 shamt（RV64 0~63） */
            unsigned int word = encode_i(imm, rs1, f3, rd, 0x13);
            if (emit_word(word, line, toks[start].col)) { errors++; continue; }
            printf("line %d: %s %s, %s, %s = 0x%s\n", line,
                   slice_cstr(toks[start].start, toks[start].len),
                   slice_cstr(toks[start + 1].start, toks[start + 1].len),
                   slice_cstr(toks[start + 3].start, toks[start + 3].len),
                   slice_cstr(toks[start + 5].start, toks[start + 5].len), hex8_str(word));
        } else {
            /* 加载 或 jalr：op rd, imm(rs1) —— 7 个 token */
            int f3l = 0, is_load = find_load(toks[start].start, toks[start].len, &f3l);
            int jalr = is_jalr(toks[start].start, toks[start].len);
            if (is_load || jalr) {
                if (end - start != 7) {
                    fprintf(stderr, "%s:%d:%d: error: load/jalr needs rd, imm(rs1)\n", src_name,
                            toks[start].line, toks[start].col);
                    errors++;
                    continue;
                }
                if (toks[start + 2].type != T_COMMA ||
                    toks[start + 4].type != T_LPAREN ||
                    toks[start + 6].type != T_RPAREN) {
                    fprintf(stderr, "%s:%d:%d: error: expected 'rd, imm(rs1)'\n", src_name,
                            toks[start].line, toks[start].col);
                    errors++;
                    continue;
                }
                if (toks[start + 3].type != T_NUMBER) {
                    fprintf(stderr, "%s:%d:%d: error: offset must be immediate\n", src_name,
                            toks[start].line, toks[start].col);
                    errors++;
                    continue;
                }
                int rd  = reg_num(toks[start + 1].start, toks[start + 1].len);
                int rs1 = reg_num(toks[start + 5].start, toks[start + 5].len);
                if (rd < 0 || rs1 < 0) {
                    fprintf(stderr, "%s:%d:%d: error: unknown register\n", src_name,
                            toks[start].line, toks[start].col);
                    errors++;
                    continue;
                }
                int off;
                if (parse_imm(&toks[start + 3], -2048, 2047, 0xFFF, 0, &off)) { errors++; continue; }
                int opcode = jalr ? 0x67 : 0x03;
                unsigned int word = encode_i(off, rs1, f3l, rd, opcode);
                if (emit_word(word, line, toks[start].col)) { errors++; continue; }
                printf("line %d: %s %s, %s(%s) = 0x%s\n", line,
                       slice_cstr(toks[start].start, toks[start].len),
                       slice_cstr(toks[start + 1].start, toks[start + 1].len),
                       slice_cstr(toks[start + 3].start, toks[start + 3].len),
                       slice_cstr(toks[start + 5].start, toks[start + 5].len), hex8_str(word));
            } else {
                /* 存储：op rs2, imm(rs1) —— 7 个 token，首操作数是源寄存器 rs2 */
                int f3s = 0;
                if (find_store(toks[start].start, toks[start].len, &f3s)) {
                    if (end - start != 7) {
                        fprintf(stderr, "%s:%d:%d: error: store needs rs2, imm(rs1)\n", src_name,
                                toks[start].line, toks[start].col);
                        errors++;
                        continue;
                    }
                    if (toks[start + 2].type != T_COMMA ||
                        toks[start + 4].type != T_LPAREN ||
                        toks[start + 6].type != T_RPAREN) {
                        fprintf(stderr, "%s:%d:%d: error: expected 'rs2, imm(rs1)'\n", src_name,
                                toks[start].line, toks[start].col);
                        errors++;
                        continue;
                    }
                    if (toks[start + 3].type != T_NUMBER) {
                        fprintf(stderr, "%s:%d:%d: error: offset must be immediate\n", src_name,
                                toks[start].line, toks[start].col);
                        errors++;
                        continue;
                    }
                    int rs2 = reg_num(toks[start + 1].start, toks[start + 1].len);
                    int rs1 = reg_num(toks[start + 5].start, toks[start + 5].len);
                    if (rs2 < 0 || rs1 < 0) {
                        fprintf(stderr, "%s:%d:%d: error: unknown register\n", src_name,
                                toks[start].line, toks[start].col);
                        errors++;
                        continue;
                    }
                    int off;
                    if (parse_imm(&toks[start + 3], -2048, 2047, 0xFFF, 0, &off)) { errors++; continue; }
                    unsigned int word = encode_s(off, rs2, rs1, f3s, 0x23);
                    if (emit_word(word, line, toks[start].col)) { errors++; continue; }
                    printf("line %d: %s %s, %s(%s) = 0x%s\n", line,
                           slice_cstr(toks[start].start, toks[start].len),
                           slice_cstr(toks[start + 1].start, toks[start + 1].len),
                           slice_cstr(toks[start + 3].start, toks[start + 3].len),
                           slice_cstr(toks[start + 5].start, toks[start + 5].len), hex8_str(word));
                } else {
                    /* 分支：op rs1, rs2, offset —— 6 个 token，末位是偏移 */
                    int f3b = 0;
                    if (find_branch(toks[start].start, toks[start].len, &f3b)) {
                        if (end - start != 6) {
                            fprintf(stderr, "%s:%d:%d: error: branch needs rs1, rs2, offset\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        if (toks[start + 2].type != T_COMMA ||
                            toks[start + 4].type != T_COMMA) {
                            fprintf(stderr, "%s:%d:%d: error: expected comma\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        int rs1 = reg_num(toks[start + 1].start, toks[start + 1].len);
                        int rs2 = reg_num(toks[start + 3].start, toks[start + 3].len);
                        if (rs1 < 0 || rs2 < 0) {
                            fprintf(stderr, "%s:%d:%d: error: unknown register\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        if (toks[start + 5].type == T_NUMBER) {
                            int off;
                            if (parse_imm(&toks[start + 5], -4096, 4094, 4094, 1, &off)) { errors++; continue; }
                            unsigned int word = encode_b(off, rs2, rs1, f3b, 0x63);
                            if (emit_word(word, line, toks[start].col)) { errors++; continue; }
                            printf("line %d: %s %s, %s, %s = 0x%s\n", line,
                                   slice_cstr(toks[start].start, toks[start].len),
                                   slice_cstr(toks[start + 1].start, toks[start + 1].len),
                                   slice_cstr(toks[start + 3].start, toks[start + 3].len),
                                   slice_cstr(toks[start + 5].start, toks[start + 5].len),
                                   hex8_str(word));
                        } else {
                            /* 末位是 label（IDENT，pass2 已确认合法引用）。层6 L6-2 分两类处理：
                             * 1) 本文件已定义标签（symtab[sym_idx].addr >= 0，含 .globl 但定义在本文件的符号）：
                             *    当场算节内相对字节偏移 off = addr - slot_off 填进机器码，范围须在 [-4096, 4094]；
                             * 2) 外部未定义标签（addr == -1）：偏移本文件算不出，off 留 0 写骨架字，交链接器算。
                             * 两类都各记 1 张 relocs 工单（对齐 GNU as 行为）：链接器按 S+A-P 覆盖立即数位，会重算本地偏移。 */
                            int sym_idx = find_sym_index(toks[start + 5].start, toks[start + 5].len);
                            if (sym_idx < 0 || nreloc >= MAX_RELOC) {
                                fprintf(stderr, "%s:%d:%d: error: cannot record branch relocation\n",
                                        src_name, line, toks[start + 5].col);
                                errors++; continue;
                            }
                            int slot_off = ncode;   /* 本指令起始偏移：必须在 emit_word 使 ncode+=4 之前取 */
                            int off = 0;            /* 立即数位偏移：外部 UND 保持 0；本地已定义改为目标地址减当前偏移 */
                            if (symtab[sym_idx].addr >= 0) {
                                off = symtab[sym_idx].addr - slot_off;   /* 两者均在 [0, MAX_CODE] 内，差值不溢出 */
                                /* addr 与 slot_off 均为 4 的倍数，off 必为 4 的倍数，天然满足 2 字节对齐 */
                                if (off < -4096 || off > 4094) {
                                    fprintf(stderr, "%s:%d:%d: error: branch label offset %d out of range (-4096..4094)\n",
                                            src_name, line, toks[start + 5].col, off);
                                    errors++; continue;   /* 出错指令不占 code 槽位、不记工单；pass3 返回非 0，main 拦截不写 .o */
                                }
                            }
                            unsigned int word = encode_b(off, rs2, rs1, f3b, 0x63);
                            if (emit_word(word, line, toks[start].col)) { errors++; continue; }
                            relocs[nreloc].offset = slot_off;
                            relocs[nreloc].type = R_RISCV_BRANCH;
                            relocs[nreloc].sym_index = sym_idx;
                            nreloc++;
                            if (symtab[sym_idx].addr >= 0) {
                                printf("line %d: %s label target -> local offset %d filled (reloc kept)\n",
                                       line, slice_cstr(toks[start].start, toks[start].len), off);
                            } else {
                                printf("line %d: %s label target -> reserved 4-byte slot (pending fill)\n",
                                       line, slice_cstr(toks[start].start, toks[start].len));
                            }
                        }
                    } else if (is_lui(toks[start].start, toks[start].len) ||
                               is_auipc(toks[start].start, toks[start].len)) {
                        /* U 型：op rd, imm —— 4 个 token */
                        if (end - start != 4) {
                            fprintf(stderr, "%s:%d:%d: error: lui/auipc needs rd, imm\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        if (toks[start + 2].type != T_COMMA) {
                            fprintf(stderr, "%s:%d:%d: error: expected comma\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        if (toks[start + 3].type != T_NUMBER) {
                            fprintf(stderr, "%s:%d:%d: error: imm must be number\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        int rd = reg_num(toks[start + 1].start, toks[start + 1].len);
                        if (rd < 0) {
                            fprintf(stderr, "%s:%d:%d: error: unknown register\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        int imm;
                        if (parse_imm(&toks[start + 3], 0, 1048575, 0xFFFFF, 0, &imm)) { errors++; continue; }
                        int opcode = is_lui(toks[start].start, toks[start].len) ? 0x37 : 0x17;
                        unsigned int word = encode_u(imm, rd, opcode);
                        if (emit_word(word, line, toks[start].col)) { errors++; continue; }
                        printf("line %d: %s %s, %s = 0x%s\n", line,
                               slice_cstr(toks[start].start, toks[start].len),
                               slice_cstr(toks[start + 1].start, toks[start + 1].len),
                               slice_cstr(toks[start + 3].start, toks[start + 3].len),
                               hex8_str(word));
                    } else if (is_jal(toks[start].start, toks[start].len)) {
                        /* J 型：jal rd, offset —— 4 个 token */
                        if (end - start != 4) {
                            fprintf(stderr, "%s:%d:%d: error: jal needs rd, offset\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        if (toks[start + 2].type != T_COMMA) {
                            fprintf(stderr, "%s:%d:%d: error: expected comma\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        int rd = reg_num(toks[start + 1].start, toks[start + 1].len);
                        if (rd < 0) {
                            fprintf(stderr, "%s:%d:%d: error: unknown register\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        if (toks[start + 3].type == T_NUMBER) {
                            int off;
                            if (parse_imm(&toks[start + 3], -1048576, 1048574, 1048574, 1, &off)) { errors++; continue; }
                            unsigned int word = encode_j(off, rd, 0x6F);
                            if (emit_word(word, line, toks[start].col)) { errors++; continue; }
                            printf("line %d: %s %s, %s = 0x%s\n", line,
                                   slice_cstr(toks[start].start, toks[start].len),
                                   slice_cstr(toks[start + 1].start, toks[start + 1].len),
                                   slice_cstr(toks[start + 3].start, toks[start + 3].len),
                                   hex8_str(word));
                        } else {
                            /* 末位是 label（IDENT）：与 B 型同一分工——本文件已定义标签当场算 off=addr-slot_off 回填
                             * （范围 [-1048576, 1048574]），外部 UND 标签 off=0 写骨架字；两类均保留 relocs 工单交 ld 重算覆盖。 */
                            int sym_idx = find_sym_index(toks[start + 3].start, toks[start + 3].len);
                            if (sym_idx < 0 || nreloc >= MAX_RELOC) {
                                fprintf(stderr, "%s:%d:%d: error: cannot record jal relocation\n",
                                        src_name, line, toks[start + 3].col);
                                errors++; continue;
                            }
                            int slot_off = ncode;   /* 本指令起始偏移：必须在 emit_word 使 ncode+=4 之前取 */
                            int off = 0;
                            if (symtab[sym_idx].addr >= 0) {
                                off = symtab[sym_idx].addr - slot_off;
                                if (off < -1048576 || off > 1048574) {
                                    fprintf(stderr, "%s:%d:%d: error: jal label offset %d out of range (-1048576..1048574)\n",
                                            src_name, line, toks[start + 3].col, off);
                                    errors++; continue;
                                }
                            }
                            unsigned int word = encode_j(off, rd, 0x6F);
                            if (emit_word(word, line, toks[start].col)) { errors++; continue; }
                            relocs[nreloc].offset = slot_off;
                            relocs[nreloc].type = R_RISCV_JAL;
                            relocs[nreloc].sym_index = sym_idx;
                            nreloc++;
                            if (symtab[sym_idx].addr >= 0) {
                                printf("line %d: %s label target -> local offset %d filled (reloc kept)\n",
                                       line, slice_cstr(toks[start].start, toks[start].len), off);
                            } else {
                                printf("line %d: %s label target -> reserved 4-byte slot (pending fill)\n",
                                       line, slice_cstr(toks[start].start, toks[start].len));
                            }
                        }
                    } else if (is_ecall(toks[start].start, toks[start].len)) {
                        /* ecall：无操作数，整行只有 1 个 token（助记符本身） */
                        if (end - start != 1) {
                            fprintf(stderr, "%s:%d:%d: error: ecall takes no operands\n", src_name,
                                    toks[start].line, toks[start].col);
                            errors++;
                            continue;
                        }
                        unsigned int word = encode_i(0, 0, 0, 0, 0x73);
                        if (emit_word(word, line, toks[start].col)) { errors++; continue; }
                        printf("line %d: %s = 0x%s\n", line,
                               slice_cstr(toks[start].start, toks[start].len), hex8_str(word));
                    } else {
                        /* 未命中任何指令表（含规格外被砍掉的 mulh/ebreak、拼写错误）：显式报错，不静默跳过 */
                        fprintf(stderr, "%s:%d:%d: error: unknown instruction '%s'\n", src_name,
                                toks[start].line, toks[start].col,
                                slice_cstr(toks[start].start, toks[start].len));
                        errors++;
                    }
                }
            }
        }
    }
    return errors;   /* 0 成功；非 0 表示有 errors 处编码错误 */
}
