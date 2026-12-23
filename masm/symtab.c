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

/* 在符号表里线性查找名字，返回下标，找不到返回 -1 */
static int find_sym(const char *name, int len) {
    for (int i = 0; i < nsym; i++)
        if (name_eq(symtab[i].name, symtab[i].len, name, len))
            return i;
    return -1;
}

/* 第一遍扫描：地址计数器 + 记标签定义 + .globl 占位标 global。返回 0 成功，非 0 失败 */
int pass1(void) {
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
    return 0;
}

/* 第二遍扫描：把指令操作数里的标签名查表换成地址。返回 0 成功，非 0 失败（未定义符号报错在后续小块填入） */
int pass2(void) {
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
    return 0;
}
