/* mcc 公共接口与数据结构 —— 层 5（多函数定义、传参 a0–a7、调用与递归） */
#ifndef MCC_H
#define MCC_H

#ifdef MCC_XV6
#include <stddef.h>
#include "kernel/types.h"
#include "user/user.h"

static inline int isspace(int c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}
static inline int isdigit(int c) {
    return c >= '0' && c <= '9';
}
static inline int isalpha(int c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}
static inline int isalnum(int c) {
    return isalpha(c) || isdigit(c);
}
#define stderr 2
#else
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#endif

/* 容量上限：大数组放静态存储区，避免撑爆 xv6 用户栈 */
#define MAX_TOKENS     8192
#define MAX_NODES      4096
#define MAX_OUT        65536
#define MAX_EXPR_DEPTH 128
#define MAX_LOCALS     128
#define MAX_STMT_DEPTH 128
#define MAX_PARAMS     8
#define MAX_FUNCS      128

/* 词法 token 类型 */
typedef enum {
    T_EOF = 0,
    T_KW_INT,
    T_KW_RETURN,
    T_KW_IF,
    T_KW_ELSE,
    T_KW_WHILE,
    T_KW_FOR,
    T_IDENT,
    T_NUMBER,
    T_LPAREN,
    T_RPAREN,
    T_LBRACE,
    T_RBRACE,
    T_SEMI,
    T_COMMA,
    T_PLUS,
    T_MINUS,
    T_STAR,
    T_SLASH,
    T_PERCENT,
    T_EQ,
    T_NE,
    T_LT,
    T_LE,
    T_GT,
    T_GE,
    T_ASSIGN
} TokType;

typedef struct {
    TokType type;
    const char *start;
    int len;
    int line;
    int col;
} Token;

/* AST 节点类型（L1-L4：函数、语句、控制流、常量、变量、赋值、算术与比较） */
typedef enum {
    ND_FUNC = 1,
    ND_RETURN,
    ND_EXPR_STMT,
    ND_EMPTY,
    ND_BLOCK,
    ND_IF,
    ND_WHILE,
    ND_FOR,
    ND_NUM,
    ND_VAR,
    ND_CALL,
    ND_ASSIGN,
    ND_NEG,
    ND_ADD,
    ND_SUB,
    ND_MUL,
    ND_DIV,
    ND_MOD,
    ND_EQ,
    ND_NE,
    ND_LT,
    ND_LE,
    ND_GT,
    ND_GE
} NodeKind;

typedef struct Node Node;
struct Node {
    NodeKind kind;
    int line;
    int col;
    const char *name;  /* ND_FUNC: 函数名；ND_VAR: 变量名；ND_CALL: 被调函数名 */
    int name_len;
    int val;           /* ND_NUM: 整数值；ND_FUNC: 形参个数；ND_CALL: 实参个数 */
    int offset;        /* ND_VAR: 相对 s0 偏移正值；ND_FUNC: 对齐后的 frame_size */
    Node *lhs;         /* ND_FUNC/ND_BLOCK: 语句链表头；ND_CALL: 实参链表头；其余左子 */
    Node *rhs;         /* 二元/赋值右子 */
    Node *next;        /* 函数链表 / 语句链表 / 实参链表指针 */
    Node *cond;        /* ND_IF / ND_WHILE / ND_FOR 条件 */
    Node *then;        /* ND_IF then 分支；ND_WHILE / ND_FOR 循环体 */
    Node *els;         /* ND_IF 可选 else 分支 */
    Node *init;        /* ND_FOR 可选初始化表达式 */
    Node *inc;         /* ND_FOR 可选步进表达式 */
};

/* 纯内存汇编输出缓冲（不依赖 stdio / snprintf，宿主与 xv6 行为逐字节一致） */
typedef struct {
    char *data;
    size_t cap;
    size_t len;
    int overflow;
} OutBuf;

/* 全局只读文件名与静态缓冲（每份新源文件由 main.c 统一清零计数） */
extern const char *src_name;
extern Token toks[MAX_TOKENS];
extern int ntok;
extern Node nodes[MAX_NODES];
extern int nnode;

/* lexer.c */
char *slice_cstr(const char *s, int len);
int tokenize(const char *src, long n);

/* parser.c */
Node *parse_program(void);

/* codegen.c */
int codegen_program(const Node *root, OutBuf *ob);

#endif
