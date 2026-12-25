# masm 开发与工程规范（CONTRIBUTING）

本文件面向所有修改 `masm` 代码与测试的贡献者（含 AI 协作窗口）。目标：保证 `.s` 到 ELF64 `.o` 的每一步逻辑严密、行为可验证、换环境不断片。

## 1. 定位与职责边界

`masm` 是面向 xv6（RISC-V64）的最小汇编器，链路位置为：

```text
.c 源文件 --mcc--> .s 汇编文本 --masm--> .o (ELF64 ET_REL) --GNU ld--> 可执行文件 (ET_EXEC) --xv6 exec--> 运行
```

- 输入 `.s`，输出可重定位目标文件 `.o`（`e_type = ET_REL`、`e_machine = EM_RISCV`、`EI_DATA = ELFDATA2LSB`、ELF64）。
- `ET_REL` **没有程序头**（`e_phnum = 0`），只给链接器 `ld` 用；链接后的 `ET_EXEC` 才由 OS 的 `exec` 按 `PT_LOAD` 加载。不要把 `.o` 直接交给 xv6 `exec`。
- **伪指令展开归上层编译器 `mcc`**：`masm` 不支持 `li`/`mv`/`ret`/`j`/`call`/`la`/`nop` 等伪指令，也不展开 `auipc+jalr` 对。

## 2. 语言与指令规格（与规格定义文档一致）

### 2.1 指令集（固定 46 条，只支持标准 32 位指令）

- R 型算术 10：`add sub sll slt sltu xor srl sra or and`
- M 乘除 5：`mul div divu rem remu`
- I 型立即数与移位 9：`addi slti sltiu xori ori andi slli srli srai`
- 加载 7：`lb lh lw ld lbu lhu lwu`
- 存储 4：`sb sh sw sd`
- 分支 6：`beq bne blt bge bltu bgeu`
- 其他 5：`lui auipc jal jalr ecall`（`ecall` 无操作数，编码 `0x00000073`）

不支持压缩指令 `c.*`、W 字变体、`mulh` 系列、`fence`/`fence.i`/`ebreak`、特权指令。不在清单内的助记符一律报错，不静默跳过。

### 2.2 语法与 directive

- 格式：`助记符 操作数, 操作数`；注释 `#` 到行尾；兼容 LF 与 CRLF 输入。
- 寄存器：支持 ABI 名（`zero/ra/sp/a0` 等，`s0`/`fp` 同义）与 `x0`–`x31`（`x` 编号不允许前导零如 `x01`）；大小写按现有词法规则处理，不私自放宽拼写。
- 标签：`名字:` **必须独占一行**（同一行不允许跟指令或 directive），命名是 C 风格标识符；支持前向引用。数字局部标签不支持。
- directive 仅支持两个：
  - `.text`：独占一行，无参数；
  - `.globl 符号`：同行且仅跟一个标识符，声明全局符号（未在本文件定义时可作为合法外部引用，标 `STB_GLOBAL`、`SHN_UNDEF`）。
- `.data`/`.rodata`/`.string`/`.byte` 等其他 directive 一律报 `unsupported directive` 错误，不静默跳过。

### 2.3 立即数范围（先校验再掩码）

- 语法：十进制可带负号（如 `-1`）；十六进制 `0x` 前缀按无符号位模式解释，**负号只允许用于十进制**；不支持 `0b` 二进制。`0x` 后必须紧跟合法十六进制数字。
- 12 位字段（I 型算术、`jalr`、加载/存储偏移）：十进制 `-2048 ~ 2047`；十六进制 `0x0 ~ 0xFFF`（按 12 位无符号位模式校验，`0x1000` 报错）。
- RV64 移位量（`slli/srli/srai`）：`0 ~ 63`（十六进制 `0x0 ~ 0x3F`），编码取 6 位 `shamt`（不可只取低 5 位）。
- U 型（`lui/auipc`）：字段值 `0 ~ 1048575`（`0x0 ~ 0xFFFFF`）。
- B/J 数值字节偏移：B 型 `-4096 ~ 4094`、J 型 `-1048576 ~ 1048574`，且必须是 2 的倍数；解析过程防整数溢出。

