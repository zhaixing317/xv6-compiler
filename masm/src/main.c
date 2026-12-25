/* masm 主流程：读文件 → 统一初始化 → 词法 → 两遍扫描 → 编码 → 全部成功后写 ELF */
#include "masm.h"
#ifndef MASM_XV6
#include <string.h>
#else
#include "kernel/stat.h"
#include "kernel/fcntl.h"
#endif

/* 当前输入源文件名（指向 argv[1]，生命周期与 main 相同，供各 pass 报错使用） */
const char *src_name = NULL;

/* ELF 输出内存缓冲区（静态分配不占调用栈，也避免 xv6 小栈溢出）；每次构建前重新初始化 ByteBuf 视图 */
static unsigned char obj_img[65536];

/* AI 初稿（直接修改）：平台文件 IO 薄封装（3 个接口，签名已与用户确认）。
 * 宿主分支沿用原 fopen/fseek/ftell/fread/fwrite 逻辑（二进制模式，保证输出 .o 逐字节不变）；
 * xv6 分支走 open/fstat/read/write/close/unlink 系统调用（open 固定两参数，flags 来自 kernel/fcntl.h）。
 * 缓冲区所有权约定：io_read_all 成功时把 malloc 缓冲交给 *buf_out（调用方 main 负责 free）；
 * 失败时内部自行释放临时缓冲并返回 -1，*buf_out 保持不变（main 的 src 初值 NULL，不会重复释放）。 */
#ifndef MASM_XV6
static void io_perror(const char *what) {
    perror(what);
}

static long io_read_all(const char *path, char **buf_out) {
    FILE *f = fopen(path, "rb");
    if (!f) { io_perror(path); return -1; }
    if (fseek(f, 0, SEEK_END) != 0) { io_perror("fseek"); fclose(f); return -1; }
    long n = ftell(f);
    if (n < 0) { io_perror("ftell"); fclose(f); return -1; }
    if (fseek(f, 0, SEEK_SET) != 0) { io_perror("fseek"); fclose(f); return -1; }

    char *buf = (char *)malloc((size_t)n + 1);   /* 多 1 字节补 '\0' 防御，token 仍按显式长度切片 */
    if (!buf) { io_perror("malloc"); fclose(f); return -1; }
    size_t got = fread(buf, 1, (size_t)n, f);
    int close_err = (fclose(f) != 0);            /* 先记 fclose 结果，句柄在此唯一关闭一次 */
    if (got != (size_t)n || close_err) {
        fprintf(stderr, "%s: error: incomplete read (%lu of %ld bytes)\n",
                path, (unsigned long)got, n);
        free(buf);
        return -1;
    }
    buf[n] = '\0';
    *buf_out = buf;
    return n;
}

static int io_write_all(const char *path, const void *data, size_t len) {
    FILE *out = fopen(path, "wb");
    if (!out) { io_perror(path); return -1; }
    size_t written = fwrite(data, 1, len, out);
    int write_err = (written != len) || ferror(out);
    if (fclose(out) != 0) write_err = 1;         /* fclose 冲刷失败同样视为写盘失败 */
    if (write_err) {
        remove(path);   /* "wb" 已截断旧文件，写失败的残缺文件必须删掉，不冒充合法 .o */
        fprintf(stderr, "%s: error: failed to write output file\n", path);
        return -1;
    }
    return 0;
}
#else
static void io_perror(const char *what) {
    /* xv6 无 errno/strerror，如实报告系统调用失败，不编造原因 */
    fprintf(2, "%s: system call failed\n", what);
}

static long io_read_all(const char *path, char **buf_out) {
    int fd = open(path, O_RDONLY);
    if (fd < 0) { io_perror(path); return -1; }
    struct stat st;
    if (fstat(fd, &st) != 0) { io_perror("fstat"); close(fd); return -1; }
    if (st.size > 0x7fffffffULL) { close(fd); fprintf(2, "%s: error: file too large\n", path); return -1; }
    long n = (long)st.size;

    char *buf = (char *)malloc((unsigned int)(n + 1));   /* xv6 malloc 形参为 uint，前面已验证 n 上界 */
    if (!buf) { io_perror("malloc"); close(fd); return -1; }
    size_t got = 0;
    int read_err = 0;
    while (got < (size_t)n) {
        size_t rem = (size_t)n - got;
        int chunk = (rem > 4096) ? 4096 : (int)rem;      /* 单块上限 4096，转 int 无截断 */
        int r = read(fd, buf + got, chunk);
        if (r <= 0) { read_err = 1; break; }             /* 0 为提前 EOF，<0 为读失败 */
        got += (size_t)r;
    }
    if (close(fd) != 0) read_err = 1;
    if (read_err || got != (size_t)n) {
        fprintf(2, "%s: error: incomplete read (%lu of %ld bytes)\n", path, (unsigned long)got, n);
        free(buf);
        return -1;
    }
    buf[n] = '\0';
    *buf_out = buf;
    return n;
}

