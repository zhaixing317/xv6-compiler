/* 层 5：词法分析 —— 将 C 源码切分为 token 流，末尾追加 T_EOF */
#include "mcc.h"

Token toks[MAX_TOKENS];
int ntok = 0;

/* 日志/报错切片安全转 C 字符串（8 槽 × 128 字节轮转，兼容 xv6 printf 白名单） */
#define LOG_SLOTS 8
#define LOG_SLOT_BYTES 128
static char log_slots[LOG_SLOTS][LOG_SLOT_BYTES];
static int log_slot_cur = 0;

char *slice_cstr(const char *s, int len) {
    char *dst = log_slots[log_slot_cur];
    log_slot_cur = (log_slot_cur + 1) % LOG_SLOTS;
    int n = 0;
    if (s && len > 0) {
        n = (len < LOG_SLOT_BYTES - 1) ? len : (LOG_SLOT_BYTES - 1);
        for (int i = 0; i < n; i++) dst[i] = s[i];
    }
    dst[n] = '\0';
    return dst;
}

static int slice_eq(const char *s, int len, const char *lit) {
    int i = 0;
    while (lit[i] != '\0') {
        if (i >= len || s[i] != lit[i]) return 0;
        i++;
    }
    return i == len;
}

static int push_tok(TokType type, const char *start, int len, int line, int col) {
    if (ntok >= MAX_TOKENS) {
        fprintf(stderr, "%s:%d:%d: error: too many tokens (limit %d)\n",
                src_name, line, col, MAX_TOKENS);
        return 1;
    }
    toks[ntok].type = type;
    toks[ntok].start = start;
    toks[ntok].len = len;
    toks[ntok].line = line;
    toks[ntok].col = col;
    ntok++;
    return 0;
}

int tokenize(const char *src, long n) {
    long pos = 0;
    int line = 1, col = 1;

    while (pos < n) {
        char c = src[pos];

        if (c == '\n') { line++; col = 1; pos++; continue; }
        if (isspace((unsigned char)c)) { pos++; col++; continue; }

        /* 单行注释 // ... */
        if (c == '/' && pos + 1 < n && src[pos + 1] == '/') {
            pos += 2;
            col += 2;
            while (pos < n && src[pos] != '\n') { pos++; col++; }
            continue;
        }

        /* 块注释 / * ... * / */
        if (c == '/' && pos + 1 < n && src[pos + 1] == '*') {
            int start_line = line, start_col = col;
            pos += 2;
            col += 2;
            int closed = 0;
            while (pos + 1 < n) {
                if (src[pos] == '*' && src[pos + 1] == '/') {
                    pos += 2;
                    col += 2;
                    closed = 1;
                    break;
                }
                if (src[pos] == '\n') { line++; col = 1; pos++; }
                else { pos++; col++; }
            }
            if (!closed) {
                fprintf(stderr, "%s:%d:%d: error: unterminated block comment\n",
                        src_name, start_line, start_col);
                return 1;
            }
            continue;
        }

        if (isalpha((unsigned char)c) || c == '_') {
            long s = pos;
            int start_col = col;
            while (pos < n && (isalnum((unsigned char)src[pos]) || src[pos] == '_')) {
                pos++;
                col++;
            }
            int len = (int)(pos - s);
            TokType ty = T_IDENT;
            if (slice_eq(src + s, len, "int")) ty = T_KW_INT;
            else if (slice_eq(src + s, len, "return")) ty = T_KW_RETURN;
            else if (slice_eq(src + s, len, "if")) ty = T_KW_IF;
            else if (slice_eq(src + s, len, "else")) ty = T_KW_ELSE;
            else if (slice_eq(src + s, len, "while")) ty = T_KW_WHILE;
            else if (slice_eq(src + s, len, "for")) ty = T_KW_FOR;
            if (push_tok(ty, src + s, len, line, start_col)) return 1;
            continue;
        }

        if (isdigit((unsigned char)c)) {
            long s = pos;
            int start_col = col;
            while (pos < n && isdigit((unsigned char)src[pos])) {
                pos++;
                col++;
            }
            if (push_tok(T_NUMBER, src + s, (int)(pos - s), line, start_col)) return 1;
            continue;
        }

        /* 双字符比较运算符：最长匹配，先判 pos + 1 < n 防越界读 */
        if (pos + 1 < n) {
            TokType two = T_EOF;
            char c2 = src[pos + 1];
            if (c == '=' && c2 == '=') two = T_EQ;
            else if (c == '!' && c2 == '=') two = T_NE;
            else if (c == '<' && c2 == '=') two = T_LE;
            else if (c == '>' && c2 == '=') two = T_GE;

            if (two != T_EOF) {
                if (push_tok(two, src + pos, 2, line, col)) return 1;
                pos += 2;
                col += 2;
                continue;
            }
        }

        TokType sym = T_EOF;
        if (c == '(') sym = T_LPAREN;
        else if (c == ')') sym = T_RPAREN;
        else if (c == '{') sym = T_LBRACE;
        else if (c == '}') sym = T_RBRACE;
        else if (c == ';') sym = T_SEMI;
        else if (c == ',') sym = T_COMMA;
        else if (c == '+') sym = T_PLUS;
        else if (c == '-') sym = T_MINUS;
        else if (c == '*') sym = T_STAR;
        else if (c == '/') sym = T_SLASH;
        else if (c == '%') sym = T_PERCENT;
        else if (c == '<') sym = T_LT;
        else if (c == '>') sym = T_GT;
        else if (c == '=') sym = T_ASSIGN;

        if (sym != T_EOF) {
            if (push_tok(sym, src + pos, 1, line, col)) return 1;
            pos++;
            col++;
            continue;
        }

        fprintf(stderr, "%s:%d:%d: error: unexpected character '%c'\n",
                src_name, line, col, c);
        return 1;
    }

    return push_tok(T_EOF, src + n, 0, line, col);
}
