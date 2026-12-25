/* 层3：两遍扫描与符号表 */
#include "masm.h"

Sym symtab[MAX_SYMS];
int nsym = 0;

/* 比较两个 [起始,长度] 区间的名字是否相同（不依赖 strncmp，便于移植） */
int name_eq(const char *a, int alen, const char *b, int blen) {
    if (alen != blen) return 0;
    for (int i = 0; i < alen; i++)
        if (a[i] != b[i]) return 0;
    return 1;
}

/* 在符号表里线性查找名字，返回下标，找不到返回 -1（仅 pass1/pass2 在本文件内调用） */
static int find_sym(const char *name, int len) {
    for (int i = 0; i < nsym; i++)
        if (name_eq(symtab[i].name, symtab[i].len, name, len))
            return i;
    return -1;
}

/* 返回与下标 i 同处一行的最后一个 token 的下一个位置（即下一行行首或 ntok） */
static int line_end(int i) {
    int ln = toks[i].line;
    int j = i;
    while (j < ntok && toks[j].line == ln) j++;
    return j;
}

/* 第一遍扫描：地址计数器 + 记标签定义 + .globl 占位标 global + directive/标签行格式校验。
 * 遇结构/符号表容量错误立即返回非 0，不带着脏符号表进入 pass2。 */
int pass1(void) {
    int addr = 0;
    int i = 0;
    while (i < ntok) {
        Token *t = &toks[i];
        int j = line_end(i);   /* 本行右边界：j 之前的 token 都与 t 同处一行（含 j == i+1 的下一行判定） */

        if (t->type == T_DIRECT) {
            if (name_eq(t->start, t->len, ".text", 5)) {
                /* 规格 2.6：.text 无参数，本行只能有 .text 一个 token */
                if (j != i + 1) {
                    fprintf(stderr, "%s:%d:%d: error: .text takes no operands\n",
                            src_name, t->line, t->col);
                    return 1;
                }
            } else if (name_eq(t->start, t->len, ".globl", 6)) {
                /* 规格 2.6：.globl 同一行必须紧跟一个 T_IDENT 符号名且无多余 token。
                 * 用 j == i + 2 同时保证"在同行"和"恰好一个参数"，杜绝把下一行指令名误当全局符号。 */
                if (j != i + 2 || toks[i + 1].type != T_IDENT) {
                    fprintf(stderr, "%s:%d:%d: error: .globl requires one symbol name on the same line\n",
                            src_name, t->line, t->col);
                    return 1;
                }
                Token *nm = &toks[i + 1];
                int k = find_sym(nm->start, nm->len);
                if (k >= 0) {
                    symtab[k].global = 1;      /* 已定义或已占位，直接标 global */
                } else {
                    if (nsym >= MAX_SYMS) {    /* 先判后写：写入前判上限，禁止越界写 symtab */
                        fprintf(stderr, "%s:%d:%d: error: too many symbols (limit %d)\n",
                                src_name, t->line, t->col, MAX_SYMS);
                        return 1;
                    }
                    symtab[nsym].name = nm->start;
                    symtab[nsym].len = nm->len;
                    symtab[nsym].addr = -1;     /* -1 表示未定义占位（合法 addr 从 0 起每次 +4，永不等于 -1） */
                    symtab[nsym].global = 1;
                    nsym++;
                }
            } else {
                /* 规格 2.6 + 项目红线：未列入规格的 directive 一律显式报错，不静默跳过 */
                fprintf(stderr, "%s:%d:%d: error: unsupported directive '%s'\n", src_name, t->line,
                        t->col, slice_cstr(t->start, t->len));
                return 1;
            }
            i = j;   /* directive 不产生机器码，addr 不增加 */
            continue;
        }

        /* 标签定义意图：名字后紧跟 ':'（哪怕冒号误写到了下一行也按标签语法拦截并给出明确原因） */
        if (t->type == T_IDENT && i + 1 < ntok && toks[i + 1].type == T_COLON) {
            if (i + 1 >= j) {
                fprintf(stderr, "%s:%d:%d: error: label ':' must be on the same line as label name\n",
                        src_name, t->line, t->col);
                return 1;
            }
            /* 规格 2.4：标签定义"名字:"独占一行（本行恰好只有 IDENT 和 COLON 两个 token） */
            if (j != i + 2) {
                fprintf(stderr, "%s:%d:%d: error: label definition must be on its own line\n",
                        src_name, t->line, t->col);
                return 1;
            }
            int k = find_sym(t->start, t->len);
            if (k >= 0 && symtab[k].addr != -1) {
                /* addr != -1 说明已在本文件定义过：拒绝重复定义静默覆盖地址 */
                fprintf(stderr, "%s:%d:%d: error: duplicate label '%s'\n", src_name, t->line,
                        t->col, slice_cstr(t->start, t->len));
                return 1;
            }
            if (k >= 0) {
                symtab[k].addr = addr;             /* .globl 未定义占位（addr==-1）回填地址，global 保持 */
            } else {
                if (nsym >= MAX_SYMS) {            /* 先判后写 */
                    fprintf(stderr, "%s:%d:%d: error: too many symbols (limit %d)\n",
                            src_name, t->line, t->col, MAX_SYMS);
                    return 1;
                }
                symtab[nsym].name = t->start;
                symtab[nsym].len = t->len;
                symtab[nsym].addr = addr;
                symtab[nsym].global = 0;
                nsym++;
            }
            i = j;                               /* 标签本身不占指令字节 */
            continue;
        }

        /* 指令行：操作码开头的一整行占 4 字节（定长，规格 1.3） */
        addr += 4;
        i = j;
    }

    /* 打印符号表验证 */
    printf("\n-- symtab --\n");
    for (int j = 0; j < nsym; j++)
        printf("sym %s addr=%d global=%d\n", slice_cstr(symtab[j].name, symtab[j].len),
               symtab[j].addr, symtab[j].global);
    return 0;
}

