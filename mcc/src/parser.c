/* 层 1：递归下降语法分析 —— int <name>() { return [-]<num>; } */
#include "mcc.h"

Node nodes[MAX_NODES];
int nnode = 0;

static int cur = 0;

static const Token *peek(void) {
    return &toks[cur];
}

static Node *alloc_node(NodeKind kind, const Token *t) {
    if (nnode >= MAX_NODES) {
        fprintf(stderr, "%s:%d:%d: error: AST node pool overflow (limit %d)\n",
                src_name, t->line, t->col, MAX_NODES);
        return NULL;
    }
    Node *nd = &nodes[nnode++];
    nd->kind = kind;
    nd->line = t->line;
    nd->col = t->col;
    nd->name = NULL;
    nd->name_len = 0;
    nd->val = 0;
    nd->lhs = NULL;
    nd->rhs = NULL;
    return nd;
}

static const Token *expect(TokType ty, const char *what) {
    const Token *t = peek();
    if (t->type != ty) {
        fprintf(stderr, "%s:%d:%d: error: expected %s\n",
                src_name, t->line, t->col, what);
        return NULL;
    }
    cur++;
    return t;
}

/* 解析 L1 常量表达式：["-"] NUMBER，校验 32 位有符号整数范围 [-2147483648, 2147483647] */
static Node *parse_expr(void) {
    int neg = 0;
    const Token *first = peek();
    if (first->type == T_MINUS) {
        neg = 1;
        cur++;
    }
    const Token *num = expect(T_NUMBER, "integer literal");
    if (!num) return NULL;

    unsigned long long acc = 0;
    unsigned long long limit = neg ? 2147483648ULL : 2147483647ULL;
    for (int i = 0; i < num->len; i++) {
        acc = acc * 10ULL + (unsigned long long)(num->start[i] - '0');
        if (acc > limit) {
            fprintf(stderr, "%s:%d:%d: error: integer literal out of 32-bit signed range\n",
                    src_name, first->line, first->col);
            return NULL;
        }
    }

    Node *nd = alloc_node(ND_NUM, first);
    if (!nd) return NULL;
    if (neg) {
        /* 用无符号取负再转 int，避免 -2147483648 有符号溢出 UB */
        nd->val = (int)(0u - (unsigned int)acc);
    } else {
        nd->val = (int)acc;
    }
    return nd;
}

Node *parse_program(void) {
    cur = 0;

    if (!expect(T_KW_INT, "'int'")) return NULL;
    const Token *fn_tok = expect(T_IDENT, "function name");
    if (!fn_tok) return NULL;
    if (!expect(T_LPAREN, "'('")) return NULL;
    if (!expect(T_RPAREN, "')'")) return NULL;
    if (!expect(T_LBRACE, "'{'")) return NULL;

    const Token *ret_tok = expect(T_KW_RETURN, "'return'");
    if (!ret_tok) return NULL;
    Node *expr = parse_expr();
    if (!expr) return NULL;
    if (!expect(T_SEMI, "';'")) return NULL;
    if (!expect(T_RBRACE, "'}'")) return NULL;

    if (peek()->type != T_EOF) {
        const Token *extra = peek();
        fprintf(stderr, "%s:%d:%d: error: unexpected trailing token '%s'\n",
                src_name, extra->line, extra->col, slice_cstr(extra->start, extra->len));
        return NULL;
    }

    Node *ret_nd = alloc_node(ND_RETURN, ret_tok);
    if (!ret_nd) return NULL;
    ret_nd->lhs = expr;

    Node *fn_nd = alloc_node(ND_FUNC, fn_tok);
    if (!fn_nd) return NULL;
    fn_nd->name = fn_tok->start;
    fn_nd->name_len = fn_tok->len;
    fn_nd->lhs = ret_nd;
    return fn_nd;
}
