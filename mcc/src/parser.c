/* 层 2：递归下降语法分析 —— 支持算术、比较、一元运算与括号表达式 */
#include "mcc.h"

Node nodes[MAX_NODES];
int nnode = 0;

static int cur = 0;
static int expr_depth = 0;

static Node *parse_expr(void);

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

static Node *new_binary(NodeKind kind, const Token *op, Node *lhs, Node *rhs) {
    Node *nd = alloc_node(kind, op);
    if (!nd) return NULL;
    nd->lhs = lhs;
    nd->rhs = rhs;
    return nd;
}

/* 解析 32 位有符号十进制整数：乘前判界防 32 位无符号回绕，无符号取负防 INT_MIN UB */
static Node *parse_number_tok(const Token *first, const Token *num, int neg) {
    unsigned int acc = 0;
    unsigned int limit = neg ? 2147483648u : 2147483647u;

    for (int i = 0; i < num->len; i++) {
        unsigned int d = (unsigned int)(num->start[i] - '0');
        if (acc > (limit - d) / 10u) {
            fprintf(stderr, "%s:%d:%d: error: integer literal out of 32-bit signed range\n",
                    src_name, first->line, first->col);
            return NULL;
        }
        acc = acc * 10u + d;
    }

    Node *nd = alloc_node(ND_NUM, first);
    if (!nd) return NULL;
    nd->val = neg ? (int)(0u - acc) : (int)acc;
    return nd;
}

/* primary := NUMBER | "(" expr ")" */
static Node *parse_primary(void) {
    const Token *t = peek();

    if (t->type == T_LPAREN) {
        cur++;
        Node *e = parse_expr();
        if (!e) return NULL;
        if (!expect(T_RPAREN, "')'")) return NULL;
        return e;
    }

    if (t->type == T_NUMBER) {
        cur++;
        return parse_number_tok(t, t, 0);
    }

    fprintf(stderr, "%s:%d:%d: error: expected expression\n",
            src_name, t->line, t->col);
    return NULL;
}

/* unary := ("+" | "-") unary | primary（右结合） */
static Node *parse_unary(void) {
    const Token *t = peek();

    if (t->type == T_PLUS) {
        cur++;
        if (expr_depth >= MAX_EXPR_DEPTH) {
            fprintf(stderr, "%s:%d:%d: error: expression nesting too deep (limit %d)\n",
                    src_name, t->line, t->col, MAX_EXPR_DEPTH);
            return NULL;
        }
        expr_depth++;
        Node *sub = parse_unary();
        expr_depth--;
        return sub;
    }

    if (t->type == T_MINUS) {
        cur++;
        if (peek()->type == T_NUMBER) {
            const Token *num = peek();
            cur++;
            return parse_number_tok(t, num, 1);
        }
        if (expr_depth >= MAX_EXPR_DEPTH) {
            fprintf(stderr, "%s:%d:%d: error: expression nesting too deep (limit %d)\n",
                    src_name, t->line, t->col, MAX_EXPR_DEPTH);
            return NULL;
        }
        expr_depth++;
        Node *sub = parse_unary();
        expr_depth--;
        if (!sub) return NULL;
        Node *nd = alloc_node(ND_NEG, t);
        if (!nd) return NULL;
        nd->lhs = sub;
        return nd;
    }

    return parse_primary();
}

/* mul := unary ( ("*" | "/" | "%") unary )* */
static Node *parse_mul(void) {
    Node *lhs = parse_unary();
    if (!lhs) return NULL;

    while (peek()->type == T_STAR || peek()->type == T_SLASH || peek()->type == T_PERCENT) {
        const Token *op = peek();
        cur++;
        Node *rhs = parse_unary();
        if (!rhs) return NULL;
        NodeKind k = (op->type == T_STAR) ? ND_MUL :
                     (op->type == T_SLASH) ? ND_DIV : ND_MOD;
        lhs = new_binary(k, op, lhs, rhs);
        if (!lhs) return NULL;
    }
    return lhs;
}

/* add := mul ( ("+" | "-") mul )* */
static Node *parse_add(void) {
    Node *lhs = parse_mul();
    if (!lhs) return NULL;

    while (peek()->type == T_PLUS || peek()->type == T_MINUS) {
        const Token *op = peek();
        cur++;
        Node *rhs = parse_mul();
        if (!rhs) return NULL;
        NodeKind k = (op->type == T_PLUS) ? ND_ADD : ND_SUB;
        lhs = new_binary(k, op, lhs, rhs);
        if (!lhs) return NULL;
    }
    return lhs;
}

/* relational := add ( ("<" | "<=" | ">" | ">=") add )* */
static Node *parse_relational(void) {
    Node *lhs = parse_add();
    if (!lhs) return NULL;

    while (peek()->type == T_LT || peek()->type == T_LE ||
           peek()->type == T_GT || peek()->type == T_GE) {
        const Token *op = peek();
        cur++;
        Node *rhs = parse_add();
        if (!rhs) return NULL;
        NodeKind k;
        if (op->type == T_LT) k = ND_LT;
        else if (op->type == T_LE) k = ND_LE;
        else if (op->type == T_GT) k = ND_GT;
        else k = ND_GE;
        lhs = new_binary(k, op, lhs, rhs);
        if (!lhs) return NULL;
    }
    return lhs;
}

/* equality := relational ( ("==" | "!=") relational )* */
static Node *parse_equality(void) {
    Node *lhs = parse_relational();
    if (!lhs) return NULL;

    while (peek()->type == T_EQ || peek()->type == T_NE) {
        const Token *op = peek();
        cur++;
        Node *rhs = parse_relational();
        if (!rhs) return NULL;
        NodeKind k = (op->type == T_EQ) ? ND_EQ : ND_NE;
        lhs = new_binary(k, op, lhs, rhs);
        if (!lhs) return NULL;
    }
    return lhs;
}

/* expr := equality（带递归深度上限防护，防深层括号撑爆 xv6 小栈） */
static Node *parse_expr(void) {
    const Token *t = peek();
    if (expr_depth >= MAX_EXPR_DEPTH) {
        fprintf(stderr, "%s:%d:%d: error: expression nesting too deep (limit %d)\n",
                src_name, t->line, t->col, MAX_EXPR_DEPTH);
        return NULL;
    }
    expr_depth++;
    Node *nd = parse_equality();
    expr_depth--;
    return nd;
}

Node *parse_program(void) {
    cur = 0;
    expr_depth = 0;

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
