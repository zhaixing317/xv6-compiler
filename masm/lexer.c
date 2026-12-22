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

/* 第三遍：把 R 型指令编码成机器码（其它型本层先跳过） */
static void pass3(void) {
    printf("\n-- pass3: encode R-type --\n");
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
        }
        /* 不是 R 型（J/I/S/B/U），本层暂不处理 */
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
    free(src);
    return 0;
}
