/* masm 公共头：类型定义 + 跨模块接口 */
#ifndef MASM_H
#define MASM_H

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
    int len;
    int line, col;      /* 行列号，报错定位用 */
} Token;

/* 当前输入源文件名（定义在 main.c，指向 argv[1] 不另分配内存，供各模块报错打印 "文件名:行:列"） */
extern const char *src_name;

/* 词法产出（定义在 lexer.c） */
extern Token toks[MAX_TOKENS];
extern int ntok;

typedef struct {
    const char *name;   /* 标签名起点（指向 src 区间，不复制） */
    int len;
    int addr;           /* 地址 */
    int global;         /* 是否全局 */
} Sym;

#define MAX_SYMS 256
/* 符号表（定义在 symtab.c） */
extern Sym symtab[MAX_SYMS];
extern int nsym;

/* lexer.c：词法分析 */
int tokenize(const char *src, long n);   /* 成功返回 0，词法错误返回 1 */
void dump_tokens(void);

/* symtab.c：两遍扫描与符号表（各 pass 统一返回状态码：0 成功 / 非 0 失败，供 main 拦截错误） */
int name_eq(const char *a, int alen, const char *b, int blen);
int pass1(void);
int pass2(void);

/* encode.c：指令编码 */
int pass3(void);

/* elf.c：ELF 输出 */
void write_ehdr(FILE *f);

#endif
