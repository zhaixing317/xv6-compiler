/* mcc 入口 —— 负责 CLI、薄 IO 封装、输出名推导与串联各阶段 */
#include "mcc.h"

#ifdef MCC_XV6
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#endif

const char *src_name = NULL;

/* 静态输出缓冲：放 .bss 不占 xv6 用户栈 */
static char asm_buf[MAX_OUT];

/* 平台薄封装 1：错误提示 */
static void io_perror(const char *what) {
#ifdef MCC_XV6
    fprintf(stderr, "%s: I/O error\n", what ? what : "io");
#else
    perror(what);
#endif
}

/* 平台薄封装 2：完整读入文件到 malloc 缓冲，成功返回字节数，失败内部释放并返回 -1 */
static long io_read_all(const char *path, char **buf_out) {
    *buf_out = NULL;
#ifdef MCC_XV6
    int fd = open(path, O_RDONLY);
    if (fd < 0) { io_perror(path); return -1; }
    struct stat st;
    if (fstat(fd, &st) < 0) { io_perror(path); close(fd); return -1; }
    long n = (long)st.size;
    if (n < 0) { io_perror(path); close(fd); return -1; }
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { io_perror("malloc"); close(fd); return -1; }
    long got = 0;
    while (got < n) {
        int r = read(fd, buf + got, (int)(n - got));
        if (r <= 0) {
            io_perror(path);
            free(buf);
            close(fd);
            return -1;
        }
        got += r;
    }
    close(fd);
    buf[n] = '\0';
    *buf_out = buf;
    return n;
#else
    FILE *fp = fopen(path, "rb");
    if (!fp) { io_perror(path); return -1; }
    if (fseek(fp, 0, SEEK_END) != 0) { io_perror(path); fclose(fp); return -1; }
    long n = ftell(fp);
    if (n < 0) { io_perror(path); fclose(fp); return -1; }
    if (fseek(fp, 0, SEEK_SET) != 0) { io_perror(path); fclose(fp); return -1; }
    char *buf = (char *)malloc((size_t)n + 1);
    if (!buf) { io_perror("malloc"); fclose(fp); return -1; }
    if (n > 0 && fread(buf, 1, (size_t)n, fp) != (size_t)n) {
        io_perror(path);
        free(buf);
        fclose(fp);
        return -1;
    }
    fclose(fp);
    buf[n] = '\0';
    *buf_out = buf;
    return n;
#endif
}

/* 平台薄封装 3：一次性写出内存缓冲，失败删除残缺文件返回 -1 */
static int io_write_all(const char *path, const void *data, size_t len) {
#ifdef MCC_XV6
    int fd = open(path, O_WRONLY | O_CREATE | O_TRUNC);
    if (fd < 0) { io_perror(path); return -1; }
    const char *p = (const char *)data;
    size_t sent = 0;
    while (sent < len) {
        int w = write(fd, p + sent, (int)(len - sent));
        if (w <= 0) {
            io_perror(path);
            close(fd);
            unlink(path);
            return -1;
        }
        sent += (size_t)w;
    }
    close(fd);
    return 0;
#else
    FILE *fp = fopen(path, "wb");
    if (!fp) { io_perror(path); return -1; }
    if (len > 0 && fwrite(data, 1, len, fp) != len) {
        io_perror(path);
        fclose(fp);
        remove(path);
        return -1;
    }
    if (fclose(fp) != 0) {
        io_perror(path);
        remove(path);
        return -1;
    }
    return 0;
#endif
}

/* 推导输出汇编名：仅在内存拼接字符串，绝不提前打开或清空输出文件 */
static char *derive_asm_name(const char *in_path) {
    size_t len = strlen(in_path);
    size_t last_sep = 0;
    int has_sep = 0;
    for (size_t i = 0; i < len; i++) {
        if (in_path[i] == '/' || in_path[i] == '\\') {
            last_sep = i;
            has_sep = 1;
        }
    }
    size_t base_start = has_sep ? (last_sep + 1) : 0;
    size_t dot_pos = len;
    for (size_t i = len; i > base_start; i--) {
        if (in_path[i - 1] == '.') {
            dot_pos = i - 1;
            break;
        }
    }
    size_t stem_len = (dot_pos > base_start) ? dot_pos : len;
    char *out = (char *)malloc(stem_len + 3);
    if (!out) return NULL;
    memcpy(out, in_path, stem_len);
    out[stem_len] = '.';
    out[stem_len + 1] = 's';
    out[stem_len + 2] = '\0';
    return out;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file.c>\n", argv[0]);
        return 1;
    }
    src_name = argv[1];

    int rc = 1;
    char *src = NULL;
    char *out_path = NULL;

    long n = io_read_all(argv[1], &src);
    if (n < 0 || !src) goto cleanup;

    out_path = derive_asm_name(argv[1]);
    if (!out_path) { io_perror("malloc"); goto cleanup; }

    /* 每份新源文件统一清零计数 */
    ntok = 0;
    nnode = 0;

    if (tokenize(src, n) != 0) goto cleanup;
    Node *root = parse_program();
    if (!root) goto cleanup;

    OutBuf ob = { asm_buf, sizeof(asm_buf), 0, 0 };
    if (codegen_program(root, &ob) != 0) {
        fprintf(stderr, "%s: error: output assembly buffer overflow (%lu bytes)\n",
                out_path, (unsigned long)sizeof(asm_buf));
        goto cleanup;
    }

    if (io_write_all(out_path, ob.data, ob.len) != 0) goto cleanup;

    printf("wrote %s (%lu bytes)\n", out_path, (unsigned long)ob.len);
    rc = 0;

cleanup:
    free(src);
    src = NULL;
    free(out_path);
    out_path = NULL;
    return rc;
}
