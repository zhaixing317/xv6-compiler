/* 层 3：RV64 汇编代码生成 —— 栈帧、局部变量读写、赋值与统一尾声 */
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
        /* RV64 防护：v 在 [2147481600, 2147483647] 时 hi 进位成 0x80000，
           lui 会将 bit31 符号扩展到高 32 位，需逻辑清零高 32 位恢复正值 */
        if (v > 0 && hi == 0x80000u) {
            ob_puts(ob, "    slli ");
            ob_puts(ob, rd);
            ob_puts(ob, ", ");
            ob_puts(ob, rd);
            ob_puts(ob, ", 32\n");
            ob_puts(ob, "    srli ");
            ob_puts(ob, rd);
            ob_puts(ob, ", ");
            ob_puts(ob, rd);
            ob_puts(ob, ", 32\n");
        }
    }
}

/* 计算局部变量地址到 a0（相对帧指针 s0 的固定负偏移） */
static int emit_addr(OutBuf *ob, const Node *nd) {
    if (!nd || nd->kind != ND_VAR || nd->offset <= 0 || nd->offset > 2048) {
        fprintf(stderr, "%s: error: internal invalid lvalue node in emit_addr\n", src_name);
        return 1;
    }
    ob_puts(ob, "    addi a0, s0, -");
    ob_put_i32(ob, nd->offset);
    ob_putc(ob, '\n');
    return 0;
}

/* 递归生成表达式代码：入口/出口保持 sp 平衡，计算结果存入 a0 */
static int emit_expr(OutBuf *ob, const Node *nd) {
    if (!nd) {
        fprintf(stderr, "%s: error: internal null expression node\n", src_name);
        return 1;
    }

    if (nd->kind == ND_NUM) {
        emit_load_imm(ob, "a0", nd->val);
        return 0;
    }

    if (nd->kind == ND_VAR) {
        if (emit_addr(ob, nd)) return 1;
        ob_puts(ob, "    ld a0, 0(a0)\n");
        return 0;
    }

    if (nd->kind == ND_ASSIGN) {
        /* 赋值必须放在通用二元分支前：左子取地址压栈，右子求值留 a0，sd 不改 a0 支持连等 */
        if (emit_addr(ob, nd->lhs)) return 1;
        ob_puts(ob, "    addi sp, sp, -8\n");
        ob_puts(ob, "    sd a0, 0(sp)\n");

        if (emit_expr(ob, nd->rhs)) return 1;
        ob_puts(ob, "    ld t0, 0(sp)\n");
        ob_puts(ob, "    addi sp, sp, 8\n");
        ob_puts(ob, "    sd a0, 0(t0)\n");
        return 0;
    }

    if (nd->kind == ND_NEG) {
        if (emit_expr(ob, nd->lhs)) return 1;
        ob_puts(ob, "    sub a0, zero, a0\n");
        return 0;
    }

    /* 二元运算：算左进 a0 → 压栈 → 算右进 a0 → 弹左到 t0 → t0 op a0 -> a0 */
    if (emit_expr(ob, nd->lhs)) return 1;
    ob_puts(ob, "    addi sp, sp, -8\n");
    ob_puts(ob, "    sd a0, 0(sp)\n");

    if (emit_expr(ob, nd->rhs)) return 1;
    ob_puts(ob, "    ld t0, 0(sp)\n");
    ob_puts(ob, "    addi sp, sp, 8\n");

    switch (nd->kind) {
    case ND_ADD:
        ob_puts(ob, "    add a0, t0, a0\n");
        return 0;
    case ND_SUB:
        ob_puts(ob, "    sub a0, t0, a0\n");
        return 0;
    case ND_MUL:
        ob_puts(ob, "    mul a0, t0, a0\n");
        return 0;
    case ND_DIV:
        ob_puts(ob, "    div a0, t0, a0\n");
        return 0;
    case ND_MOD:
        ob_puts(ob, "    rem a0, t0, a0\n");
        return 0;
    case ND_EQ:
        ob_puts(ob, "    xor a0, t0, a0\n");
        ob_puts(ob, "    sltiu a0, a0, 1\n");
        return 0;
    case ND_NE:
        ob_puts(ob, "    xor a0, t0, a0\n");
        ob_puts(ob, "    sltu a0, zero, a0\n");
        return 0;
    case ND_LT:
        ob_puts(ob, "    slt a0, t0, a0\n");
        return 0;
    case ND_LE:
        ob_puts(ob, "    slt a0, a0, t0\n");
        ob_puts(ob, "    xori a0, a0, 1\n");
        return 0;
    case ND_GT:
        ob_puts(ob, "    slt a0, a0, t0\n");
        return 0;
    case ND_GE:
        ob_puts(ob, "    slt a0, t0, a0\n");
        ob_puts(ob, "    xori a0, a0, 1\n");
        return 0;
    default:
        fprintf(stderr, "%s:%d:%d: error: internal unknown expr node kind %d\n",
                src_name, nd->line, nd->col, (int)nd->kind);
        return 1;
    }
}