/* 槽位角色（仅 pass2 内部使用，故类型与表均放本文件并标 static/私有） */
typedef enum {
    SLOT_REG = 0,   /* 寄存器位：只调 reg_num，绝不查符号表 */
    SLOT_NUM,       /* 纯数值立即数位：只收 T_NUMBER，出现符号名按操作数类型错报错 */
    SLOT_TARGET     /* 跳转/分支目标位（B/J）：收数值偏移或 本文件已定义/.globl外部 标签名 */
} SlotRole;

/* 各指令格式的行结构与槽位角色模板：表驱动，避免按 46 条指令写重复 if/else */
typedef struct {
    InstrFmt fmt;
    int ntoks;          /* 该行应有 token 总数（含助记符与标点） */
    int paren_style;    /* 0: 逗号分隔（op a, b, c）；1: 偏移括号形式（op a, b(c)） */
    int nslots;         /* 需要检查角色的槽位数（2 或 3） */
    int pos[3];         /* 各槽位相对本行首 token 下标 start 的偏移 */
    SlotRole role[3];   /* 各槽位角色 */
} FmtLayout;

static const FmtLayout layouts[] = {
    /* fmt           ntoks paren nslots pos       roles */
    { FMT_R,          6,   0,    3, {1, 3, 5}, {SLOT_REG, SLOT_REG, SLOT_REG} },
    { FMT_I_ARITH,    6,   0,    3, {1, 3, 5}, {SLOT_REG, SLOT_REG, SLOT_NUM} },
    { FMT_SHIFT,      6,   0,    3, {1, 3, 5}, {SLOT_REG, SLOT_REG, SLOT_NUM} },
    { FMT_LOAD,       7,   1,    3, {1, 3, 5}, {SLOT_REG, SLOT_NUM, SLOT_REG} },
    { FMT_STORE,      7,   1,    3, {1, 3, 5}, {SLOT_REG, SLOT_NUM, SLOT_REG} },
    { FMT_BRANCH,     6,   0,    3, {1, 3, 5}, {SLOT_REG, SLOT_REG, SLOT_TARGET} },
    { FMT_U,          4,   0,    2, {1, 3, 0}, {SLOT_REG, SLOT_NUM, SLOT_REG} },
    { FMT_JAL,        4,   0,    2, {1, 3, 0}, {SLOT_REG, SLOT_TARGET, SLOT_REG} },
    { FMT_JALR,       7,   1,    3, {1, 3, 5}, {SLOT_REG, SLOT_NUM, SLOT_REG} },
};

static const FmtLayout *find_layout(InstrFmt fmt) {
    for (int i = 0; i < (int)(sizeof(layouts) / sizeof(layouts[0])); i++)
        if (layouts[i].fmt == fmt) return &layouts[i];
    return NULL;   /* FMT_UNKNOWN 与 FMT_ECALL 不在表内：交 pass3 检查其指令名与操作数个数 */
}

