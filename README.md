# xv6-compiler

本科毕设项目：面向 xv6-riscv 的轻量级安全编译工具链。

> **当前状态**：汇编器 `masm` 已完成规格内 46 条 RV64 指令的汇编与完整 ELF64 目标文件（`ET_REL` `.o`）输出，支持本地标签偏移回填、外部符号重定位与 `.rela.text` 输出。已实测验证：由 `masm` 产出的 `.o` 经 GNU `ld` 链接为 `ET_EXEC` 后，可在 MIT `xv6-riscv`（QEMU）中加载运行并通过系统调用输出结果（第 1 周最小验收事件 A）。此外 `masm` 本体已完成平台适配并集成进 xv6 副本构建：可在 QEMU 的 xv6 shell 内原生汇编全部 7 个正例，产出的 `.o` 与宿主 Linux 版产物 7/7 逐字节一致（SHA256 完全相同）。C 子集编译器 `mcc`、内核内存管理扩充、动态链接与 RELRO 安全机制尚未实现。

## 项目目标与安全范围

把「编辑 → 编译 → 汇编 → 链接 → 运行」整条链在 xv6-riscv 上跑通，并落地可验证的安全机制。

- **编译工具链**：C 子集编译器 `mcc`（规划中）+ 汇编器 `masm`（最小子集，已实现）
- **链接与加载**：静态/动态链接、ELF 解析、`ld.so` 符号解析与运行时重定位（规划）
- **内核支持**：`exec` 增强与内存管理扩充（按任务书规划）
- **安全必做项**：**动态链接后的 GOT 只读保护（RELRO）**——在动态链接器完成符号解析与运行时重定位后、用户代码执行前，将 GOT 等重定位区域设为只读。
- **可裁剪 / 选做方向（当前不作必做承诺）**：完整 NX、共享库完整性校验、完整攻防演示、全量 RISC-V 重定位类型等。GOT 写保护测试等验证工作归实现完成后的测试阶段。

## `masm` 已实现范围

- **词法分析**：标识符、指令/寄存器/标签、十进制与 `0x` 十六进制立即数（负号仅用于十进制）、标点、`.text` / `.globl` 指示符、`#` 注释；兼容 LF 与 CRLF 换行；非法字符、残缺 `0x` 字面量等报错带 `文件:行:列`。
- **符号与标签（pass1/pass2）**：收集本文件标签（须独占一行 `名字:`）与 `.globl` 声明；检测重复定义、操作数位置/角色错误与未声明的未定义符号；允许已 `.globl` 声明但未在本文件定义的外部符号引用。
- **指令编码（pass3，共 46 条 32 位标准指令，不支持伪指令与压缩指令）**：
  - R 型 15 条：`add/sub/sll/slt/sltu/xor/srl/sra/or/and` 与 `mul/div/divu/rem/remu`
  - I 型算术 6 条：`addi/slti/sltiu/xori/ori/andi`；移位 3 条：`slli/srli/srai`（RV64 6 位移位量）
  - 加载 7 条：`lb/lh/lw/ld/lbu/lhu/lwu`；存储 4 条：`sb/sh/sw/sd`
  - 分支 6 条：`beq/bne/blt/bge/bltu/bgeu`；其他 5 条：`lui/auipc/jal/jalr/ecall`
- **立即数校验**：先按指令格式与进制规则校验取值范围及偶数对齐，再掩码取位，超范围报错并阻止产文件，不靠截断蒙混。
- **B/J 标签重定位与回填**：
  - 本文件已定义的标签（含标了 `.globl` 但定义在本文件者）：在 `pass3` 计算节内偏移 `off = addr - slot_off` 回填进机器码，同时照常记录重定位工单。
  - 外部未定义 `.globl` 符号：机器码槽位写入立即数字段为 0 的合法骨架指令字，留待链接器回填，并记录重定位工单。
  - 重定位类型使用 `R_RISCV_BRANCH (16)` 与 `R_RISCV_JAL (17)`，`r_addend = 0`。