## 3. 多遍数据流与符号引用规则

流水线：`lexer` 切 token → `pass1` 收集符号与 `.text` 内字节偏移（每条指令 4 字节，directive/标签不占槽）→ `pass2` 按指令格式校验操作数角色与骨架 → `pass3` 编码写入 `code[]` 并记工单/回填 → `elf_build_object` 在内存 `ByteBuf` 中生成完整 ELF → `main` 确认所有阶段返回 0 后写盘。

- **数据必须沉淀**：编码结果一律通过 `emit_word` 进入 `code[]`（容量 `MAX_CODE`）并推进 `ncode`，不得只 `printf` 不落缓冲。
- **角色按位置区分，禁止无差别查符号表**：寄存器位只调 `reg_num`（标签名即使叫 `a1` 在数值位/寄存器位也按该位角色规则处理）；纯数值立即数位只收 `T_NUMBER`（即便同名符号已定义也不当立即数）；只有 B/J 的末位目标位允许标签引用。
- **未定义符号分两类**：符号表完全查不到 → `pass2` 报 `undefined label` 并计数；`.globl` 已声明但 `addr == -1`（未定义）→ 合法外部引用放行交重定位。
- **每份新文件统一重置**：`main` 在读取新源文件后、调用 `tokenize` 前统一重置 `ntok/nsym/ncode/nreloc` 等全局计数；各 pass 之间绝不清零符号表。

## 4. 重定位与 B/J 标签回填规则（核心红线）

- **只用两种重定位类型**（RISC-V psABI）：
  - B 型标签引用：`R_RISCV_BRANCH = 16`；
  - `jal` 标签引用：`R_RISCV_JAL = 17`。
- **严禁对单条 `jal` 用 `R_RISCV_CALL`（18）**：那是伪指令 `call`/`tail` 的 `auipc+jalr` 双指令对重定位，错用会让链接器按两条指令改写而破坏机器码。
- **工单字段**：`r_offset = slot_off`（本条指令在 `.text` 内的字节偏移，必须在 `emit_word` **之前**取 `ncode` 记为 `slot_off`）；`r_info = (elf_sym_index << 32) | type`（注意映射为写出 `.symtab` 重排后的表项下标，局部在前全局在后，不是内部 `symtab[]` 原始下标）；`r_addend = 0`。写 `.rela.text`（`SHT_RELA`，`Elf64_Rela` 每项 24B）时 `sh_link` 关联 `.symtab`、`sh_info` 关联 `.text`、`sh_entsize = 24`、`sh_addralign = 8`。
- **情况 A：本文件已定义标签**（判据是 `addr >= 0`，**不看 `global`**——标了 `.globl` 但定义在本文件也走此分支）：
  1. 本地计算 `off = addr - slot_off`（两者都是 `.text` 节内字节偏移，差值与加载基址无关）；按 B/J 范围与偶数对齐校验。
  2. 越界时报带 `文件名:行:列` 的 `out of range` 错误，`errors++` 并跳过本行（不占 `code[]` 槽位、不记工单），`pass3` 返回非 0，整文件不产 `.o`。
  3. 未越界则把真实 `off` 编码进机器码写入 `.text`，**同时照常记 1 条 `.rela.text` 工单**（与 GNU `as` 一致）。链接器按 `S + A - P`（`A = 0`）重算并覆盖槽位：`S - P = addr - slot_off`，与本地预填值相等。
- **情况 B：外部未定义符号**（`addr == -1 && global == 1`）：
  机器码槽位写**立即数全 0 的合法骨架指令字**（如 `jal` 写 `0x000000EF`，不是整条 4 字节全 0），交 `ld` 链接时回填；同样照常记工单。

