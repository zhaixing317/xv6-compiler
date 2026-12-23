/* 层5：ELF 输出 */
#include "masm.h"

/* 小端写 helper：低字节在前（x86 / RISC-V 都是小端） */
static void w16(FILE *f, unsigned int v) {
    fputc(v & 0xFF, f);
    fputc((v >> 8) & 0xFF, f);
}

static void w32(FILE *f, unsigned int v) {
    fputc(v & 0xFF, f);
    fputc((v >> 8) & 0xFF, f);
    fputc((v >> 16) & 0xFF, f);
    fputc((v >> 24) & 0xFF, f);
}

static void w64(FILE *f, unsigned long long v) {
    for (int i = 0; i < 8; i++)
        fputc((v >> (8 * i)) & 0xFF, f);
}

/* 写 ELF64 头（64 字节）。节头表相关字段（shoff/shnum/shstrndx）先用 0
 * 占位，等后续小节产出了节再回填。 */
void write_ehdr(FILE *f) {
    /* e_ident[16]：魔数 + 身份标识 */
    fputc(0x7F, f); fputc('E', f); fputc('L', f); fputc('F', f);
    fputc(2, f);                 /* EI_CLASS = 2（ELFCLASS64） */
    fputc(1, f);                 /* EI_DATA = 1（小端） */
    fputc(1, f);                 /* EI_VERSION = 1 */
    for (int i = 0; i < 9; i++) fputc(0, f);  /* OSABI + 剩余填充 */
    /* 其余字段 */
    w16(f, 1);                   /* e_type = ET_REL（可重定位） */
    w16(f, 243);                 /* e_machine = EM_RISCV */
    w32(f, 1);                   /* e_version */
    w64(f, 0);                   /* e_entry（.o 无入口） */
    w64(f, 0);                   /* e_phoff（.o 无程序头） */
    w64(f, 0);                   /* e_shoff（下一块回填） */
    w32(f, 0);                   /* e_flags */
    w16(f, 64);                  /* e_ehsize = 64 */
    w16(f, 0);                   /* e_phentsize */
    w16(f, 0);                   /* e_phnum = 0 */
    w16(f, 64);                  /* e_shentsize = 64 */
    w16(f, 0);                   /* e_shnum（下一块回填） */
    w16(f, 0);                   /* e_shstrndx（下一块回填） */
}