static int io_write_all(const char *path, const void *data, size_t len) {
    int fd = open(path, O_WRONLY | O_CREATE | O_TRUNC);  /* O_TRUNC 由 sys_open 对普通文件执行 itrunc */
    if (fd < 0) { io_perror(path); return -1; }
    size_t off = 0;
    int write_err = 0;
    while (off < len) {
        size_t rem = len - off;
        int chunk = (rem > 4096) ? 4096 : (int)rem;
        int w = write(fd, (const char *)data + off, chunk);
        if (w <= 0) { write_err = 1; break; }
        off += (size_t)w;
    }
    if (close(fd) != 0) write_err = 1;
    if (write_err || off != len) {
        unlink(path);   /* xv6 删除文件用 unlink（无 remove） */
        fprintf(2, "%s: error: failed to write output file\n", path);
        return -1;
    }
    return 0;
}
#endif

/* 从输入路径推导输出 .o 路径（纯内存字符串运算，不碰磁盘）。
 * 跨平台规则：目录分隔符同时认 '/' 和 '\\'；只在最后一个分隔符之后的"文件名部分"找扩展名，
 * 防止把目录名里的点（如 v1.0/test）误当扩展名截断；文件名以点开头的隐藏文件（如 .hidden）
 * 若没有第二个点也按无扩展名处理，末尾追加 .o。输入以 ".s" 结尾时替换后缀，无扩展名时追加 ".o"。
 * 返回 malloc 分配的字符串（owner 为调用方 main），失败返回 NULL。 */
static char *derive_obj_name(const char *in_path) {
    size_t n = strlen(in_path);
    const char *base = in_path;                       /* 文件名起点 */
    for (size_t i = 0; i < n; i++) {
        if (in_path[i] == '/' || in_path[i] == '\\')
            base = in_path + i + 1;                   /* 跳过分隔符本身 */
    }
    /* 只在 [base + 1, in_path + n) 内找最后一个 '.'：保证该点属于文件名且不是文件名首字符 */
    const char *dot = NULL;
    for (const char *p = base + 1; p < in_path + n; p++) {
        if (*p == '.') dot = p;
    }
    size_t stem_len = dot ? (size_t)(dot - in_path) : n; /* 主干长度（含目录前缀） */
    char *out = (char *)malloc(stem_len + 3);          /* 主干 + '.' + 'o' + '\0' */
    if (!out) return NULL;
    memcpy(out, in_path, stem_len);
    out[stem_len] = '.';
    out[stem_len + 1] = 'o';
    out[stem_len + 2] = '\0';
    return out;
}

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file.s>\n", argv[0]);
        return 1;
    }
    src_name = argv[1];

    /* 统一出口清理：所有失败路径 goto cleanup，保证每块 malloc 内存只释放一次（文件句柄已在薄封装内关闭） */
    int rc = 1;
    char *src = NULL;
    char *out_path = NULL;

    /* 1. 读入源文件：经薄封装读入 malloc 缓冲，成功返回实读字节数(>=0)，失败返回 -1 */
    long n = io_read_all(argv[1], &src);
    if (n < 0 || !src) goto cleanup;

    /* 2. 推导输出文件名（此时绝不 fopen 输出路径："wb" 会立刻创建或清空文件） */
    out_path = derive_obj_name(argv[1]);
    if (!out_path) { io_perror("malloc"); goto cleanup; }

    /* 3. 红线 3：每份新源文件开始词法分析前统一清零各表计数；同一文件 pass1→2→3 之间绝不清零 */
    ntok = 0;
    nsym = 0;
    ncode = 0;   /* 机器码字节数随新文件一并清零（红线 3：同一文件各 pass 之间绝不清零） */
    nreloc = 0;  /* 重定位账本条数随新文件一并清零 */

    /* 4. 依次执行各 pass；任一阶段报错返回非 0，立刻跳 cleanup，不碰输出文件 */
    if (tokenize(src, n)) goto cleanup;
    dump_tokens();
    if (pass1()) goto cleanup;
    if (pass2()) goto cleanup;
    if (pass3()) goto cleanup;

    /* 5. 先在内存里完整构建 ELF 字节，确认零溢出后，再打开文件一次性写盘（main 独占所有文件 IO） */
    ByteBuf img = { obj_img, sizeof(obj_img), 0, 0 };
    if (elf_build_object(&img) != 0) {
        fprintf(stderr, "%s: error: ELF image exceeds memory buffer (%lu bytes)\n",
                out_path, (unsigned long)sizeof(obj_img));
        goto cleanup;
    }

    if (io_write_all(out_path, img.data, img.len) != 0) goto cleanup;

    printf("\nwrote %s (.text=%d bytes, total=%lu bytes)\n", out_path, ncode, (unsigned long)img.len);
    rc = 0;

cleanup:
    free(src);
    src = NULL;
    free(out_path);
    out_path = NULL;
    return rc;
}
