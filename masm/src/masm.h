/* masm 公共头：类型定义 + 跨模块接口 */
#ifndef MASM_H
#define MASM_H

/* AI 初稿（直接修改）：平台头文件隔离。默认宿主标准库；交叉编译进 xv6 时加 -DMASM_XV6 */
#ifdef MASM_XV6
#include <stddef.h>
#include "kernel/types.h"
#include "user/user.h"

/* xv6 user.h 未提供 ctype 分类函数；lexer.c 传入的参数均已转 unsigned char，此处按 ASCII 判定 */
static inline int isdigit(int c)  { return c >= '0' && c <= '9'; }
static inline int isalpha(int c)  { return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z'); }
static inline int isalnum(int c)  { return isalpha(c) || isdigit(c); }
static inline int isspace(int c)  { return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f'; }
static inline int isxdigit(int c) { return isdigit(c) || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F'); }

/* xv6 的 fprintf 首参为文件描述符 int：把 stderr 映射到 fd 2（main.c 仅用 %s/%lu/%ld/%d，均为 xv6 支持格式） */
#define stderr 2
#else
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#endif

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
/* 日志格式化辅助（定义在 lexer.c）：把切片转成 '\0' 结尾字符串、把无符号整数格式化成固定 8 位小写十六进制（不含 0x 前缀），
 * 供 printf/fprintf 以 %s 输出，兼容不支持宽度/精度修饰符的 xv6 printf.c */
char *slice_cstr(const char *s, int len);
char *hex8_str(unsigned int w);

/* symtab.c：两遍扫描与符号表（各 pass 统一返回状态码：0 成功 / 非 0 失败，供 main 拦截错误） */
int name_eq(const char *a, int alen, const char *b, int blen);
int pass1(void);
int pass2(void);

/* encode.c：机器码字节缓冲（小端）与统一入库入口 */
#define MAX_CODE 16384   /* 机器码字节缓冲容量（单位：字节，可容 4096 条 32 位指令） */
extern unsigned char code[MAX_CODE];   /* 已编码机器码的原始字节序列（供层5写 .text 节） */
extern int ncode;                      /* 已写入的字节总数：下一字节下标，同时就是下一条机器码的字节偏移 */
int emit_word(unsigned int w, int line, int col);   /* 把 32 位机器码 w 按小端拆成 4 字节追加进 code[]；0 成功，非 0 容量不足 */

/* encode.c：重定位项账本（供 pass3 记录与层5写 .rela.text；本地已定义标签由 pass3 回填 .text 并保留工单，外部未定义标签由链接器按工单回填）
 * 类型编号取 RISC-V psABI 标准值：B 型条件分支用 R_RISCV_BRANCH(16)，单条 J 型 jal 用 R_RISCV_JAL(17)；
 * 注：规格 3.3 举例的 R_RISCV_CALL(18) 对应伪指令 call/tail 展开的 auipc+jalr 双指令对，本规格无 call 伪指令，故单条 jal 用 R_RISCV_JAL。 */
#define R_RISCV_BRANCH 16
#define R_RISCV_JAL 17
#define MAX_RELOC (MAX_CODE / 4)   /* 每条重定位项都对应一条占 4 字节的指令，最大条数不超过机器码槽位数 */

typedef struct {
    int offset;      /* 待回填指令在 code[]（即 .text 节）中的起始字节偏移 */
    int type;        /* 重定位类型：R_RISCV_BRANCH(16) 或 R_RISCV_JAL(17) */
    int sym_index;   /* 目标符号在 symtab[] 中的下标（0 ~ nsym-1），外部未定义符号同样按下标索引 */
} Reloc;

extern Reloc relocs[MAX_RELOC];   /* 重定位账本（定义在 encode.c） */
extern int nreloc;                /* 已记录的重定位项条数 */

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

/* elf.c：内存字节缓冲与 ELF 构建（elf.c 只往 ByteBuf 追加字节，不调用任何 FILE/stdio 函数；
 * 文件打开与写盘 IO 全部收口在 main.c，便于日后把 ELF 构建移植进无 stdio 的 xv6 内核态） */
typedef struct {
    unsigned char *data;   /* 目标字节数组起点（由调用方提供内存） */
    size_t cap;            /* 数组总容量（字节） */
    size_t len;            /* 已写入字节数（也是下一次追加写入的下标） */
    int overflow;          /* 粘滞溢出标志：一旦容量不足置 1，后续写入一律丢弃，len 绝不越界 */
} ByteBuf;

int elf_build_object(ByteBuf *b);   /* 往 b 构建完整 ELF64 .o 镜像（ELF头 + .text(code[]) + .shstrtab + .symtab + .strtab + .rela.text + 节头表）；
                                   * 成功返回 0，容量不足置 overflow 并返回 1 */

#endif