static int emit_stmt(OutBuf *ob, const Node *st, const Node *fn) {
    if (!st) return 0;

    if (st->kind == ND_EMPTY) {
        return 0;
    }

    if (st->kind == ND_EXPR_STMT) {
        return emit_expr(ob, st->lhs);
    }

    if (st->kind == ND_RETURN) {
        if (emit_expr(ob, st->lhs)) return 1;
        ob_puts(ob, "    jal zero, _Lret_");
        ob_put_slice(ob, fn->name, fn->name_len);
        ob_putc(ob, '\n');
        return 0;
    }

    fprintf(stderr, "%s:%d:%d: error: internal unknown stmt node kind %d\n",
            src_name, st->line, st->col, (int)st->kind);
    return 1;
}

int codegen_program(const Node *root, OutBuf *ob) {
    if (!root || root->kind != ND_FUNC || root->offset < 16 ||
        root->offset > 2047 || (root->offset % 16) != 0) {
        fprintf(stderr, "%s: error: internal invalid AST in codegen\n", src_name);
        return 1;
    }

    int frame = root->offset;

    ob_puts(ob, ".text\n");
    ob_puts(ob, ".globl ");
    ob_put_slice(ob, root->name, root->name_len);
    ob_putc(ob, '\n');
    ob_put_slice(ob, root->name, root->name_len);
    ob_puts(ob, ":\n");

    /* 函数序言：开辟 16 字节对齐栈帧，保存 ra 与旧 s0，钉死新帧指针 s0 */
    ob_puts(ob, "    addi sp, sp, -");
    ob_put_i32(ob, frame);
    ob_putc(ob, '\n');
    ob_puts(ob, "    sd ra, ");
    ob_put_i32(ob, frame - 8);
    ob_puts(ob, "(sp)\n");
    ob_puts(ob, "    sd s0, ");
    ob_put_i32(ob, frame - 16);
    ob_puts(ob, "(sp)\n");
    ob_puts(ob, "    addi s0, sp, ");
    ob_put_i32(ob, frame);
    ob_putc(ob, '\n');

    for (const Node *st = root->lhs; st != NULL; st = st->next) {
        if (emit_stmt(ob, st, root)) return 1;
    }

    /* 落底默认返回 0，防用户漏写 return 时返回值未定义 */
    ob_puts(ob, "    addi a0, zero, 0\n");

    /* 统一尾声标签：所有 return 经此恢复 ra/s0 与 sp 后返回 */
    ob_puts(ob, "_Lret_");
    ob_put_slice(ob, root->name, root->name_len);
    ob_puts(ob, ":\n");
    ob_puts(ob, "    ld ra, ");
    ob_put_i32(ob, frame - 8);
    ob_puts(ob, "(sp)\n");
    ob_puts(ob, "    ld s0, ");
    ob_put_i32(ob, frame - 16);
    ob_puts(ob, "(sp)\n");
    ob_puts(ob, "    addi sp, sp, ");
    ob_put_i32(ob, frame);
    ob_putc(ob, '\n');
    ob_puts(ob, "    jalr zero, 0(ra)\n");

    return ob->overflow ? 1 : 0;
}
