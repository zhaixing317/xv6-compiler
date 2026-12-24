/* 层5：ELF 输出 —— 纯内存字节构建完整 ET_REL 目标文件（零 stdio 调用，便于移植进无 stdio 的 xv6） */
#include "masm.h"

/* ELF 节类型（sh_type）与节标志（sh_flags）标准值 */
#define SHT_NULL      0u
#define SHT_PROGBITS  1u
#define SHT_SYMTAB    2u
#define SHT_STRTAB    3u
#define SHT_RELA      4u

/* 符号表 Elf64_Sym 相关常量与 .text 固定节头下标 */
#define STB_LOCAL     0u
#define STB_GLOBAL    1u
#define STT_NOTYPE    0u
#define SHN_UNDEF     0u
#define TEXT_SHNDX    1u
#define MAX_STRTAB    65536u   /* 内存预拼符号名字符串表的容量上限（字节） */
#define SHF_ALLOC     0x2ULL
#define SHF_EXECINSTR 0x4ULL
#define SHF_INFO_LINK 0x40ULL   /* 1<<6：表示本节的 sh_info 字段存放的是另一个节头的下标 */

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

/* 往 b 写一个 ELF64 节头 Elf64_Shdr（严格 64 字节标准字段顺序；sh_addr 对 ET_REL 恒为 0 内部写死，其余 9 字段按序传入） */
static void write_shdr(ByteBuf *b, unsigned int name, unsigned int type,
                       unsigned long long flags, size_t off, size_t size,
                       unsigned int link, unsigned int info,
                       unsigned long long align, unsigned long long entsize) {
    w32(b, name);                  /* sh_name      [偏移 0, 4B]：节名在 .shstrtab 里的字节偏移 */
    w32(b, type);                  /* sh_type      [偏移 4, 4B]：节类型 */
    w64(b, flags);                 /* sh_flags     [偏移 8, 8B]：节属性（可分配/可执行等） */
    w64(b, 0);                     /* sh_addr      [偏移 16, 8B]：ET_REL 未链接定位，内存地址为 0 */
    w64(b, off);                   /* sh_offset    [偏移 24, 8B]：节内容在文件里的起始偏移 */
    w64(b, size);                  /* sh_size      [偏移 32, 8B]：节内容字节长度 */
    w32(b, link);                  /* sh_link      [偏移 40, 4B]：关联节下标（如 .symtab 指向存符号名的 .strtab） */
    w32(b, info);                  /* sh_info      [偏移 44, 4B]：附加信息（对 .symtab 为首个非局部符号的下标） */
    w64(b, align);                 /* sh_addralign [偏移 48, 8B]：对齐要求（字节数） */
    w64(b, entsize);               /* sh_entsize   [偏移 56, 8B]：固定表项字节大小（非表类节为 0） */
}

/* 单个真实符号预计算好的档案字段（先在内存备好，再按局部在前、全局在后顺序写入 ByteBuf） */
typedef struct {
    unsigned int name_off;          /* st_name：名字在 .strtab 里的起始字节偏移 */
    unsigned char info;             /* st_info：(bind << 4) | type */
    unsigned short shndx;           /* st_shndx：所属节头下标（未定义外部符号为 SHN_UNDEF=0） */
    unsigned long long value;       /* st_value：已定义时为 .text 内字节偏移，未定义时为 0 */
} PreparedSym;

/* 静态分配不占栈（照顾 xv6 小内核栈）；每次 elf_build_object 调用均在有效下标内重写，不依赖上次残留 */
static unsigned char strtab_img[MAX_STRTAB];
static PreparedSym prep_syms[MAX_SYMS];
/* 内部 symtab[] 下标 i → 输出 .symtab 中的下标（第 0 号位留给 NULL 卡，故写入序号 nprep 对应输出下标 nprep+1） */
static unsigned int orig_to_out[MAX_SYMS];