## 5. 输出 ELF 与符号表约定

- 最小节集合：ELF 头、`.text`（真实机器码）、`.shstrtab`、`.symtab`、`.strtab`、`.rela.text` 与节头表；`e_shstrndx` 指向 `.shstrtab` 的真实节头下标。
- `.symtab`：第 0 项为全 0 NULL 符号；局部符号在前、全局符号在后；`st_shndx` 对已定义符号指向 `.text` 的节头下标，`st_value` 为节内字节偏移；未定义外部符号 `SHN_UNDEF`、`st_value = 0`。
- `.symtab` 节头：`sh_type = SHT_SYMTAB`、`sh_entsize = 24`、`sh_addralign = 8`、`sh_link` 指向 `.strtab` 节头下标、`sh_info` 等于第一个非局部（全局）符号的表项下标。字符串表以 `\0` 起始，索引均指字节偏移。
- 所有多字节字段用小端写入函数逐字节写，不直接写 C 结构体内存（防 padding 与主机字节序坑）；`ByteBuf` 写入前检查容量并做对齐补零，失败返回非 0。

## 6. C 编码风格与安全底线

- 命名：函数/变量 `snake_case`，类型大写驼峰（`Token`/`Sym`），宏与常量 `UPPER_SNAKE`；仅本文件使用的函数与表加 `static`，跨模块接口在 `masm.h` 声明、共享全局变量用 `extern`（只在一个 `.c` 定义）；表驱动查表优先于一长串 `if/else`。
- 内存与边界：固定数组先判 `< MAX_*` 再写入自增（禁先 `arr[n++]` 再判）；读 `src[pos+1]` 前先判 `pos + 1 < n`（可借 `&&` 短路）；缓冲按显式长度传递。`malloc/calloc/realloc` 必查返回值，谁分配谁释放、只 `free` 一次并置 `NULL`；所有文件 IO 检查返回值并核对实读字节数。
- 整数与位运算：禁负数左移（先转无符号再移位/掩码），移位量先验非负且小于类型位宽；窄立即数显式符号扩展；不混有/无符号比较；**先校验范围与对齐再掩码取位，禁止先截断再补救**。
- 错误处理：各 pass 与 ELF 构建函数出错返回非 0，`main` 任一阶段非 0 即走统一清理并以退出码 1 结束，**绝不创建或截断目标 `.o`**（保留已有同名合法 `.o` 不被失败覆盖）。源码内容错误格式为 `文件名:行:列: error: 原因`（行列取对应 token）；系统/内存错误给操作名与真实原因或错误码，不编造行列。
- 换行风格：`encode.c` 当前为 CRLF，`lexer.c`/`symtab.c`/`masm.h`/`elf.c` 为 LF；修改时保留各文件原有换行符，不做无意义的全文件换行翻转。
- **日志辅助槽位不变量（B2 新增）**：`slice_cstr`/`hex8_str` 共用 `lexer.c` 内 8 个轮转槽位（`LOG_SLOTS=8`），每次调用领下一格，因此**单次 `printf`/`fprintf` 同时使用的 `slice_cstr` + `hex8_str` 总数必须 ≤ 8**（当前源码单次最多 5 个），禁止超过 8 个导致槽位绕圈覆盖、参数重复打印。

## 7. 平台边界与 xv6 移植前提（基于源码核实的真实现状）

