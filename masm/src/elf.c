/* 层5：ELF 输出 —— 纯内存字节构建完整 ET_REL 目标文件（零 stdio 调用，便于移植进无 stdio 的 xv6） */
#include "masm.h"

/* ELF 节类型（sh_type）与节标志（sh_flags）标准值 */
#define SHT_NULL      0u
#define SHT_PROGBITS  1u
#define SHT_STRTAB    3u
#define SHF_ALLOC     0x2ULL
#define SHF_EXECINSTR 0x4ULL

/* 往字节缓冲追加 1 字节；若已发生溢出或剩余容量不足，置 overflow=1 并丢弃，保证绝不越界写内存 */
static void bb_putc(ByteBuf *b, unsigned char v) {
    if (b->overflow) return;
    if (b->len >= b->cap) { b->overflow = 1; return; }
    b->data[b->len++] = v;
}

/* 往字节缓冲连续追加 n 个字节（逐字节走 bb_putc，统一受溢出保护约束） */
static void bb_write(ByteBuf *b, const unsigned char *src, size_t n) {
    for (size_t i = 0; i < n; i++) bb_putc(b, src[i]);
}

/* 把当前位置对齐补齐到 align 的整数倍（用固定次数 for 循环补 0，不用 while(b->len % align)，防溢出后 len 不变导致死循环） */
static void bb_pad_align(ByteBuf *b, size_t align) {
    size_t pad = (align - (b->len % align)) % align;   /* 需要补的 0 字节个数，恒在 [0, align-1] */
    for (size_t i = 0; i < pad; i++) bb_putc(b, 0);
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

/* 往 b 写 ELF64 文件头（64 字节），回填外部算好的节头表偏移 shoff、节数 shnum、节名表索引 shstrndx */
static void write_ehdr(ByteBuf *b, size_t shoff, unsigned int shnum, unsigned int shstrndx) {
    bb_putc(b, 0x7F); bb_putc(b, 'E'); bb_putc(b, 'L'); bb_putc(b, 'F');
    bb_putc(b, 2);                 /* EI_CLASS = 2（ELFCLASS64） */
    bb_putc(b, 1);                 /* EI_DATA = 1（小端） */
    bb_putc(b, 1);                 /* EI_VERSION = 1 */
    for (int i = 0; i < 9; i++) bb_putc(b, 0);  /* OSABI + 剩余填充 */
    w16(b, 1);                     /* e_type = ET_REL（可重定位） */
    w16(b, 243);                   /* e_machine = EM_RISCV */
    w32(b, 1);                     /* e_version */
    w64(b, 0);                     /* e_entry（.o 无入口） */
    w64(b, 0);                     /* e_phoff（.o 无程序头） */
    w64(b, shoff);                 /* e_shoff（节头表在文件中的起始字节偏移） */
    w32(b, 0);                     /* e_flags */
    w16(b, 64);                    /* e_ehsize = 64 */
    w16(b, 0);                     /* e_phentsize */
    w16(b, 0);                     /* e_phnum = 0 */
    w16(b, 64);                    /* e_shentsize = 64（每个节头项 64 字节） */
    w16(b, shnum);                 /* e_shnum（节头表项总数） */
    w16(b, shstrndx);              /* e_shstrndx（.shstrtab 在节头表中的下标） */
}

/* 往 b 写一个 ELF64 节头 Elf64_Shdr（严格 64 字节标准字段顺序；sh_addr/sh_link/sh_info/sh_entsize 本阶段均为 0） */
static void write_shdr(ByteBuf *b, unsigned int name, unsigned int type,
                       unsigned long long flags, size_t off, size_t size, unsigned long long align) {
    w32(b, name);                  /* sh_name      [偏移 0, 4B]：节名在 .shstrtab 里的字节偏移 */
    w32(b, type);                  /* sh_type      [偏移 4, 4B]：节类型 */
    w64(b, flags);                 /* sh_flags     [偏移 8, 8B]：节属性（可分配/可执行等） */
    w64(b, 0);                     /* sh_addr      [偏移 16, 8B]：ET_REL 未链接定位，内存地址为 0 */
    w64(b, off);                   /* sh_offset    [偏移 24, 8B]：节内容在文件里的起始偏移 */
    w64(b, size);                  /* sh_size      [偏移 32, 8B]：节内容字节长度 */
    w32(b, 0);                     /* sh_link      [偏移 40, 4B]：关联节下标（本阶段无，置 0） */
    w32(b, 0);                     /* sh_info      [偏移 44, 4B]：附加信息（置 0） */
    w64(b, align);                 /* sh_addralign [偏移 48, 8B]：内存对齐要求（字节数） */
    w64(b, 0);                     /* sh_entsize   [偏移 56, 8B]：表项大小（非表类节为 0） */
}

/* 构建完整 ELF64 .o 镜像到 b：ELF头(64B) + .text(code[0..ncode-1]) + .shstrtab(17B) + 对齐填充 + 节头表(3项×64B) */
int elf_build_object(ByteBuf *b) {
    /* 布局：偏移 0 是空字符 0x00，偏移 1 是 ".text\0"（6B），偏移 7 是 ".shstrtab\0"（10B）；末尾 '\0' 交给 C 编译器自动补，故总长恰为 17 */
    static const unsigned char shstrtab[] = "\0.text\0.shstrtab";
    const size_t off_text = 64;                                        /* ELF 头固定 64 字节，满足 .text 的 4 字节对齐 */
    const size_t off_shstr = off_text + (size_t)ncode;                 /* .shstrtab 紧跟 .text，1 字节对齐无需额外补零 */
    const size_t off_shdr = (off_shstr + sizeof(shstrtab) + 7) & ~(size_t)7;  /* 节头表含 8 字节字段，起始位置按 8 字节对齐向上取整 */

    write_ehdr(b, off_shdr, 3, 2);                                     /* 3 个节头项：0=NULL、1=.text、2=.shstrtab */
    bb_write(b, code, (size_t)ncode);                                  /* 1. 写 .text 真实机器码字节 */
    bb_write(b, shstrtab, sizeof(shstrtab));                           /* 2. 写节名字符串表 */
    bb_pad_align(b, 8);                                                /* 3. 补齐 0 字节对齐到节头表起点 off_shdr */

    write_shdr(b, 0, SHT_NULL, 0, 0, 0, 0);                            /* 节头 [0]：SHT_NULL 保留全空（ELF 规范要求） */
    write_shdr(b, 1, SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, off_text, (size_t)ncode, 4);   /* 节头 [1]：.text */
    write_shdr(b, 7, SHT_STRTAB, 0, off_shstr, sizeof(shstrtab), 1);                         /* 节头 [2]：.shstrtab */

    return b->overflow ? 1 : 0;
}
