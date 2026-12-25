/* 层2：词法分析 —— 把 .s 源码扫成 token 数组 */
#include "masm.h"

Token toks[MAX_TOKENS];
int ntok = 0;

/* token 类型名，供打印验证 */
static const char *type_name(TokType t) {
    switch (t) {
        case T_IDENT:  return "IDENT";
        case T_DIRECT: return "DIRECT";
        case T_NUMBER: return "NUMBER";
        case T_COMMA:  return "COMMA";
        case T_LPAREN: return "LPAREN";
        case T_RPAREN: return "RPAREN";
        case T_COLON:  return "COLON";
    }
    return "?";
}

/* AI 初稿（直接修改）：日志格式化辅助（宿主与 xv6 共用，避开 xv6 不支持的 %.*s / 宽度修饰 / %08x）。
 * 内部 8 个 128 字节槽位轮转：每次调用领独立一格并补 '\0'，源串 s 只读不改。
 * 安全不变量：单次 printf 中同时用到的 slice_cstr/hex8_str 总数必须 <= 8（当前源码单次最多 5 个），
 * 这样无论函数实参求值顺序如何，各参数都落在不同槽位、不会互相覆盖。 */
#define LOG_SLOTS 8
#define LOG_SLOT_BYTES 128
static char log_slots[LOG_SLOTS][LOG_SLOT_BYTES];
static int log_slot_cur = 0;

static char *next_log_slot(void) {
    char *p = log_slots[log_slot_cur];
    log_slot_cur = (log_slot_cur + 1) % LOG_SLOTS;   /* 0..7 循环，初值 0 且每次加 1 取模，恒在界内 */
    return p;
}

char *slice_cstr(const char *s, int len) {
    char *dst = next_log_slot();
    int n = 0;
    if (s && len > 0) {
        n = (len < LOG_SLOT_BYTES - 1) ? len : (LOG_SLOT_BYTES - 1);   /* 先收敛到 1..127 再写 */
        for (int i = 0; i < n; i++) dst[i] = s[i];
    }
    dst[n] = '\0';   /* n ∈ [0,127]，必落在 dst[0..127] 内 */
    return dst;
}

char *hex8_str(unsigned int w) {
    static const char hd[] = "0123456789abcdef";
    char *dst = next_log_slot();
    for (int i = 7; i >= 0; i--) {
        dst[i] = hd[w & 0xFu];   /* w 为无符号数，移位量 4 < 32；w&0xF 落在 0..15 表内 */
        w >>= 4;
    }
    dst[8] = '\0';
    return dst;
}

/* 打印整个 token 流，第 2 层验收用 */
void dump_tokens(void) {
    for (int i = 0; i < ntok; i++) {
        Token *t = &toks[i];
        printf("%s %s @%d:%d\n", type_name(t->type), slice_cstr(t->start, t->len), t->line, t->col);
    }
}

/* 游标扫描：把 src 扫成 token 数组。成功返回 0，词法错误返回 1。
 * src 由调用方持有并负责释放，本函数不释放。 */
int tokenize(const char *src, long n) {
    /* 计数器 ntok/nsym 由入口层在调本函数前按"每份新源文件"统一清零（红线 3），此处不清 */
    int pos = 0, line = 1, col = 1;

    while (pos < n) {
        char c = src[pos];
        Token t;
        t.start = src + pos;
        t.line = line;
        t.col = col;

        /* 先处理换行 \n（唯一递增行号并复位列号）；其余空白（含 CRLF 的 \r、空格、\t 等）由 isspace 跳过 */
        if (c == '\n') { line++; col = 1; pos++; continue; }
        if (isspace((unsigned char)c)) { pos++; col++; continue; }
        if (c == '#') {
            while (pos < n && src[pos] != '\n') pos++;
            continue;
        }
        if (isalpha((unsigned char)c) || c == '_') {
            t.type = T_IDENT;
            int s = pos;
            while (pos < n && (isalnum((unsigned char)src[pos]) || src[pos] == '_'))
                pos++;
            t.len = pos - s;
        } else if (isdigit((unsigned char)c) ||
                   (c == '-' && pos + 1 < n && isdigit((unsigned char)src[pos + 1]))) {
            t.type = T_NUMBER;
            int s = pos;
            if (c == '-') pos++;
            /* src[pos] 已由外层 pos < n 或上方 pos + 1 < n 保证不越界；读 src[pos + 1] 前仍需先判 pos + 1 < n */
            if (src[pos] == '0' && pos + 1 < n && (src[pos + 1] == 'x' || src[pos + 1] == 'X')) {
                pos += 2;
                int hs = pos;
                while (pos < n && isxdigit((unsigned char)src[pos])) pos++;
                if (pos == hs) {
                    fprintf(stderr, "%s:%d:%d: error: hex literal requires at least one digit after 0x\n",
                            src_name, line, t.col);
                    return 1;
                }
            } else {
                while (pos < n && isdigit((unsigned char)src[pos])) pos++;
            }
            t.len = pos - s;
        } else if (c == '-') {
            fprintf(stderr, "%s:%d:%d: error: '-' not followed by a digit\n", src_name, line, col);
            return 1;
        } else if (c == ',') { t.type = T_COMMA;  t.len = 1; pos++; }
        else if (c == '(') { t.type = T_LPAREN; t.len = 1; pos++; }
        else if (c == ')') { t.type = T_RPAREN; t.len = 1; pos++; }
        else if (c == ':') { t.type = T_COLON;  t.len = 1; pos++; }
        else if (c == '.') {
            t.type = T_DIRECT;
            int s = pos;
            pos++;
            while (pos < n && (isalnum((unsigned char)src[pos]) || src[pos] == '_'))
                pos++;
            t.len = pos - s;
        } else {
            fprintf(stderr, "%s:%d:%d: error: illegal character '%c'\n", src_name, line, col, c);
            return 1;
        }

        col += t.len;
        /* 先判后写：ntok 既是已存个数也是下一个写入下标，合法下标须满足 ntok < MAX_TOKENS */
        if (ntok >= MAX_TOKENS) {
            fprintf(stderr, "%s:%d:%d: error: too many tokens (limit %d)\n",
                    src_name, t.line, t.col, MAX_TOKENS);
            return 1;
        }
        toks[ntok++] = t;
    }
    return 0;
}