- 当前 `elf.c` 是纯内存 `ByteBuf` 构建、零文件 IO 依赖；`encode.c/symtab.c/lexer.c` 的 `printf/fprintf` 仅用于调试日志与报错输出。**事件 B1（AI 初稿）已完成平台 IO 与头文件隔离**：`main.c` 文件 IO 收口为 3 个 `static` 薄封装 `io_read_all(path, &buf)` / `io_write_all(path, data, len)` / `io_perror(what)`（宿主分支内部仍用 `fopen/fseek/ftell/fread/fwrite/remove/perror`，`"rb"/"wb"` 二进制模式保证 `.o` 逐字节不变；xv6 分支走 `open/fstat/read/write/close/unlink`，写失败调 `unlink` 删残缺文件，错误往 fd 2 输出）。`masm.h` 与 `main.c` 顶部用 **`MASM_XV6` 宏**分支：宿主侧不变；xv6 侧包含 `<stddef.h>`、`kernel/types.h`、`user/user.h`（`main.c` 另含 `kernel/stat.h`、`kernel/fcntl.h`），提供 5 个 `is*` `static inline`（`isdigit/isalpha/isalnum/isspace/isxdigit`）与 `#define stderr 2`，不引入 `<string.h>`（直接用 `user/user.h` 的 `strlen/memcpy` 声明）。全部 5 个源文件已在 xv6 官方 `CFLAGS` + `-DMASM_XV6 -I<xv6源码根目录>` 下零警告编译并用官方 `user.ld` + `ULIB` 链接出 `_masm`（ELF64 `ET_EXEC`、`EM_RISCV`、入口等于 `start`、0 未定义符号，宿主两平台改前改后与跨平台 7 正例 `.o` SHA256 逐字节一致；B3 原生运行实测见 7.2）。
- **已核实的事实**：xv6 用户库自带 `malloc/free` 及 `memcpy/memset/strlen/strcmp` 等函数，且有 `fprintf(int fd, ...)` 与 `printf(...)`（首参是整数文件描述符而非 `FILE*`，无 `stderr` 宏，用文件描述符 `2`）。但 `user/printf.c` 只支持 `%d/%ld/%lld/%u/%lu/%llu/%x/%lx/%llx/%p/%c/%s/%%`，**不支持 `%.*s` 与宽度/补零**（遇到未知序列不消费参数，导致后续参数错位），且 `user.h` 带标准 `format(printf)` 属性使 GCC `-Wformat` 不报警，必须靠源码核查或运行测试查格式符。交叉编译器不提供 `<stdio.h>` 和 `<stdlib.h>`（`<stddef.h>` 可用），也没有 `FILE*` 流、`perror`、`errno/strerror`。xv6 侧必须带 `-DMASM_XV6 -I<xv6源码根目录>` 编译，不可同时包含 `<stdio.h>`/`<string.h>` 与 `user/user.h`。**B2（格式化输出适配）已完成改码与实测**：`lexer.c` 新增、`masm.h` 声明两个宿主与 xv6 共用的日志辅助函数 `slice_cstr(const char *s, int len)`（把切片拷入槽位并补 `'\0'`，源串只读不改）与 `hex8_str(unsigned int w)`（输出固定 8 位小写十六进制、不含 `0x` 前缀），两者共用 8 格 × 128 字节轮转槽位。全仓 55 处目标格式符已替换：43 处 `%.*s`、1 处 `%-8.*s`、1 处 `%-12.*s` 改为 `%s` + `slice_cstr`；1 处 `%-8s` 改为 `%s`（省掉字段宽度对齐空格）；9 处 `0x%08x` 改为 `0x%s` + `hex8_str`（保留 8 位补零）。替换后源码 271 个 `printf/fprintf` 格式转换符 100% 落在 xv6 `vprintf` 支持集合内。**B3/B4 已于 2026-12-25 完成实测**：`masm` 本体以多 `.o` 链接集成进 xv6 副本 Makefile 后，在 QEMU 的 xv6 shell 内对全部 7 个正例原生汇编成功并写出 `.o`；`sync` 落盘后离线提取的 7 个 `.o` 与宿主 `gcc` 现场编出的 `masm` 产物 **7/7 逐字节完全相同（SHA256 与参考基准全部一致）**。仓库自身 `masm/Makefile` 保持平台中立（不内置 xv6 专用规则），xv6 侧集成在副本 Makefile 中进行，具体方法见 7.1–7.2，离线镜像提取工具见 `tools/extract_xv6_fs.py`（相对本目录）。

