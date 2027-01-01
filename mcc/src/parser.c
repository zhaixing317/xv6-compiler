/* 层 5：递归下降语法分析 —— 支持多函数定义、形参、函数调用与递归 */
#include "mcc.h"

Node nodes[MAX_NODES];
int nnode = 0;

static int cur = 0;
static int expr_depth = 0;
static int stmt_depth = 0;

typedef struct {
    const char *name;
    int name_len;
    int offset;        /* 相对 s0 往下的字节数：24, 32, ... */
} LocalVar;

static LocalVar locals[MAX_LOCALS];
static int nlocal = 0;

typedef struct {
    const char *name;
    int name_len;
} FuncEntry;

static FuncEntry funcs[MAX_FUNCS];
static int nfunc = 0;

static Node *parse_expr(void);
static Node *parse_stmt(void);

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
    nd->offset = 0;
    nd->lhs = NULL;
    nd->rhs = NULL;
    nd->next = NULL;
    nd->cond = NULL;
    nd->then = NULL;
    nd->els = NULL;
    nd->init = NULL;
    nd->inc = NULL;
    return nd;
}

static int name_eq(const char *a, int alen, const char *b, int blen) {
    if (alen != blen) return 0;
    for (int i = 0; i < alen; i++) {
        if (a[i] != b[i]) return 0;
    }
    return 1;
}

static const LocalVar *find_local(const char *name, int len) {
    for (int i = 0; i < nlocal; i++) {
        if (name_eq(locals[i].name, locals[i].name_len, name, len)) {
            return &locals[i];
        }
    }
    return NULL;
}

static const LocalVar *add_local(const Token *id) {
    if (find_local(id->start, id->len)) {
        fprintf(stderr, "%s:%d:%d: error: redefinition of variable '%s'\n",
                src_name, id->line, id->col, slice_cstr(id->start, id->len));
        return NULL;
    }
    if (nlocal >= MAX_LOCALS) {
        fprintf(stderr, "%s:%d:%d: error: too many local variables (limit %d)\n",
                src_name, id->line, id->col, MAX_LOCALS);
        return NULL;
    }
    LocalVar *lv = &locals[nlocal];
    lv->name = id->start;
    lv->name_len = id->len;
    lv->offset = 16 + (nlocal + 1) * 8;
    nlocal++;
    return lv;
}

static int find_func(const char *name, int len) {
    for (int i = 0; i < nfunc; i++) {
        if (name_eq(funcs[i].name, funcs[i].name_len, name, len)) {
            return 1;
        }
    }
    return 0;
}

