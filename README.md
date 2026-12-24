# xv6-compiler

本科毕设项目：面向 xv6-riscv 的轻量级编译工具链与安全加固。

> **当前状态（2026-12-24）**：汇编器 `masm` 已跑通 `.s` → ELF64 `.o` 的基础链路，支持 46 条 RV64I / M 扩展指令；C 子集编译器、链接器、动态链接与安全加固尚未实现。

## 项目目标

把「编辑 → 汇编/编译 → 链接 → 运行」整条链在 xv6-riscv 上跑通，并在其上完成可复现的安全加固与攻防演示。

- **工具链**：面向 xv6-riscv 的 C 子集编译器与汇编器
- **链接**：静态链接、动态链接、ELF 解析、`ld.so` 符号解析与重定位
- **安全加固**：GOT 只读（RELRO）、段权限（NX）、共享库完整性校验
- **攻防演示**：对比加固前后的实际效果，用可复现数据说明差异

以上为项目总目标；当前仅有 `masm` 汇编器的基础部分落地，其余仍在规划中。

## 当前进度

### 已实现（`masm`）

- **词法分析**：标识符、指令/寄存器/标签、十进制与 `0x` 十六进制立即数、标点、`.text` / `.globl` 指令、`#` 注释；兼容 LF 与 CRLF 换行。
- **符号与标签**：两遍扫描收集标签与 `.globl` 全局符号；检测重复定义、参数位置错误与未声明的未定义符号；允许已声明全局符号作为未定义外部引用。
- **指令编码**：共 46 条指令。
  - R 型 15 条：`add/sub/sll/slt/sltu/xor/srl/sra/or/and` 与 `mul/div/divu/rem/remu`
  - I 型算术 6 条：`addi/slti/sltiu/xori/ori/andi`
  - 移位 3 条：`slli/srli/srai`
  - 加载 7 条：`lb/lh/lw/ld/lbu/lhu/lwu`
  - 存储 4 条：`sb/sh/sw/sd`
  - 分支 6 条：`beq/bne/blt/bge/bltu/bgeu`
  - 其他 5 条：`lui/auipc/jal/jalr/ecall`
- **立即数校验**：按指令格式检查取值范围与 2 字节对齐，超范围直接报错，不靠掩码静默截断。
- **重定位账本**：B 型分支与 `jal` 的标签引用记录 `R_RISCV_BRANCH(16)` / `R_RISCV_JAL(17)`，对应机器码槽位先写 4 字节 0 占位。
- **ELF64 输出**：在内存中生成 ET_REL 目标文件，包含 ELF 头、`.text`（真实机器码）、`.shstrtab`、`.symtab`、`.strtab` 与节头表。
  - `.symtab` 含第 0 项 NULL 符号，局部符号在前、全局符号在后；
  - 已定义符号的 `st_shndx` 指向 `.text`，`st_value` 为节内字节偏移；
  - 未定义外部符号记为 `SHN_UNDEF`，`st_value` 为 0。
- **错误处理与输出约定**：词法、各 pass、ELF 构建或写盘任一阶段失败均返回非 0 退出码，且不写出目标文件；输出文件名由输入路径推导（替换/追加 `.o`），错误信息统一为 `文件:行:列: error: 原因`。

### 尚未实现

- `.rela.text` 重定位节输出与 B/J 标签回填（目前只记录重定位账本并保留 4 字节占位）
- C 子集编译器前端与代码生成
- 链接器、动态链接与 musl 接入
- xv6-riscv 内核/用户态集成
- RELRO / NX / 完整性校验与攻防演示

## 目录结构

```text
.
├── masm/
│   ├── Makefile
│   ├── src/
│   │   ├── masm.h       公共类型与跨模块接口
│   │   ├── main.c       入口、文件 IO、输出命名与总控流程
│   │   ├── lexer.c      词法分析
│   │   ├── symtab.c     pass1/pass2：符号表、标签与操作数角色检查
│   │   ├── encode.c     pass3：指令编码、机器码缓冲与重定位账本
│   │   └── elf.c        纯内存 ByteBuf 构建 ELF64 目标文件
│   └── tests/           正例与负例汇编测试
├── .githooks/           提交前密钥、隐私与绝对路径检查
├── .gitignore
└── README.md
```

构建产物 `masm/build/`、`masm/masm`、`masm/masm.exe` 与测试生成的 `*.o` 均已被 `.gitignore` 忽略，不进入版本库。

## 构建与运行

当前验证环境：Windows + MinGW-w64（x86_64，gcc 8.1.0、GNU Make 4.2.1、GNU readelf 2.30）。以下命令已实测通过。

Windows PowerShell：

```powershell
cd masm
mingw32-make -B masm
.\masm.exe tests\test46.s
```

Linux / macOS / Git Bash：

```bash
cd masm
make
./masm tests/test46.s
```

`test46.s` 的预期结果：

- 退出码为 0；
- 标准输出打印 46 条指令编码（形如 `line 68: ecall = 0x00000073`）；
- 生成 `tests/test46.o`，可用 `readelf -h -S -s tests/test46.o` 查看节头与符号表。

### 测试用例

| 文件 | 预期 |
| --- | --- |
| `tests/test46.s` | 退出 0，46 条指令全部编码，生成 `.o` |
| `tests/test_lex.s` | 退出 0，词法扫描通过，生成 `.o` |
| `tests/test.s` | 退出 0，含前向标签引用的基础程序，生成 `.o` |
| `tests/test_sym.s` | 退出 0，含局部标签、全局标签与未定义外部符号，生成 `.o` |
| `tests/bad_isa.s` | 退出 1，报 6 条错误，不生成 `.o` |
| `tests/bad_lex.s` | 退出 1，不生成 `.o` |
| `tests/bad1.s` / `tests/bad2.s` | 退出 1，不生成 `.o` |
| `tests/bad_sym_undef.s` | 退出 1（未声明的未定义符号），不生成 `.o` |

## 处理流程

```text
.s 源文件
  → lexer：token 流
  → pass1：收集标签、符号及其全局属性
  → pass2：按指令格式校验操作数位置、寄存器/立即数角色与符号引用
  → pass3：编码 32 位机器码写入 code[]，记录 B/J 标签重定位账本
  → elf_build_object：在内存 ByteBuf 中构建 ELF64 镜像
  → main：单出口检查所有阶段成功后写盘
```

`elf.c` 只向调用方提供的 `ByteBuf` 追加字节，不直接调用文件 IO；文件读写集中在 `main.c`，便于后续把 ELF 构建移植到没有 stdio 的 xv6 环境。

## 后续计划

1. 补齐 `.rela.text` 节输出。
2. 完成层 6：PC 相对分支/跳转地址计算与重定位回填。
3. 推进 C 子集编译器、链接器与 xv6-riscv 集成。
4. 在完整工具链上落地并验证 RELRO / NX / 完整性校验。

## 关联

- 本仓库为毕设主线项目，同时承载 xv6-riscv 内核侧扩展。
- 提交前检查由 `.githooks/` 提供，启用方式与误报处理见 [`.githooks/README.md`](.githooks/README.md)。