/* 往 b 写一个 ELF64 符号项 Elf64_Sym（严格 24 字节标准字段顺序：4+1+1+2+8+8） */
static void write_sym_entry(ByteBuf *b, const PreparedSym *s) {
    w32(b, s->name_off);               /* st_name  [偏移 0, 4B]：名字在 .strtab 里的起始字节偏移 */
    bb_putc(b, s->info);               /* st_info  [偏移 4, 1B]：高 4 位绑定 bind，低 4 位类型 type */
    bb_putc(b, 0);                     /* st_other [偏移 5, 1B]：符号可见性等扩展属性，默认 0 */
    w16(b, s->shndx);                  /* st_shndx [偏移 6, 2B]：所在节头下标（未定义必须 SHN_UNDEF=0） */
    w64(b, s->value);                  /* st_value [偏移 8, 8B]：ET_REL 中为节内字节偏移（即 Sym.addr） */
    w64(b, 0);                         /* st_size  [偏移 16, 8B]：汇编标签无对象大小概念，写 0 */
}

/* 往 b 写一个 ELF64 重定位项 Elf64_Rela（严格 24 字节标准字段顺序：8+8+8） */
static void write_rela_entry(ByteBuf *b, unsigned long long r_offset, unsigned long long r_info) {
    w64(b, r_offset);                  /* r_offset [偏移 0, 8B]：待修改槽位在 .text 节内的起始字节偏移 */
    w64(b, r_info);                    /* r_info   [偏移 8, 8B]：高 32 位为输出 .symtab 下标，低 32 位为重定位类型 */
    w64(b, 0);                         /* r_addend [偏移 16, 8B]：显式加数 A，标签引用无额外偏移常数故填 0（链接器按 S+A-P 计算） */
}