- **ELF64 输出**：在内存 `ByteBuf` 中构建 `ET_REL` 目标文件（`e_phnum = 0`，不含程序头），包含 ELF 头、`.text`、`.symtab`、`.strtab`、`.rela.text`、`.shstrtab` 与节头表；`.symtab` 含 NULL 符号、局部在前全局在后，外部未定义符号为 `SHN_UNDEF`。
- **跨平台运行（宿主 + xv6 用户态）**：通过 `-DMASM_XV6` 宏隔离头文件与文件 IO（`io_read_all`/`io_write_all`/`io_perror` 薄封装），调试格式符全部符合 xv6 `printf.c` 白名单（`slice_cstr`/`hex8_str` 8 槽轮转）；既可在 Windows/Linux 宿主编译，也可在 xv6 用户态原生编译链接并运行。
- **错误处理与输出约定**：词法、各 pass、ELF 构建或写盘任一阶段失败均以非 0 退出码结束且不写出残缺目标文件；输出 `.o` 路径由输入 `.s` 路径推导（替换扩展名为 `.o`）；源码错误统一带 `文件:行:列`。

`masm` **当前不支持**：伪指令（`li`/`ret`/`mv`/`call`/`la` 等）、数据段 directive（`.data`/`.string`/`.byte` 等，遇到显式报错）。调用方需直接写标准指令（字符串等可先用 `addi`+`sb` 在栈上构造）。

## 尚未实现（后续规划）

- 数据段 directive 扩展（是否补、何时补需先定规格再改代码）
- C 子集编译器 `mcc`（以旧 `ccpl` 为基础的改造方向，目标是在 xv6 内构建运行）与 `mcc → masm → xv6` 串联
- 内核内存管理扩充（`exec` 增强、`mmap`、COW 等）、musl 移植与动态链接器集成
- 动态链接后的 GOT 只读保护（RELRO）及后期测试验证、静动态链接量化对比

## 目录结构

```text
.
├── masm/
│   ├── Makefile
│   ├── CONTRIBUTING.md   masm 规格摘要、编码与重定位规则、工程与测试规范
│   ├── tools/
│   │   └── extract_xv6_fs.py  离线从 xv6 fs.img 提取指定文件（跨平台对拍工具，纯 Python 标准库）
│   ├── src/
│   │   ├── masm.h        公共类型与跨模块接口
│   │   ├── main.c        入口、文件 IO、输出命名与总控流程
│   │   ├── lexer.c       词法分析
│   │   ├── symtab.c      pass1/pass2：符号表、标签与操作数角色检查
│   │   ├── encode.c      pass3：指令编码、本地回填、重定位账本与 code[] 沉淀
│   │   └── elf.c         纯内存 ByteBuf 构建 ELF64 目标文件（含 .rela.text）
│   └── tests/            正例与负例汇编测试
├── .githooks/            提交前密钥、隐私与本地绝对路径检查（需配置 core.hooksPath）
├── .gitignore
└── README.md
```

构建产物（`masm/build/`、`masm/masm`、`masm/masm.exe`）与测试生成的 `*.o` 均已被 `.gitignore` 忽略，不进入版本库。

## 构建与运行

Windows（MinGW-w64）下在仓库根目录执行：

```powershell
cd masm
mingw32-make -B masm
.\masm.exe tests\test46.s
```

Linux 下执行：

```bash
cd masm
make -B CFLAGS='-Wall -Wextra -Werror' masm
./masm tests/test46.s
```

说明：

