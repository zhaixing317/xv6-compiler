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

/* encode.c：机器码字节缓冲（小端）与统一入库入口 */
#define MAX_CODE 16384   /* 机器码字节缓冲容量（单位：字节，可容 4096 条 32 位指令） */
extern unsigned char code[MAX_CODE];   /* 已编码机器码的原始字节序列（供层5写 .text 节） */
extern int ncode;                      /* 已写入的字节总数：下一字节下标，同时就是下一条机器码的字节偏移 */
int emit_word(unsigned int w, int line, int col);   /* 把 32 位机器码 w 按小端拆成 4 字节追加进 code[]；0 成功，非 0 容量不足 */

/* encode.c：指令编码与表驱动查询 */
int pass3(void);
int reg_num(const char *name, int len);   /* 寄存器名 → 编号（0~31），非法返回 -1（定义在 encode.c） */

/* 指令操作数格式类别：pass2 据此按位置区分寄存器/立即数/标签引用，与 pass3 共用同一套指令表 */
typedef enum {
    FMT_UNKNOWN = 0,   /* 非规格内助记符（pass2 不查槽位，交 pass3 报 unknown instruction） */
    FMT_R,             /* op rd, rs1, rs2 */
    FMT_I_ARITH,       /* op rd, rs1, imm */
    FMT_SHIFT,         /* op rd, rs1, shamt */
    FMT_LOAD,          /* op rd, imm(rs1) */
    FMT_STORE,         /* op rs2, imm(rs1) */
    FMT_BRANCH,        /* op rs1, rs2, target（target 为数值偏移或标签引用） */
    FMT_U,             /* op rd, imm（lui/auipc，imm 仅支持数值） */
    FMT_JAL,           /* jal rd, target（target 为数值偏移或标签引用） */
    FMT_JALR,          /* jalr rd, imm(rs1)（imm 仅支持数值） */
    FMT_ECALL          /* ecall（无操作数） */
} InstrFmt;

InstrFmt instr_format(const char *name, int len);

/* elf.c：ELF 输出 */
void write_ehdr(FILE *f);

#endif
