/* masm 词法分析器 —— 第二版
 *
 * 和第一版的区别：不边扫边打印，改成把 token 填进数组，
 * 最后统一 dump 出来验证。这个数组就是第 3 层两遍扫描的输入。
 */
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>

#define MAX_TOKENS 4096

typedef enum {
    T_IDENT,    /* 标识符：指令名 / 寄存器名 / 标签名 */
    T_DIRECT,   /* directive：.text / .globl */
    T_NUMBER,   /* 立即数：十进制可负 / 0x 十六进制 */
    T_COMMA,    /* , */
    T_LPAREN,   /* ( */
    T_RPAREN,   /* ) */
    T_COLON     /* : */
} TokType;

typedef struct {
    TokType type;
    const char *start;  /* 指向 src 里 token 文本的起点，不复制 */
    int len;            /* 文本长度 */
    int line, col;      /* 行列号，报错定位用 */
} Token;

static Token toks[MAX_TOKENS];
static int ntok = 0;

/* token 类型名，供打印验证 */
static const char *type_name(TokType t) {
    switch (t) {
        case T_IDENT:  return "IDENT";
        case T_DIRECT: return "DIRECT";
        case T_NUMBER: return "NUMBER";
        case T_COMMA:  return "COMMA";
        case T_LPAREN: return "LPAREN";
        case T_RPAREN: return "RPAREN";
        case T_COLON:  return "COLON";
    }
    return "?";
}

/* 打印整个 token 流，第 2 层验收用 */
static void dump_tokens(void) {
    for (int i = 0; i < ntok; i++) {
        Token *t = &toks[i];
        printf("%-8s %-12.*s @%d:%d\n",
               type_name(t->type), t->len, t->start, t->line, t->col);
    }
}

/* ============ 层3：两遍扫描与符号表 ============ */

typedef struct {
    const char *name;  /* 标签名起点（指向 src 区间，不复制） */
    int len;           /* 名字长度 */
    int addr;          /* 地址 */
    int global;        /* 是否全局（第 2 块再处理 .globl） */
} Sym;

#define MAX_SYMS 256
static Sym symtab[MAX_SYMS];
static int nsym = 0;

/* 比较两个 [起始,长度] 区间的名字是否相同（不依赖 strncmp，便于移植） */
static int name_eq(const char *a, int alen, const char *b, int blen) {
    if (alen != blen) return 0;
    for (int i = 0; i < alen; i++)
        if (a[i] != b[i]) return 0;
    return 1;
}

/* 在符号表里线性查找名字，返回下标，找不到返回 -1 */
static int find_sym(const char *name, int len) {
    for (int i = 0; i < nsym; i++)
        if (name_eq(symtab[i].name, symtab[i].len, name, len))
            return i;
    return -1;
}

/* 第一遍扫描：地址计数器 + 记标签定义 + .globl 占位标 global */
static void pass1(void) {
    int addr = 0;
    int i = 0;
    while (i < ntok) {
        Token *t = &toks[i];
        if (t->type == T_DIRECT) {
            if (name_eq(t->start, t->len, ".globl", 6)) {
                /* .globl：后面跟的名字标 global；若还没定义则占位 */
                if (i + 1 < ntok && toks[i + 1].type == T_IDENT) {
                    Token *nm = &toks[i + 1];
                    int k = find_sym(nm->start, nm->len);
                    if (k >= 0) {
                        symtab[k].global = 1;      /* 已定义，直接标 */
                    } else {
                        symtab[nsym].name = nm->start;
                        symtab[nsym].len = nm->len;
                        symtab[nsym].addr = -1;     /* 占位：地址待定 */
                        symtab[nsym].global = 1;
                        nsym++;
                    }
                    i += 2;                        /* 跳过 .globl + 名字 */
                } else {
                    i++;                           /* .globl 后无名字，跳过 */
                }
            } else {
                i++;                               /* .text 等其它 directive，跳过 */
            }
        } else if (t->type == T_IDENT && i + 1 < ntok &&
                   toks[i + 1].type == T_COLON) {
            /* 标签定义：IDENT + COLON。可能已被 .globl 占位，先查表 */
            int k = find_sym(t->start, t->len);
            if (k >= 0) {
                symtab[k].addr = addr;             /* 回填地址，global 保持 */
            } else {
                symtab[nsym].name = t->start;
                symtab[nsym].len = t->len;
                symtab[nsym].addr = addr;
                symtab[nsym].global = 0;
                nsym++;
            }
            i += 2;                                /* 跳过 IDENT + COLON */
        } else {
            /* 指令：操作码开头的一整行占 4 字节（定长） */
            addr += 4;
            int line = t->line;
            while (i < ntok && toks[i].line == line)
                i++;                               /* 跳过整行剩余 token */
        }
    }

    /* 打印符号表验证 */
    printf("\n-- symtab --\n");
    for (int j = 0; j < nsym; j++)
        printf("sym %-8.*s addr=%d global=%d\n",
               symtab[j].len, symtab[j].name, symtab[j].addr, symtab[j].global);
}