- 已验证环境包括 Windows MinGW-w64 以及 Ubuntu 24.04（`gcc 13.3.0`，`-Wall -Wextra -Werror` 零警告编译通过）。交叉链接与反汇编核对使用 RISC-V GNU 工具链（`riscv64-unknown-elf-as/ld/readelf/objdump`，binutils 2.42）。
- **`masm` 在 xv6 内的构建与原生运行（B1–B4 已全部实测通过）**：`masm.h` 与 `main.c` 提供 `MASM_XV6` 条件分支；在 xv6 副本的 `user/` 下以 `masm_*.c` 平铺 5 个源文件并放入 `user/masm.h`，用静态模式规则局部加 `-DMASM_XV6` 编译 5 个 `.o`，再用显式规则链接全部 5 个 `.o` 与 `$(ULIB)`（配合官方 `user/user.ld`）得到 `_masm`（镜像内程序名为 `masm`）。在 xv6 shell 内直接运行 `masm <name>.s`（stdout 打串口，**不要重定向到磁盘文件**）每个正例约 2.1–3.6 秒完成，执行 `sync` 后落盘。完整 Makefile 片段、时间戳与重定向陷阱、跨平台哈希对拍方法见 [`masm/CONTRIBUTING.md`](masm/CONTRIBUTING.md) 第 7.1–7.2 节，离线提取镜像文件用 `masm/tools/extract_xv6_fs.py`。
- **CLI 行为**：`masm` 读取第一个参数作为输入 `.s` 路径（多余参数忽略），输出 `.o` 写到输入同目录同名文件。标准输出包含 token、符号表、各 pass 过程等详细日志；脚本测试建议把 stdout 重定向到日志文件，再用 `readelf`/`objdump` 核对 `.o` 结构与编码。
- 用 `objcopy` 提取 `.text` 时必须显式指定独立输出文件路径，否则 `objcopy` 会原地覆盖输入 `.o`。

`tests/test46.s` 的预期结果：

- 退出码为 0；
- 46 条指令全部编码进入 `.text`（字节偏移连续，每条 4 字节）；
- 生成 `tests/test46.o`，可用 `readelf -h -S -s -r tests/test46.o` 查看 ELF 头、节头、符号表与重定位表。

### 现有测试用例

| 文件 | 预期 |
| --- | --- |
| `tests/test46.s` | 退出 0，46 条指令全部编码，生成 `.o` |
| `tests/test_lex.s` | 退出 0，词法扫描通过，生成 `.o` |
| `tests/test.s` | 退出 0，含标签引用（局部回填并保留重定位工单），生成 `.o` |
| `tests/test_sym.s` | 退出 0，含局部标签、全局标签与已声明未定义外部符号，生成 `.o` |
| `tests/bad_isa.s` | 退出非 0，报非法/规格外指令错误，不生成 `.o` |
| `tests/bad_lex.s` | 退出非 0，词法报错，不生成 `.o` |
| `tests/bad1.s` / `tests/bad2.s` | 退出非 0，不生成 `.o` |
| `tests/bad_sym_undef.s` | 退出非 0（未声明的未定义符号），不生成 `.o` |

## 处理流程

```text
.s 源文件
  → lexer：token 流
  → pass1：收集标签、地址计数与 .globl 全局属性
  → pass2：按指令格式表校验操作数角色、寄存器/立即数合法性及符号引用
  → pass3：编码 32 位机器码写入 code[]；本地标签回填真实偏移、外部标签写骨架立即数 0；两者均记重定位账本
  → elf_build_object：在内存 ByteBuf 中构建含 .text/.symtab/.strtab/.rela.text 的 ELF64 ET_REL 镜像
  → main：单出口检查所有阶段返回 0 后才写盘输出 .o
```

`elf.c` 只向调用方提供的 `ByteBuf` 追加字节，不直接调用文件 IO。`masm` 参与系统级验收的方式是产出合法 `.o` 后交由标准 GNU `ld` 链接成带 `PT_LOAD` 的 `ET_EXEC`，再由目标内核加载执行。

## 开发规范与提交检查

修改 `masm` 前请阅读 [`masm/CONTRIBUTING.md`](masm/CONTRIBUTING.md)（指令与立即数规格、重定位规则、编码安全红线、测试对拍与工具陷阱）。

提交前检查由 `.githooks/pre-commit` 提供（扫描暂存区新增行的密钥、个人隐私与本地盘符绝对路径），启用方式与误报处理见 [`.githooks/README.md`](.githooks/README.md)。钩子的启用与配置属于仓库本地设置，克隆后需按 `.githooks/README.md` 执行一次。