static int add_func(const Token *fn_tok) {
    if (find_func(fn_tok->start, fn_tok->len)) {
        fprintf(stderr, "%s:%d:%d: error: redefinition of function '%s'\n",
                src_name, fn_tok->line, fn_tok->col, slice_cstr(fn_tok->start, fn_tok->len));
        return 0;
    }
    if (nfunc >= MAX_FUNCS) {
        fprintf(stderr, "%s:%d:%d: error: too many functions (limit %d)\n",
                src_name, fn_tok->line, fn_tok->col, MAX_FUNCS);
        return 0;
    }
    funcs[nfunc].name = fn_tok->start;
    funcs[nfunc].name_len = fn_tok->len;
    nfunc++;
    return 1;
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

/* primary := NUMBER | IDENT | "(" expr ")" */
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

    if (t->type == T_IDENT) {
        cur++;
        if (peek()->type == T_LPAREN) {
            cur++;
            Node *arg_head = NULL;
            Node *arg_tail = NULL;
            int argc = 0;
            if (peek()->type != T_RPAREN) {
                for (;;) {
                    Node *arg = parse_expr();
                    if (!arg) return NULL;
                    if (argc >= MAX_PARAMS) {
                        fprintf(stderr, "%s:%d:%d: error: too many call arguments (limit %d)\n",
                                src_name, arg->line, arg->col, MAX_PARAMS);
                        return NULL;
                    }
                    arg->next = NULL;
                    if (!arg_head) {
                        arg_head = arg;
                        arg_tail = arg;
                    } else {
                        arg_tail->next = arg;
                        arg_tail = arg;
                    }
                    argc++;
                    if (peek()->type == T_COMMA) {
                        cur++;
                        continue;
                    }
                    break;
                }
            }
            if (!expect(T_RPAREN, "')'")) return NULL;
            Node *nd = alloc_node(ND_CALL, t);
            if (!nd) return NULL;
            nd->name = t->start;
            nd->name_len = t->len;
            nd->val = argc;
            nd->lhs = arg_head;
            return nd;
        }
        const LocalVar *lv = find_local(t->start, t->len);
        if (!lv) {
            fprintf(stderr, "%s:%d:%d: error: undeclared variable '%s'\n",
                    src_name, t->line, t->col, slice_cstr(t->start, t->len));
            return NULL;
        }
        Node *nd = alloc_node(ND_VAR, t);
        if (!nd) return NULL;
        nd->name = t->start;
        nd->name_len = t->len;
        nd->offset = lv->offset;
        return nd;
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

/* assign := equality ( "=" assign )?（右结合，左值必须是变量） */
static Node *parse_assign(void) {
    Node *lhs = parse_equality();
    if (!lhs) return NULL;

    if (peek()->type == T_ASSIGN) {
        const Token *op = peek();
        cur++;
        if (lhs->kind != ND_VAR) {
            fprintf(stderr, "%s:%d:%d: error: left-hand side of assignment must be a variable\n",
                    src_name, op->line, op->col);
            return NULL;
        }
        if (expr_depth >= MAX_EXPR_DEPTH) {
            fprintf(stderr, "%s:%d:%d: error: expression nesting too deep (limit %d)\n",
                    src_name, op->line, op->col, MAX_EXPR_DEPTH);
            return NULL;
        }
        expr_depth++;
        Node *rhs = parse_assign();
        expr_depth--;
        if (!rhs) return NULL;
        return new_binary(ND_ASSIGN, op, lhs, rhs);
    }

    return lhs;
}

/* expr := assign（带递归深度上限防护，防深层括号撑爆 xv6 小栈） */
static Node *parse_expr(void) {
    const Token *t = peek();
    if (expr_depth >= MAX_EXPR_DEPTH) {
        fprintf(stderr, "%s:%d:%d: error: expression nesting too deep (limit %d)\n",
                src_name, t->line, t->col, MAX_EXPR_DEPTH);
        return NULL;
    }
    expr_depth++;
    Node *nd = parse_assign();
    expr_depth--;
    return nd;
}

/* stmt := ";" | "{" stmt* "}" | "int" IDENT ["=" expr] ";" | "return" expr ";"
         | "if" "(" expr ")" stmt [ "else" stmt ]
         | "while" "(" expr ")" stmt
         | "for" "(" [expr] ";" [expr] ";" [expr] ")" stmt
         | expr ";" */
static Node *parse_stmt_inner(void) {
    const Token *t = peek();

    if (t->type == T_SEMI) {
        cur++;
        return alloc_node(ND_EMPTY, t);
    }

    if (t->type == T_LBRACE) {
        cur++;
        Node *head = NULL;
        Node *tail = NULL;
        while (peek()->type != T_RBRACE && peek()->type != T_EOF) {
            Node *s = parse_stmt();
            if (!s) return NULL;
            if (!head) {
                head = s;
                tail = s;
            } else {
                tail->next = s;
                tail = s;
            }
        }
        if (!expect(T_RBRACE, "'}'")) return NULL;
        Node *blk = alloc_node(ND_BLOCK, t);
        if (!blk) return NULL;
        blk->lhs = head;
        return blk;
    }

    if (t->type == T_KW_IF) {
        cur++;
        if (!expect(T_LPAREN, "'('")) return NULL;
        Node *cond = parse_expr();
        if (!cond) return NULL;
        if (!expect(T_RPAREN, "')'")) return NULL;
        Node *then_st = parse_stmt();
        if (!then_st) return NULL;
        Node *els_st = NULL;
        if (peek()->type == T_KW_ELSE) {
            cur++;
            els_st = parse_stmt();
            if (!els_st) return NULL;
        }
        Node *nd = alloc_node(ND_IF, t);
        if (!nd) return NULL;
        nd->cond = cond;
        nd->then = then_st;
        nd->els = els_st;
        return nd;
    }

    if (t->type == T_KW_WHILE) {
        cur++;
        if (!expect(T_LPAREN, "'('")) return NULL;
        Node *cond = parse_expr();
        if (!cond) return NULL;
        if (!expect(T_RPAREN, "')'")) return NULL;
        Node *body = parse_stmt();
        if (!body) return NULL;
        Node *nd = alloc_node(ND_WHILE, t);
        if (!nd) return NULL;
        nd->cond = cond;
        nd->then = body;
        return nd;
    }

    if (t->type == T_KW_FOR) {
        cur++;
        if (!expect(T_LPAREN, "'('")) return NULL;
        Node *init = NULL;
        Node *cond = NULL;
        Node *inc = NULL;
        if (peek()->type != T_SEMI) {
            init = parse_expr();
            if (!init) return NULL;
        }
        if (!expect(T_SEMI, "';'")) return NULL;
        if (peek()->type != T_SEMI) {
            cond = parse_expr();
            if (!cond) return NULL;
        }
        if (!expect(T_SEMI, "';'")) return NULL;
        if (peek()->type != T_RPAREN) {
            inc = parse_expr();
            if (!inc) return NULL;
        }
        if (!expect(T_RPAREN, "')'")) return NULL;
        Node *body = parse_stmt();
        if (!body) return NULL;
        Node *nd = alloc_node(ND_FOR, t);
        if (!nd) return NULL;
        nd->init = init;
        nd->cond = cond;
        nd->inc = inc;
        nd->then = body;
        return nd;
    }

    if (t->type == T_KW_INT) {
        cur++;
        const Token *id = expect(T_IDENT, "variable name");
        if (!id) return NULL;
        if (find_local(id->start, id->len)) {
            fprintf(stderr, "%s:%d:%d: error: redefinition of variable '%s'\n",
                    src_name, id->line, id->col, slice_cstr(id->start, id->len));
            return NULL;
        }

        Node *rhs = NULL;
        const Token *eq_tok = NULL;
        if (peek()->type == T_ASSIGN) {
            eq_tok = peek();
            cur++;
            rhs = parse_expr();
            if (!rhs) return NULL;
        }
        if (!expect(T_SEMI, "';'")) return NULL;

        const LocalVar *lv = add_local(id);
        if (!lv) return NULL;

        if (!rhs) {
            return alloc_node(ND_EMPTY, t);
        }

        Node *var_nd = alloc_node(ND_VAR, id);
        if (!var_nd) return NULL;
        var_nd->name = id->start;
        var_nd->name_len = id->len;
        var_nd->offset = lv->offset;

        Node *assign_nd = new_binary(ND_ASSIGN, eq_tok, var_nd, rhs);
        if (!assign_nd) return NULL;

        Node *st = alloc_node(ND_EXPR_STMT, t);
        if (!st) return NULL;
        st->lhs = assign_nd;
        return st;
    }

    if (t->type == T_KW_RETURN) {
        cur++;
        Node *expr = parse_expr();
        if (!expr) return NULL;
        if (!expect(T_SEMI, "';'")) return NULL;
        Node *ret_nd = alloc_node(ND_RETURN, t);
        if (!ret_nd) return NULL;
        ret_nd->lhs = expr;
        return ret_nd;
    }

    Node *expr = parse_expr();
    if (!expr) return NULL;
    if (!expect(T_SEMI, "';'")) return NULL;
    Node *st = alloc_node(ND_EXPR_STMT, t);
    if (!st) return NULL;
    st->lhs = expr;
    return st;
}

/* 统一包装语句嵌套深度上限，确保任何错误早退都不会漏减 stmt_depth */
static Node *parse_stmt(void) {
    const Token *t = peek();
    if (stmt_depth >= MAX_STMT_DEPTH) {
        fprintf(stderr, "%s:%d:%d: error: statement nesting too deep (limit %d)\n",
                src_name, t->line, t->col, MAX_STMT_DEPTH);
        return NULL;
    }
    stmt_depth++;
    Node *nd = parse_stmt_inner();
    stmt_depth--;
    return nd;
}

static Node *parse_func(void) {
    nlocal = 0;

    if (!expect(T_KW_INT, "'int'")) return NULL;
    const Token *fn_tok = expect(T_IDENT, "function name");
    if (!fn_tok) return NULL;
    if (!add_func(fn_tok)) return NULL;
    if (!expect(T_LPAREN, "'('")) return NULL;

    int nparam = 0;
    if (peek()->type != T_RPAREN) {
        for (;;) {
            if (!expect(T_KW_INT, "'int'")) return NULL;
            const Token *pid = expect(T_IDENT, "parameter name");
            if (!pid) return NULL;
            if (nparam >= MAX_PARAMS) {
                fprintf(stderr, "%s:%d:%d: error: too many parameters (limit %d)\n",
                        src_name, pid->line, pid->col, MAX_PARAMS);
                return NULL;
            }
            if (!add_local(pid)) return NULL;
            nparam++;
            if (peek()->type == T_COMMA) {
                cur++;
                continue;
            }
            break;
        }
    }
    if (!expect(T_RPAREN, "')'")) return NULL;
    if (!expect(T_LBRACE, "'{'")) return NULL;

    Node *head = NULL;
    Node *tail = NULL;
    while (peek()->type != T_RBRACE && peek()->type != T_EOF) {
        Node *st = parse_stmt();
        if (!st) return NULL;
        if (!head) {
            head = st;
            tail = st;
        } else {
            tail->next = st;
            tail = st;
        }
    }

    if (!expect(T_RBRACE, "'}'")) return NULL;

    int frame_size = ((16 + nlocal * 8) + 15) & ~15;
    if (frame_size > 2047) {
        fprintf(stderr, "%s:%d:%d: error: stack frame size %d exceeds RV64 addi limit (2047)\n",
                src_name, fn_tok->line, fn_tok->col, frame_size);
        return NULL;
    }

    Node *fn_nd = alloc_node(ND_FUNC, fn_tok);
    if (!fn_nd) return NULL;
    fn_nd->name = fn_tok->start;
    fn_nd->name_len = fn_tok->len;
    fn_nd->val = nparam;
    fn_nd->offset = frame_size;
    fn_nd->lhs = head;
    return fn_nd;
}

Node *parse_program(void) {
    cur = 0;
    expr_depth = 0;
    stmt_depth = 0;
    nlocal = 0;
    nfunc = 0;

    if (peek()->type == T_EOF) {
        expect(T_KW_INT, "'int'");
        return NULL;
    }

    Node *fn_head = NULL;
    Node *fn_tail = NULL;
    while (peek()->type != T_EOF) {
        Node *fn = parse_func();
        if (!fn) return NULL;
        if (!fn_head) {
            fn_head = fn;
            fn_tail = fn;
        } else {
            fn_tail->next = fn;
            fn_tail = fn;
        }
    }
    return fn_head;
}