/* 第二遍扫描：把指令操作数里的标签名查表换成地址 */
static void pass2(void) {
    printf("\n-- pass2: label refs -> addr --\n");
    int i = 0;
    while (i < ntok) {
        Token *t = &toks[i];
        if (t->type == T_DIRECT) {
            i++;
            if (i < ntok && toks[i].type == T_IDENT) i++;
            continue;
        }
        if (t->type == T_IDENT && i + 1 < ntok && toks[i + 1].type == T_COLON) {
            i += 2;                       /* 标签定义，跳过 */
            continue;
        }
        /* 指令行：第一个 token 是操作码（不查表），后面是操作数（查表） */
        int line = t->line;
        int first = 1;
        while (i < ntok && toks[i].line == line) {
            Token *u = &toks[i];
            if (u->type == T_IDENT && !first) {
                int k = find_sym(u->start, u->len);
                if (k >= 0)
                    printf("line %d: label %.*s -> addr %d\n",
                           u->line, u->len, u->start, symtab[k].addr);
            }
            first = 0;
            i++;
        }
    }
}

/* ============ 层4：指令编码 ============ */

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

/* 寄存器名 → 编号；x0~x31 直接解析，ABI 名查表，找不到返回 -1 */
static int reg_num(const char *name, int len) {
    if (len >= 2 && name[0] == 'x') {
        int n = 0;
        for (int i = 1; i < len; i++) {
            if (name[i] < '0' || name[i] > '9') return -1;
            n = n * 10 + (name[i] - '0');
        }
        if (n <= 31) return n;
        return -1;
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
    /* M 扩展乘除：funct7 固定 0x01 */
    {"mul", 3, 0x01, 0}, {"mulh", 4, 0x01, 1}, {"mulhsu", 6, 0x01, 2}, {"mulhu", 5, 0x01, 3},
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

/* 12 位立即数符号扩展到 32 位：bit11=1 高位补1，bit11=0 高位补0 */
static int sext12(int imm) {
    if (imm & 0x800)
        return imm | 0xFFFFF000;
    return imm & 0xFFF;
}

/* I 型编码：imm[11:0] | rs1 | funct3 | rd | opcode */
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

/* 解析立即数字符串（token 区间）为 int：支持 -十进制、0x十六进制 */
static int parse_imm(const char *s, int len) {
    int neg = 0, i = 0;
    if (s[0] == '-') { neg = 1; i = 1; }
    int val = 0;
    if (i + 1 < len && s[i] == '0' && (s[i + 1] == 'x' || s[i + 1] == 'X')) {
        i += 2;                              /* 跳过 0x */
        while (i < len) {
            char c = s[i];
            int d;
            if (c >= '0' && c <= '9') d = c - '0';
            else if (c >= 'a' && c <= 'f') d = c - 'a' + 10;
            else d = c - 'A' + 10;
            val = val * 16 + d;
            i++;
        }
    } else {
        while (i < len) { val = val * 10 + (s[i] - '0'); i++; }
    }
    return neg ? -val : val;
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

/* I 型移位指令表：名字 → funct3 + funct7（imm 高 7 位放 funct7，低 5 位放 shamt） */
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
    {"lb", 2, 0}, {"lh", 2, 1}, {"lw", 2, 2}, {"lbu", 3, 4}, {"lhu", 3, 5},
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
    {"sb", 2, 0}, {"sh", 2, 1}, {"sw", 2, 2},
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

/* 第三遍：把 R 型指令编码成机器码（其它型本层先跳过） */
static void pass3(void) {
    printf("\n-- pass3: encode R/I-type --\n");
    int i = 0;
    while (i < ntok) {
        Token *t = &toks[i];
        int line = t->line;

        if (t->type == T_DIRECT) {                 /* 跳过 directive 行 */
            while (i < ntok && toks[i].line == line) i++;
            continue;
        }
        if (t->type == T_IDENT && i + 1 < ntok && toks[i + 1].type == T_COLON) {
            i += 2;                                /* 跳过标签定义 */
            continue;
        }

        int start = i;                             /* 收集这一行 token */
        while (i < ntok && toks[i].line == line) i++;
        int end = i;

        if (toks[start].type != T_IDENT) {
            fprintf(stderr, "%d:%d: error: expected instruction\n",
                    toks[start].line, toks[start].col);
            continue;
        }

        int f7, f3;
        if (find_rinstr(toks[start].start, toks[start].len, &f7, &f3)) {
            /* R 型：op rd, rs1, rs2 —— 固定 6 个 token */
            if (end - start != 6) {
                fprintf(stderr, "%d:%d: error: R-type needs 3 registers\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            if (toks[start + 2].type != T_COMMA ||
                toks[start + 4].type != T_COMMA) {
                fprintf(stderr, "%d:%d: error: expected comma\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            int rd  = reg_num(toks[start + 1].start, toks[start + 1].len);
            int rs1 = reg_num(toks[start + 3].start, toks[start + 3].len);
            int rs2 = reg_num(toks[start + 5].start, toks[start + 5].len);
            if (rd < 0 || rs1 < 0 || rs2 < 0) {
                fprintf(stderr, "%d:%d: error: unknown register\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            unsigned int code = encode_r(f7, rs2, rs1, f3, rd, 0x33);
            printf("line %d: %.*s %.*s, %.*s, %.*s = 0x%08x\n",
                   line,
                   toks[start].len, toks[start].start,
                   toks[start + 1].len, toks[start + 1].start,
                   toks[start + 3].len, toks[start + 3].start,
                   toks[start + 5].len, toks[start + 5].start,
                   code);
        } else if (find_iinstr(toks[start].start, toks[start].len, &f3)) {
            /* I 型算术：op rd, rs1, imm —— 固定 6 个 token，末位是立即数 */
            if (end - start != 6) {
                fprintf(stderr, "%d:%d: error: I-type needs rd, rs1, imm\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            if (toks[start + 2].type != T_COMMA ||
                toks[start + 4].type != T_COMMA) {
                fprintf(stderr, "%d:%d: error: expected comma\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            if (toks[start + 5].type != T_NUMBER) {
                fprintf(stderr, "%d:%d: error: I-type third operand must be immediate\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            int rd  = reg_num(toks[start + 1].start, toks[start + 1].len);
            int rs1 = reg_num(toks[start + 3].start, toks[start + 3].len);
            if (rd < 0 || rs1 < 0) {
                fprintf(stderr, "%d:%d: error: unknown register\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            int imm = parse_imm(toks[start + 5].start, toks[start + 5].len);
            unsigned int code = encode_i(imm, rs1, f3, rd, 0x13);
            printf("line %d: %.*s %.*s, %.*s, %.*s = 0x%08x\n",
                   line,
                   toks[start].len, toks[start].start,
                   toks[start + 1].len, toks[start + 1].start,
                   toks[start + 3].len, toks[start + 3].start,
                   toks[start + 5].len, toks[start + 5].start,
                   code);
        } else if (find_shift(toks[start].start, toks[start].len, &f3, &f7)) {
            /* I 型移位：op rd, rs1, shamt —— 6 个 token，末位是移位量 */
            if (end - start != 6) {
                fprintf(stderr, "%d:%d: error: shift needs rd, rs1, shamt\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            if (toks[start + 2].type != T_COMMA ||
                toks[start + 4].type != T_COMMA) {
                fprintf(stderr, "%d:%d: error: expected comma\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            if (toks[start + 5].type != T_NUMBER) {
                fprintf(stderr, "%d:%d: error: shift amount must be immediate\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            int rd  = reg_num(toks[start + 1].start, toks[start + 1].len);
            int rs1 = reg_num(toks[start + 3].start, toks[start + 3].len);
            if (rd < 0 || rs1 < 0) {
                fprintf(stderr, "%d:%d: error: unknown register\n",
                        toks[start].line, toks[start].col);
                continue;
            }
            int shamt = parse_imm(toks[start + 5].start, toks[start + 5].len);
            int imm = (f7 << 5) | (shamt & 0x1F);   /* 高 7 位 funct7 + 低 5 位 shamt */
            unsigned int code = encode_i(imm, rs1, f3, rd, 0x13);
            printf("line %d: %.*s %.*s, %.*s, %.*s = 0x%08x\n",
                   line,
                   toks[start].len, toks[start].start,
                   toks[start + 1].len, toks[start + 1].start,
                   toks[start + 3].len, toks[start + 3].start,
                   toks[start + 5].len, toks[start + 5].start,
                   code);
        } else {
            /* 加载 或 jalr：op rd, imm(rs1) —— 7 个 token */
            int f3l = 0, is_load = find_load(toks[start].start, toks[start].len, &f3l);
            int jalr = is_jalr(toks[start].start, toks[start].len);
            if (is_load || jalr) {
                if (end - start != 7) {
                    fprintf(stderr, "%d:%d: error: load/jalr needs rd, imm(rs1)\n",
                            toks[start].line, toks[start].col);
                    continue;
                }
                if (toks[start + 2].type != T_COMMA ||
                    toks[start + 4].type != T_LPAREN ||
                    toks[start + 6].type != T_RPAREN) {
                    fprintf(stderr, "%d:%d: error: expected 'rd, imm(rs1)'\n",
                            toks[start].line, toks[start].col);
                    continue;
                }
                if (toks[start + 3].type != T_NUMBER) {
                    fprintf(stderr, "%d:%d: error: offset must be immediate\n",
                            toks[start].line, toks[start].col);
                    continue;
                }
                int rd  = reg_num(toks[start + 1].start, toks[start + 1].len);
                int rs1 = reg_num(toks[start + 5].start, toks[start + 5].len);
                if (rd < 0 || rs1 < 0) {
                    fprintf(stderr, "%d:%d: error: unknown register\n",
                            toks[start].line, toks[start].col);
                    continue;
                }
                int off = parse_imm(toks[start + 3].start, toks[start + 3].len);
                int opcode = jalr ? 0x67 : 0x03;
                unsigned int code = encode_i(off, rs1, f3l, rd, opcode);
                printf("line %d: %.*s %.*s, %.*s(%.*s) = 0x%08x\n",
                       line,
                       toks[start].len, toks[start].start,
                       toks[start + 1].len, toks[start + 1].start,
                       toks[start + 3].len, toks[start + 3].start,
                       toks[start + 5].len, toks[start + 5].start,
                       code);
            } else {
                /* 存储：op rs2, imm(rs1) —— 7 个 token，首操作数是源寄存器 rs2 */
                int f3s = 0;
                if (find_store(toks[start].start, toks[start].len, &f3s)) {
                    if (end - start != 7) {
                        fprintf(stderr, "%d:%d: error: store needs rs2, imm(rs1)\n",
                                toks[start].line, toks[start].col);
                        continue;
                    }
                    if (toks[start + 2].type != T_COMMA ||
                        toks[start + 4].type != T_LPAREN ||
                        toks[start + 6].type != T_RPAREN) {
                        fprintf(stderr, "%d:%d: error: expected 'rs2, imm(rs1)'\n",
                                toks[start].line, toks[start].col);
                        continue;
                    }
                    if (toks[start + 3].type != T_NUMBER) {
                        fprintf(stderr, "%d:%d: error: offset must be immediate\n",
                                toks[start].line, toks[start].col);
                        continue;
                    }
                    int rs2 = reg_num(toks[start + 1].start, toks[start + 1].len);
                    int rs1 = reg_num(toks[start + 5].start, toks[start + 5].len);
                    if (rs2 < 0 || rs1 < 0) {
                        fprintf(stderr, "%d:%d: error: unknown register\n",
                                toks[start].line, toks[start].col);
                        continue;
                    }
                    int off = parse_imm(toks[start + 3].start, toks[start + 3].len);
                    unsigned int code = encode_s(off, rs2, rs1, f3s, 0x23);
                    printf("line %d: %.*s %.*s, %.*s(%.*s) = 0x%08x\n",
                           line,
                           toks[start].len, toks[start].start,
                           toks[start + 1].len, toks[start + 1].start,
                           toks[start + 3].len, toks[start + 3].start,
                           toks[start + 5].len, toks[start + 5].start,
                           code);
                } else {
                    /* 分支：op rs1, rs2, offset —— 6 个 token，末位是偏移 */
                    int f3b = 0;
                    if (find_branch(toks[start].start, toks[start].len, &f3b)) {
                        if (end - start != 6) {
                            fprintf(stderr, "%d:%d: error: branch needs rs1, rs2, offset\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        if (toks[start + 2].type != T_COMMA ||
                            toks[start + 4].type != T_COMMA) {
                            fprintf(stderr, "%d:%d: error: expected comma\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        int rs1 = reg_num(toks[start + 1].start, toks[start + 1].len);
                        int rs2 = reg_num(toks[start + 3].start, toks[start + 3].len);
                        if (rs1 < 0 || rs2 < 0) {
                            fprintf(stderr, "%d:%d: error: unknown register\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        if (toks[start + 5].type == T_NUMBER) {
                            int off = parse_imm(toks[start + 5].start, toks[start + 5].len);
                            unsigned int code = encode_b(off, rs2, rs1, f3b, 0x63);
                            printf("line %d: %.*s %.*s, %.*s, %.*s = 0x%08x\n",
                                   line,
                                   toks[start].len, toks[start].start,
                                   toks[start + 1].len, toks[start + 1].start,
                                   toks[start + 3].len, toks[start + 3].start,
                                   toks[start + 5].len, toks[start + 5].start,
                                   code);
                        }
                        /* 末位是 label（IDENT）：层6 回填，本层先跳过 */
                    } else if (is_lui(toks[start].start, toks[start].len) ||
                               is_auipc(toks[start].start, toks[start].len)) {
                        /* U 型：op rd, imm —— 4 个 token */
                        if (end - start != 4) {
                            fprintf(stderr, "%d:%d: error: lui/auipc needs rd, imm\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        if (toks[start + 2].type != T_COMMA) {
                            fprintf(stderr, "%d:%d: error: expected comma\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        if (toks[start + 3].type != T_NUMBER) {
                            fprintf(stderr, "%d:%d: error: imm must be number\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        int rd = reg_num(toks[start + 1].start, toks[start + 1].len);
                        if (rd < 0) {
                            fprintf(stderr, "%d:%d: error: unknown register\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        int imm = parse_imm(toks[start + 3].start, toks[start + 3].len);
                        int opcode = is_lui(toks[start].start, toks[start].len) ? 0x37 : 0x17;
                        unsigned int code = encode_u(imm, rd, opcode);
                        printf("line %d: %.*s %.*s, %.*s = 0x%08x\n",
                               line,
                               toks[start].len, toks[start].start,
                               toks[start + 1].len, toks[start + 1].start,
                               toks[start + 3].len, toks[start + 3].start,
                               code);
                    } else if (is_jal(toks[start].start, toks[start].len)) {
                        /* J 型：jal rd, offset —— 4 个 token */
                        if (end - start != 4) {
                            fprintf(stderr, "%d:%d: error: jal needs rd, offset\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        if (toks[start + 2].type != T_COMMA) {
                            fprintf(stderr, "%d:%d: error: expected comma\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        int rd = reg_num(toks[start + 1].start, toks[start + 1].len);
                        if (rd < 0) {
                            fprintf(stderr, "%d:%d: error: unknown register\n",
                                    toks[start].line, toks[start].col);
                            continue;
                        }
                        if (toks[start + 3].type == T_NUMBER) {
                            int off = parse_imm(toks[start + 3].start, toks[start + 3].len);
                            unsigned int code = encode_j(off, rd, 0x6F);
                            printf("line %d: %.*s %.*s, %.*s = 0x%08x\n",
                                   line,
                                   toks[start].len, toks[start].start,
                                   toks[start + 1].len, toks[start + 1].start,
                                   toks[start + 3].len, toks[start + 3].start,
                                   code);
                        }
                        /* 末位是 label（IDENT）：层6 回填，本层先跳过 */
                    }
                }
            }
        }
        /* 不是 R/I 型（S/B/U/J），本层暂不处理 */
    }
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file.s>\n", argv[0]);
        return 1;
    }

    /* 读整个文件到内存 */
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); return 1; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    char *src = malloc(n + 1);
    fread(src, 1, n, f);
    src[n] = '\0';
    fclose(f);

    /* 游标扫描，产出 token 数组 */
    int pos = 0, line = 1, col = 1;

    while (pos < n) {
        char c = src[pos];
        Token t;
        t.start = src + pos;
        t.line = line;
        t.col = col;

        if (c == ' ' || c == '\t') { pos++; col++; continue; }
        if (c == '\n') { line++; col = 1; pos++; continue; }
        if (c == '#') {
            while (pos < n && src[pos] != '\n') pos++;
            continue;
        }
        if (isalpha((unsigned char)c) || c == '_') {
            t.type = T_IDENT;
            int s = pos;
            while (pos < n && (isalnum((unsigned char)src[pos]) || src[pos] == '_'))
                pos++;
            t.len = pos - s;
        } else if (isdigit((unsigned char)c) ||
                   (c == '-' && isdigit((unsigned char)src[pos + 1]))) {
            t.type = T_NUMBER;
            int s = pos;
            if (c == '-') pos++;
            if (src[pos] == '0' && (src[pos + 1] == 'x' || src[pos + 1] == 'X')) {
                pos += 2;
                while (pos < n && isxdigit((unsigned char)src[pos])) pos++;
            } else {
                while (pos < n && isdigit((unsigned char)src[pos])) pos++;
            }
            t.len = pos - s;
        } else if (c == '-') {
            fprintf(stderr, "%d:%d: error: '-' not followed by a digit\n", line, col);
            free(src);
            return 1;
        } else if (c == ',') { t.type = T_COMMA;  t.len = 1; pos++; }
        else if (c == '(') { t.type = T_LPAREN; t.len = 1; pos++; }
        else if (c == ')') { t.type = T_RPAREN; t.len = 1; pos++; }
        else if (c == ':') { t.type = T_COLON;  t.len = 1; pos++; }
        else if (c == '.') {
            t.type = T_DIRECT;
            int s = pos;
            pos++;
            while (pos < n && (isalnum((unsigned char)src[pos]) || src[pos] == '_'))
                pos++;
            t.len = pos - s;
        } else {
            fprintf(stderr, "%d:%d: error: illegal character '%c'\n", line, col, c);
            free(src);
            return 1;
        }

        col += t.len;
        toks[ntok++] = t;
        if (ntok >= MAX_TOKENS) {
            fprintf(stderr, "error: too many tokens (limit %d)\n", MAX_TOKENS);
            free(src);
            return 1;
        }
    }

    dump_tokens();   /* 先用完 token（打印），再释放 src */
    pass1();         /* 层3 第一遍：地址计数器 + 记符号表 */
    pass2();         /* 层3 第二遍：标签引用换地址 */
    pass3();         /* 层4：从 token 流编码 R 型指令 */

    /* 临时验证：sext12 + encode_i，编 addi 的正负两个立即数 */
    printf("\naddi a0,a1,1  = 0x%08x\n", encode_i(sext12(1), 11, 0, 10, 0x13));
    printf("addi a0,a1,-1 = 0x%08x\n", encode_i(sext12(-1), 11, 0, 10, 0x13));

    /* 临时验证：parse_imm + find_iinstr */
    printf("parse_imm: \"1\"=%d \"-1\"=%d \"0xFFF\"=%d \"-16\"=%d\n",
           parse_imm("1", 1), parse_imm("-1", 2),
           parse_imm("0xFFF", 5), parse_imm("-16", 3));
    int f3i;
    if (find_iinstr("addi", 4, &f3i)) printf("find_iinstr addi -> f3=%d\n", f3i);
    if (find_iinstr("andi", 4, &f3i)) printf("find_iinstr andi -> f3=%d\n", f3i);
    free(src);
    return 0;
}