/* 第二遍扫描：按操作数位置精确校验角色（寄存器/数值立即数/标签引用）并解析符号引用。
 * 攒 errors 一次报出所有操作数/符号错误，最后返回 errors（0 成功 / 非 0 失败，main 据此不写 .o）。 */
int pass2(void) {
    printf("\n-- pass2: operand role & symbol check --\n");
    int i = 0;
    int errors = 0;
    while (i < ntok) {
        int start = i;
        int j = line_end(i);
        i = j;                                   /* 游标先推进到下一行，后面只读 [start, j) 区间 */

        Token *t = &toks[start];
        if (t->type == T_DIRECT) continue;       /* .text/.globl 已在 pass1 处理（且非法 directive 已被拦截） */
        if (t->type == T_IDENT && start + 1 < j && toks[start + 1].type == T_COLON)
            continue;                            /* 标签定义行，不是引用位置 */
        if (t->type != T_IDENT) continue;        /* 非标识符开头（如以数字/标点开头）交 pass3 报结构错 */

        InstrFmt fmt = instr_format(t->start, t->len);
        const FmtLayout *L = find_layout(fmt);
        if (!L) continue;                        /* 未知指令或 ecall：不在此查槽位，交 pass3 报错 */

        /* 先核对整行 token 数与标点骨架：骨架不符时 pass2 不盲读固定槽位、也不重复报结构错，交 pass3 */
        if (j - start != L->ntoks) continue;
        if (L->paren_style == 0) {
            if (toks[start + 2].type != T_COMMA) continue;
            if (L->nslots == 3 && toks[start + 4].type != T_COMMA) continue;
        } else {
            if (toks[start + 2].type != T_COMMA ||
                toks[start + 4].type != T_LPAREN ||
                toks[start + 6].type != T_RPAREN) continue;
        }

        /* 骨架合法：槽位下标 start + pos[k] 必在 [start, j) 内，逐个按角色检查 */
        for (int k = 0; k < L->nslots; k++) {
            Token *u = &toks[start + L->pos[k]];
            if (L->role[k] == SLOT_REG) {
                /* 寄存器位只调 reg_num（不查符号表，因此即使存在同名标签也不会混淆） */
                if (u->type != T_IDENT || reg_num(u->start, u->len) < 0) {
                    fprintf(stderr, "%s:%d:%d: error: unknown register '%s'\n", src_name, u->line,
                            u->col, slice_cstr(u->start, u->len));
                    errors++;
                }
            } else if (L->role[k] == SLOT_NUM) {
                /* 纯数值立即数位：出现符号名（即便该符号已定义）也按操作数类型错误拒绝 */
                if (u->type != T_NUMBER) {
                    if (u->type == T_IDENT)
                        fprintf(stderr,
                                "%s:%d:%d: error: symbol '%s' not allowed in numeric immediate position\n",
                                src_name, u->line, u->col, slice_cstr(u->start, u->len));
                    else
                        fprintf(stderr, "%s:%d:%d: error: numeric immediate required at this position\n",
                                src_name, u->line, u->col);
                    errors++;
                }
            } else { /* SLOT_TARGET：只有 B/J 的标签引用位会走到这里查符号表 */
                if (u->type == T_NUMBER) {
                    /* 数值偏移：位置角色合法（数值范围与偶数对齐校验留小块 D） */
                    continue;
                } else if (u->type == T_IDENT) {
                    int idx = find_sym(u->start, u->len);
                    if (idx < 0) {
                        fprintf(stderr, "%s:%d:%d: error: undefined label '%s'\n", src_name,
                                u->line, u->col, slice_cstr(u->start, u->len));
                        errors++;
                    } else if (symtab[idx].addr == -1 && symtab[idx].global == 1) {
                        /* .globl 声明但未在本文件定义的外部符号占位：合法外部引用，交重定位与链接器 */
                        printf("line %d: label %s -> external symbol (global, undefined)\n",
                               u->line, slice_cstr(u->start, u->len));
                    } else {
                        /* 本文件已定义（含前向引用：pass1 已收齐所有标签）：按本文件符号处理 */
                        printf("line %d: label %s -> addr %d\n", u->line,
                               slice_cstr(u->start, u->len), symtab[idx].addr);
                    }
                } else {
                    fprintf(stderr, "%s:%d:%d: error: branch/jal target must be a label or numeric offset\n",
                            src_name, u->line, u->col);
                    errors++;
                }
            }
        }
    }
    return errors;
}