### 7.1 xv6 副本 Makefile 最小集成（B3 已实测，仓库 Makefile 不改）

原则：所有改动只在 xv6 源码树的临时副本中进行，不污染 xv6 原目录，也不改动本仓平台中立的 Makefile。

1. **源码平铺进 `user/`**：在 xv6 副本根目录，把本目录 `src/` 下 5 个 `.c` 以带 `masm_` 前缀的名字复制到 `user/`（`main.c` → `user/masm_main.c`，其余 `lexer.c/symtab.c/encode.c/elf.c` 同理变为 `user/masm_*.c`），头文件复制为 `user/masm.h`。`#include "masm.h"` 会先在源文件同目录命中；`"kernel/types.h"`、`"user/user.h"` 靠 xv6 `CFLAGS` 自带的 `-I.` 命中；避免与 xv6 已有同名文件冲突。
2. **加局部编译规则**（只给这 5 个 `.o` 加 `-DMASM_XV6`，不动全局 `CFLAGS`，不污染 `_cat` 等其他程序）：
   ```make
   MASMSRCS = $U/masm_main.o $U/masm_lexer.o $U/masm_symtab.o $U/masm_encode.o $U/masm_elf.o
   $(MASMSRCS): $U/%.o: $U/%.c
   	$(CC) $(CFLAGS) -DMASM_XV6 -c -o $@ $<
   ```
   依据：显式列出目标列表的静态模式规则优先于 GNU make 内置 `%.o: %.c` 规则，因此只接管这 5 个文件；`ulib.o` 等其余目标仍走内置规则。
3. **加显式多 `.o` 链接规则**：
   ```make
   $U/_masm: $(MASMSRCS) $(ULIB) $U/user.ld
   	$(LD) $(LDFLAGS) -T $U/user.ld -o $@ $(MASMSRCS) $(ULIB)
   ```
   依据与陷阱：
   - 原 Makefile 的 `_%: %.o ...` 只把 `$<`（第 1 个依赖）传给 `ld`，且按词干 `masm` 去找单个 `user/masm.o`（本工程是 `masm_main.c` 等，不存在 `masm.c`），会链接失败。
   - **依赖列表 ≠ 链接参数**：`:` 右边列出 `$(MASMSRCS)` 只是让 make 先备好这 5 个文件并作为重链条件；真正递给 `ld` 的文件由命令行决定，recipe 里必须写 `$(MASMSRCS)` 而不是只写 `$<`，否则漏链后 4 个 `.o` 报 `undefined reference`。`$@` 为目标文件名（左边），`$<` 为第 1 个依赖文件名（右边）。
   - GNU make 排障提示：隐式模式规则若某个先决条件无法制作，**整条候选规则会被淘汰**，最终报错往往只写顶层目标名（如 `没有规则可制作目标“user/_masm”`）而不提缺失的子 `.o`；用 `make -n --debug=i <target>` 可看到实际尝试过的前提路径（`-n` 只推演不执行）。
   - 原规则附带的 `$(OBJDUMP)` 导出 `.asm/.sym` 两行不是打包必需，可省略。
4. **把 `_masm` 与测试 `.s` 打进 `fs.img`**：
   - 测试 `.s` 放在 xv6 副本**根目录**，在 Makefile 定义 `MTESTS` 列出纯文件名，并把 `$U/_masm $(MTESTS)` 同时写进 `fs.img` 规则的**依赖行与打包命令行两边**：
     ```make
     MTESTS = mhello.s mcaller.s mhelper.s test.s test_lex.s test_sym.s test46.s
     fs.img: mkfs/mkfs README $(UPROGS) $U/_masm $(MTESTS)
     	mkfs/mkfs fs.img README $(UPROGS) $U/_masm $(MTESTS)
     ```
   - 两边都要写的原理：`:` 右边依赖是触发 make 重打包的开关（且在该行解析时展开定型，因此不建议只在文件末尾写 `UPROGS += $U/_masm` 指望改它），下面命令行才是真正传给打包工具的文件清单。若只写命令行漏写依赖行，改动 `.s` 后 make 会误报“已是最新”而不重打包。
   - 打包工具（`mkfs/mkfs.c`）规则：以 `user/` 开头剥掉该前缀，文件名首字符 `_` 再剥掉（故 `user/_masm` 在 xv6 内叫 **`masm`**）；其他带 `/` 的路径会触发 `assert` 中止；名字长度上限 `DIRSIZ = 14`；所有普通文件统一落在 xv6 根目录 `/`。所以测试 `.s` 放副本根目录按纯文件名传参最稳妥（也不要以 `_` 开头）。

