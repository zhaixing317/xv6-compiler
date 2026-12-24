/* masm 主流程：读文件 → 统一初始化 → 词法 → 两遍扫描 → 编码 → 全部成功后写 ELF */
#include "masm.h"
#include <string.h>

/* 当前输入源文件名（指向 argv[1]，生命周期与 main 相同，供各 pass 报错使用） */
const char *src_name = NULL;

/* ELF 输出内存缓冲区（静态分配不占调用栈，也避免 xv6 小栈溢出）；每次构建前重新初始化 ByteBuf 视图 */
static unsigned char obj_img[65536];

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

    /* 统一出口清理：所有失败路径 goto cleanup，保证每块内存、每个文件句柄只释放一次 */
    int rc = 1;
    char *src = NULL;
    char *out_path = NULL;
    FILE *f = NULL;
    FILE *out = NULL;

    /* 1. 读入源文件：检查全部 IO 返回值，核对实读字节数 */
    f = fopen(argv[1], "rb");
    if (!f) { perror(argv[1]); goto cleanup; }
    if (fseek(f, 0, SEEK_END) != 0) { perror("fseek"); goto cleanup; }
    long n = ftell(f);
    if (n < 0) { perror("ftell"); goto cleanup; }
    if (fseek(f, 0, SEEK_SET) != 0) { perror("fseek"); goto cleanup; }

    src = (char *)malloc((size_t)n + 1);   /* 仅内部 token 文本切片用指针+长度，多 1 字节属防御 */
    if (!src) { perror("malloc"); goto cleanup; }
    size_t got = fread(src, 1, (size_t)n, f);
    int read_close_err = (fclose(f) != 0);  /* 先记录 fclose 结果，随后立即把指针置 NULL */
    f = NULL;
    if (got != (size_t)n || read_close_err) {
        fprintf(stderr, "%s: error: incomplete read (%lu of %ld bytes)\n",
                argv[1], (unsigned long)got, n);
        goto cleanup;
    }
    src[n] = '\0';

    /* 2. 推导输出文件名（此时绝不 fopen 输出路径："wb" 会立刻创建或清空文件） */
    out_path = derive_obj_name(argv[1]);
    if (!out_path) { perror("malloc"); goto cleanup; }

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

    out = fopen(out_path, "wb");
    if (!out) { perror(out_path); goto cleanup; }
    size_t written = fwrite(img.data, 1, img.len, out);
    int write_err = (written != img.len) || ferror(out);   /* 实写字节数核对 + 流错误标志 */
    if (fclose(out) != 0) write_err = 1;                   /* fclose 冲刷失败同样视为写盘失败 */
    out = NULL;                                            /* fclose 后指针立即置 NULL */
    if (write_err) {
        remove(out_path);   /* "wb" 已截断旧文件，写盘失败留下的残缺文件必须删掉，不冒充合法 .o */
        fprintf(stderr, "%s: error: failed to write output file\n", out_path);
        goto cleanup;
    }

    printf("\nwrote %s (.text=%d bytes, total=%lu bytes)\n", out_path, ncode, (unsigned long)img.len);
    rc = 0;

cleanup:
    if (f) fclose(f);                       /* 仅关闭仍处于打开状态的句柄 */
    if (out) fclose(out);
    free(src);
    src = NULL;
    free(out_path);
    out_path = NULL;
    return rc;
}
