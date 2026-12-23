/* 层5：ELF 输出 —— 纯内存字节构建（不调用 FILE/fputc/fwrite 等 stdio，方便移植进无 stdio 的 xv6） */
#include "masm.h"

/* 往字节缓冲追加 1 字节；若已发生溢出或剩余容量不足，置 overflow=1 并丢弃，保证绝不越界写内存 */
static void bb_putc(ByteBuf *b, unsigned char v) {
    if (b->overflow) return;
    if (b->len >= b->cap) { b->overflow = 1; return; }
    b->data[b->len++] = v;
}

/* 小端写 helper：低字节在前（x86 / RISC-V 都是小端） */
static void w16(ByteBuf *b, unsigned int v) {
    bb_putc(b, (unsigned char)(v & 0xFF));
    bb_putc(b, (unsigned char)((v >> 8) & 0xFF));
}

static void w32(ByteBuf *b, unsigned int v) {
    bb_putc(b, (unsigned char)(v & 0xFF));
    bb_putc(b, (unsigned char)((v >> 8) & 0xFF));
    bb_putc(b, (unsigned char)((v >> 16) & 0xFF));
    bb_putc(b, (unsigned char)((v >> 24) & 0xFF));
}

static void w64(ByteBuf *b, unsigned long long v) {
    for (int i = 0; i < 8; i++)
        bb_putc(b, (unsigned char)((v >> (8 * i)) & 0xFF));
}

/* 往 b 追加 ELF64 头（64 字节）。节头表相关字段（shoff/shnum/shstrndx）先用 0 占位，
 * 等后续小节产出了节再回填。全部字节成功写入返回 0；容量不足（overflow 置位）返回 1。 */
int elf_build_ehdr(ByteBuf *b) {
    /* e_ident[16]：魔数 + 身份标识 */
    bb_putc(b, 0x7F); bb_putc(b, 'E'); bb_putc(b, 'L'); bb_putc(b, 'F');
    bb_putc(b, 2);                 /* EI_CLASS = 2（ELFCLASS64） */
    bb_putc(b, 1);                 /* EI_DATA = 1（小端） */
    bb_putc(b, 1);                 /* EI_VERSION = 1 */
    for (int i = 0; i < 9; i++) bb_putc(b, 0);  /* OSABI + 剩余填充 */
    /* 其余字段 */
    w16(b, 1);                     /* e_type = ET_REL（可重定位） */
    w16(b, 243);                   /* e_machine = EM_RISCV */
    w32(b, 1);                     /* e_version */
    w64(b, 0);                     /* e_entry（.o 无入口） */
    w64(b, 0);                     /* e_phoff（.o 无程序头） */
    w64(b, 0);                     /* e_shoff（下一块回填） */
    w32(b, 0);                     /* e_flags */
    w16(b, 64);                    /* e_ehsize = 64 */
    w16(b, 0);                     /* e_phentsize */
    w16(b, 0);                     /* e_phnum = 0 */
    w16(b, 64);                    /* e_shentsize = 64 */
    w16(b, 0);                     /* e_shnum（下一块回填） */
    w16(b, 0);                     /* e_shstrndx（下一块回填） */
    return b->overflow ? 1 : 0;
}