### 7.2 QEMU 实跑、重定向慢跑陷阱与 B4 逐字节对拍（B3/B4 已实测）

1. **重打镜像先删旧 `fs.img`**：若副本由 `cp -a` 拷来或测试源由 `tar` 解包，旧 `fs.img` 的 mtime 可能不落后于新加入的 `.s`，直接 `make fs.img` 会提示“已是最新”跳过重打包（实测曾因此只打进部分 `.s`）。先删副本中的旧 `fs.img` 再执行 `make fs.img`。打包成功参考输出：`nmeta 47`、`balloc: first 1123 blocks have been allocated`（`FSSIZE=2000` 块内空间充足）。
2. **QEMU 实跑方式**：在 xv6 副本目录执行 `make qemu`，看到 `init: starting sh` 与单个 `$` 提示符后，逐个执行 `masm <name>.s`（注意不带下划线），**stdout 直接打串口、不重定向到文件**。实测 7 个正例每个约 **2.1–3.6 秒**打印 `wrote <name>.o` 并回 `$`。跑完后在 xv6 shell 执行 **`sync`** 并等其返回 `$`，再退出 QEMU（快捷键：先按 `Ctrl+A` 松开，再按 `x`）。
3. **重定向慢跑不是死循环（极易误判）**：xv6 `user/printf.c` 的 `putc` 实现为 `write(fd, &c, 1)`，逐字符系统调用且无缓冲。若执行 `masm mhello.s > m.txt` 重定向到 xv6 磁盘文件，每次 1 字节 `write` 都走文件系统写路径与日志事务，实测稳定速率约 **325 B/s**（10/20/30/40s 时 `m.txt` 大小分别约 3281/6514/9678/11216 字节），约 40 秒才完整跑完并正常写出 `mhello.o`。注意：
   - 判活看输出文件大小是否持续增长，不要只看 QEMU CPU 占用（等待磁盘提交时 CPU 可能在 idle `wfi`）；
   - xv6 中 `Ctrl+C` 杀不掉前台子进程，乱按只会扰乱串口命令队列；宿主脚本若按 30s 超时强杀会误杀正常慢跑进程；
   - **8 节中“重定向 stdout 到日志文件”的建议仅适用于宿主**，在 xv6 内请让日志直接输出到串口。