/* 构建完整 ELF64 .o 镜像到 b（L5-3：在 .symtab/.strtab 基础上新增下标 5 的 .rela.text 节，把 relocs[] 翻译为 Elf64_Rela） */
int elf_build_object(ByteBuf *b) {
    /* shstrtab 下标即 sh_name：0 空字符；1 起 ".text\0"(6B)；7 起 ".shstrtab\0"(10B)；17 起 ".symtab\0"(8B)；25 起 ".strtab\0"(8B)；33 起 ".rela.text\0"(11B)，共 44B */
    static const unsigned char shstrtab[] = "\0.text\0.shstrtab\0.symtab\0.strtab\0.rela.text";
    static const unsigned char null_sym[24] = { 0 };    /* 第 0 项保留空符号（STN_UNDEF）：24 字节全 0 */

    /* 第一步：在内存里预拼 .strtab、预排真实符号顺序（局部在前、全局在后），并记录原 symtab 下标到输出 .symtab 下标的映射 */
    size_t str_len = 1;
    strtab_img[0] = 0;
    int nprep = 0;
    int nlocal = 0;
    for (int pass_g = 0; pass_g <= 1; pass_g++) {       /* pass_g=0 轮只收局部符号，pass_g=1 轮只收全局符号 */
        for (int i = 0; i < nsym; i++) {
            Sym *s = &symtab[i];
            if (s->global != pass_g) continue;

            if (str_len + (size_t)s->len + 1 > MAX_STRTAB) {  /* 先判后写护栏：防名字串表撑爆 strtab_img */
                b->overflow = 1;
                return 1;
            }
            prep_syms[nprep].name_off = (unsigned int)str_len;
            for (int k = 0; k < s->len; k++) {        /* 按 s->len 逐字节拷贝：s->name 后面紧跟的可能是 ':' 而非结束符 0 */
                strtab_img[str_len++] = (unsigned char)s->name[k];
            }
            strtab_img[str_len++] = 0;                /* 每个符号名末尾补一个结束符 0 */

            prep_syms[nprep].info = (unsigned char)(((s->global ? STB_GLOBAL : STB_LOCAL) << 4) | STT_NOTYPE);
            if (s->addr >= 0) {                       /* 已在本文件定义：位于下标 1 的 .text 节，值为节内偏移 */
                prep_syms[nprep].shndx = (unsigned short)TEXT_SHNDX;
                prep_syms[nprep].value = (unsigned long long)s->addr;
            } else {                                  /* 未定义外部符号（addr==-1）：shndx 写 SHN_UNDEF(0)，绝不能写 -1 */
                prep_syms[nprep].shndx = (unsigned short)SHN_UNDEF;
                prep_syms[nprep].value = 0;
            }
            orig_to_out[i] = (unsigned int)(nprep + 1); /* 输出 .symtab 第 0 项是 NULL 空卡，本符号写入后位于第 nprep+1 项 */
            nprep++;
        }
        if (pass_g == 0) nlocal = nprep;              /* 局部轮结束时 nprep 即局部符号总数（不含第 0 项 NULL） */
    }

    /* 第二步：所有长度已知，计算各节在文件中的精确偏移（符号项与重定位项每项均为 24 字节） */
    const size_t sym_bytes  = (size_t)(nprep + 1) * 24;
    const size_t rela_bytes = (size_t)nreloc * 24;
    const size_t off_text   = 64;
    const size_t off_shstr  = off_text + (size_t)ncode;
    const size_t off_str    = off_shstr + sizeof(shstrtab);
    const size_t off_sym    = (off_str + str_len + 7) & ~(size_t)7;   /* .symtab 含 8B 字段，8 字节对齐 */
    const size_t off_rela   = (off_sym + sym_bytes + 7) & ~(size_t)7; /* .rela.text 含 8B 字段，8 字节对齐 */
    const size_t off_shdr   = off_rela + rela_bytes;                  /* rela_bytes 为 24 的倍数，off_rela 已 8 对齐故天然 8 对齐 */

    /* 第三步：严格按文件偏移递增顺序流入 ByteBuf（统一走 bb_putc 溢出口，零 stdio） */
    write_ehdr(b, off_shdr, 6, 2);                                      /* 共 6 个节头，.shstrtab 仍为下标 2 */
    bb_write(b, code, (size_t)ncode);                                   /* [1] .text */
    bb_write(b, shstrtab, sizeof(shstrtab));                            /* [2] .shstrtab */
    bb_write(b, strtab_img, str_len);                                   /* [4] .strtab 真实符号名字串 */
    bb_pad_align(b, 8);                                                 /* 补齐 0 字节到 off_sym */
    bb_write(b, null_sym, sizeof(null_sym));                            /* [3] .symtab 第 0 项 NULL */
    for (int k = 0; k < nprep; k++) write_sym_entry(b, &prep_syms[k]);  /* 随后依次写真实符号项 */
    bb_pad_align(b, 8);                                                 /* 补齐到 off_rela（sym_bytes 为 24 倍数时补 0 字节） */
    for (int r = 0; r < nreloc; r++) {                                  /* [5] .rela.text：把内部重定位账本逐笔翻译为 Elf64_Rela */
        unsigned int out_sym = orig_to_out[relocs[r].sym_index];        /* 关键换算：内部 symtab[] 下标 -> 输出 .symtab 下标 */
        unsigned long long r_info = ((unsigned long long)out_sym << 32) | (unsigned long long)(unsigned int)relocs[r].type;
        write_rela_entry(b, (unsigned long long)relocs[r].offset, r_info);
    }

    write_shdr(b, 0,  SHT_NULL,     0,                        0,        0,          0,                          0, 0, 0);  /* [0] NULL */
    write_shdr(b, 1,  SHT_PROGBITS, SHF_ALLOC | SHF_EXECINSTR, off_text, (size_t)ncode, 0, 0,                    4, 0);  /* [1] .text */
    write_shdr(b, 7,  SHT_STRTAB,   0,                        off_shstr, sizeof(shstrtab), 0, 0,                 1, 0);  /* [2] .shstrtab */
    /* .symtab：link=4 指向 .strtab；info=nlocal+1（跳过第 0 项 NULL 和全部 nlocal 个局部项，指向第一个全局项）；entsize=24 */
    write_shdr(b, 17, SHT_SYMTAB,   0,                        off_sym, sym_bytes, 4, (unsigned int)(nlocal + 1), 8, 24); /* [3] .symtab */
    write_shdr(b, 25, SHT_STRTAB,   0,                        off_str, str_len,   0, 0,                       1, 0);  /* [4] .strtab */
    /* .rela.text：flags=SHF_INFO_LINK(表示 info 存节头下标)；link=3 指向 .symtab 以查符号；info=1 指向被修改的 .text；entsize=24 */
    write_shdr(b, 33, SHT_RELA,     SHF_INFO_LINK,            off_rela, rela_bytes, 3, TEXT_SHNDX,             8, 24); /* [5] .rela.text */

    return b->overflow ? 1 : 0;
}
