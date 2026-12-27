/* 层 1：RV64 汇编代码生成 —— 严格输出 masm 规格内的标准 32 位指令 */
#include "mcc.h"

static void ob_putc(OutBuf *ob, char c) {
    if (ob->len >= ob->cap) {
        ob->overflow = 1;
        return;
    }
    ob->data[ob->len++] = c;
}

static void ob_puts(OutBuf *ob, const char *s) {
    while (*s) ob_putc(ob, *s++);
}

static void ob_put_slice(OutBuf *ob, const char *s, int len) {
    for (int i = 0; i < len; i++) ob_putc(ob, s[i]);
}

/* 将 32 位有符号整数按十进制写入输出缓冲（不依赖 snprintf） */
static void ob_put_i32(OutBuf *ob, int v) {
    char tmp[16];
    int n = 0;
    unsigned int uv;
    if (v < 0) {
        ob_putc(ob, '-');
        uv = 0u - (unsigned int)v;
    } else {
        uv = (unsigned int)v;
    }
    if (uv == 0) {
        ob_putc(ob, '0');
        return;
    }
    while (uv > 0) {
        tmp[n++] = (char)('0' + (uv % 10u));
        uv /= 10u;
    }
    while (n > 0) ob_putc(ob, tmp[--n]);
}

/* 将无符号 20 位立即数按十进制写入输出缓冲（供 lui 使用，范围 0..1048575） */
static void ob_put_u32(OutBuf *ob, unsigned int uv) {
    char tmp[16];
    int n = 0;
    if (uv == 0) {
        ob_putc(ob, '0');
        return;
    }
    while (uv > 0) {
        tmp[n++] = (char)('0' + (uv % 10u));
        uv /= 10u;
    }
    while (n > 0) ob_putc(ob, tmp[--n]);
}

/* 把任意 32 位有符号常量 v 装入寄存器 rd（只用 masm 支持的 addi / lui，不吐 li 伪指令） */
static void emit_load_imm(OutBuf *ob, const char *rd, int v) {
    unsigned int uv = (unsigned int)v;
    int lo = (int)(uv & 0xFFFu);
    if (lo >= 2048) lo -= 4096;   /* 低 12 位符号扩展到 [-2048, 2047] */
    unsigned int hi = ((uv - (unsigned int)lo) >> 12) & 0xFFFFFu;

    if (hi == 0) {
        ob_puts(ob, "    addi ");
        ob_puts(ob, rd);
        ob_puts(ob, ", zero, ");
        ob_put_i32(ob, lo);
        ob_putc(ob, '\n');
    } else {
        ob_puts(ob, "    lui ");
        ob_puts(ob, rd);
        ob_puts(ob, ", ");
        ob_put_u32(ob, hi);
        ob_putc(ob, '\n');
        if (lo != 0) {
            ob_puts(ob, "    addi ");
            ob_puts(ob, rd);
            ob_puts(ob, ", ");
            ob_puts(ob, rd);
            ob_puts(ob, ", ");
            ob_put_i32(ob, lo);
            ob_putc(ob, '\n');
        }
    }
}

int codegen_program(const Node *root, OutBuf *ob) {
    if (!root || root->kind != ND_FUNC || !root->lhs ||
        root->lhs->kind != ND_RETURN || !root->lhs->lhs ||
        root->lhs->lhs->kind != ND_NUM) {
        fprintf(stderr, "%s: error: internal invalid AST in codegen\n", src_name);
        return 1;
    }

    ob_puts(ob, ".text\n");
    ob_puts(ob, ".globl ");
    ob_put_slice(ob, root->name, root->name_len);
    ob_putc(ob, '\n');
    ob_put_slice(ob, root->name, root->name_len);
    ob_puts(ob, ":\n");

    emit_load_imm(ob, "a0", root->lhs->lhs->val);
    ob_puts(ob, "    jalr zero, 0(ra)\n");

    return ob->overflow ? 1 : 0;
}