4. **`sync` 与读取时机**：xv6 内回到 `$` 只代表用户态 `write` 调用返回（数据进入内核缓存），执行 `sync` 并等其返回 `$` 后，数据才落盘进 `fs.img`；`sync` 返回后即便直接 `Ctrl+A` + `x` 结束 QEMU，宿主机离线读 `fs.img` 也能拿到完整文件。
5. **B4 跨平台逐字节对拍流程**：
   - 宿主基线：在宿主 Linux 用 `gcc -Wall -Wextra -Werror -O2`（**不加 `MASM_XV6`**）编译 `src/` 5 个 `.c` 为宿主版 `masm_host`，在独立目录用纯文件名输入生成参照 `<name>.o`；
   - 离线提取 xv6 产物（无需 root 挂载）：`python3 tools/extract_xv6_fs.py <fs.img路径> <name>.o <保存路径>`（在本目录 `masm/` 下执行，或用仓库根相对路径 `masm/tools/extract_xv6_fs.py`）。该工具按 `kernel/fs.h` 解 `<8I` superblock（含首字段 `magic` 并校验 `0x10203040`）定位 inode 表与数据块；自写脚本若漏读 `magic` 会把 `inodestart` 错位读成其他字段导致全盘错位；
   - 比对：用 `sha256sum` 比对两边哈希，并用 `cmp`（完全相同则静默返回 0）验证逐字节一致。注意区分**文件内容与存放位置**：不同镜像里同一文件的 inode 号/盘块号可以不同（实测分别为 `inum=32` 与 `inum=33`），但按 `size` 读出的字节内容完全一致。
   - 已验证结果（B1 入库 `b0fd57a` + B2 入库 `6d4e6d5` 源码）：xv6 产出的 7 个 `.o` 与宿主版 **7/7 逐字节相同且 SHA256 命中基准**。文件总字节数对照：`mcaller.o` 896B（`.text` 172B）、`mhello.o` 984B（`.text` 320B）、`mhelper.o` 648B（`.text` 32B）、`test.o` 656B（`.text` 56B）、`test_lex.o` 536B（`.text` 16B）、`test_sym.o` 744B（`.text` 28B）、`test46.o` 736B（`.text` 184B）。

---

## 8. 构建、测试与工具陷阱

- 目录约定：源码在 `masm/src/`，测试 `.s` 在 `masm/tests/`，编译中间 `.o` 放 `masm/build/`，可执行文件在 `masm/masm`（Linux）或 `masm/masm.exe`（Windows），全部被 `.gitignore` 忽略、**绝不入库**。
- 编译标准：`gcc -Wall -Wextra -Werror` 零警告。Windows 用 `mingw32-make -B masm`（Windows 下 `clean` 规则调 `rm` 不可靠，全量构建用 `-B`）；Linux 用 `make -B CFLAGS='-Wall -Wextra -Werror' masm`。
- CLI 现状：`masm` 只取第一个参数（输入 `.s` 路径），忽略多余输出参数，输出 `.o` 固定写到输入文件同目录同名（`.s` 换成 `.o`，无扩展名追加 `.o`）。stdout 会打印 token、符号表、pass 过程与编码详情；宿主自动化测试可重定向 stdout 到日志文件，用退出码 + `readelf`/`objdump` 检查 `.o`（此重定向建议仅限宿主，xv6 内重定向到磁盘文件会触发慢速逐字节 `write`，见 7.2）。
- **工具陷阱警示**：
  - GNU `objcopy -O binary -j .text in.o out.bin` **必须显式写输出文件名 `out.bin`**——省略 outfile 时 `objcopy` 会原地覆盖输入 `.o`，把 ELF 毁成纯机器码数据；
  - `readelf` 等工具遇到某些结构异常只打 stderr Warning 但退出码仍为 0，检查产物必须同时看 stderr 与具体字段内容，不能只看退出码；
  - MinGW 自带的 `objdump` 不能反汇编 RISC-V，RISC-V 反汇编与 `as`/`ld` 对拍用 `riscv64-unknown-elf-*`（在装好交叉工具链的 Linux 环境执行）。
- **验证要求**：每块改动至少留最小正例 + 一个非法用例并正反都验；改动后跑现行回归脚本链确认旧用例零回归（标注为历史快照的旧脚本含旧预期，不直接当现行基线盲跑）；编码结果与手算值或独立参考脚本、`as`/`readelf`/`objdump` 输出对拍，不能只看“没崩”。未实际运行的测试不得写通过；测试脚本自身出错与被测代码 bug 分开如实记录。

## 9. 提交安全红线

入库内容（含代码、注释、文档、测试 `.s`、脚本）不得包含：密码、token、私钥、个人隐私、本机盘符绝对路径、临时文件或编译产物。提交前确认 pre-commit 钩子已启用并真实运行；被钩子拦截时先修内容，不使用 `--no-verify` 绕过。commit message 写清设计意图与改动范围。
