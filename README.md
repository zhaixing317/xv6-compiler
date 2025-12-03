# 编译过程的生成文件没有删除，测试用例的结果都存在test_results中，该目录最后有整个的测试结果汇总，汇总的最后是成功通过的用例总结;并且每一个测试用例的分支下有对应的运行情况总结;
# ccpl 仓库（编译器 + 虚拟机 测试套件）

这是一个小型实验编译器项目的工作区（ccpl），包含：

- `ccpl/`：编译器源代码（C++）和测试用例（`.m` 源文件）。使用 Meson + Ninja 构建。
- `subject/`：配套的汇编器与虚拟机（asm、machine），用来把编译器生成的汇编组装并运行，通常通过 `make` 构建。
- `test_inputs/`：若某些测试需要标准输入（`input`），对应文件名为 `<test>.stdin`，运行时会把该文件的内容重定向到虚拟机的 stdin。
- 根 Makefile：提供便捷的测试脚本（单测与全量测试），以及测试产物整理到 `test_results/` 目录的功能。

本文档说明如何构建、运行、调试和格式化代码。

---

## 先决依赖（示例）

在 Ubuntu/Debian 下，通常需要安装：

- meson, ninja
- g++ / gcc
- make, flex, bison（用于 `subject/`）
- timeout（通常在 coreutils 中）

示例（按需执行）：

```bash
sudo apt update
sudo apt install -y meson ninja-build build-essential flex bison clang-format coreutils
```

---

## 构建

1. 构建 `ccpl`（在 `ccpl/` 下使用 Meson）：

```bash
cd ccpl
# 第一次运行（或需要重配置）
meson setup build
meson compile -C build
# 或者直接：ninja -C build
```

构建完成后，可执行文件位于 `ccpl/build/ccpl`。

2. 构建 `subject`（汇编/虚拟机）：

```bash
cd subject
make
```

构建完成后会生成 `subject/asm` 和 `subject/machine` 两个可执行文件。

---

## 使用示例 — 单个测试运行

仓库根目录提供了一个 `Makefile`，可以用来编译并运行单个测试：

```bash
# 使用 Makefile 的 all 目标运行单个测试（在环境变量 test 里指定测试名）
make test=loop all

# 这将做的事：
# 1. 用 ccpl 编译 ccpl/test/loop.m -> test_results/loop/loop.s
# 2. 用 subject/asm 把 .s 变成 .o（放在 test_results/loop/）
# 3. 用 subject/machine 运行 .o，并把输出写到 test_results/loop/run.log
```

如果测试需要 stdin，Makefile 会在存在 `test_inputs/<test>.stdin` 时自动把它重定向给虚拟机。

---

## 运行全部测试

在仓库根目录运行：

```bash
make TEST_TIMEOUT=15 test-all
```

- `TEST_TIMEOUT`（秒）指定每个测试的最大执行时间（默认值可在 Makefile 中找到）。
- 所有每个测试的生成文件与运行日志会放在 `test_results/<test_name>/` 里。
- 汇总日志位于 `test_results/test-results.log`，并会在控制台打印通过/失败统计。

---

## 输出与调试

- 生成的汇编：`test_results/<test>/<test>.s`
- 生成的对象：`test_results/<test>/<test>.o`
- 运行日志：`test_results/<test>/run.log`（包含程序输出和虚拟机统计信息）
- 汇总日志：`test_results/test-results.log`

如果遇到“无限输出”或长时间运行的情况，可增大 `TEST_TIMEOUT` 或检查优化器生成的 TAC（编译器会在控制台/日志中输出“=== Optimized TAC ===”段以帮助诊断）。

---

## 编译器优化开关

`ccpl` 可通过 `-o` 选项打开 TAC 级别的优化（常量折叠、CSE、死码删除等）。示例：

```bash
./ccpl/build/ccpl -o ccpl/test/loop.m /tmp/loop.s
```

注意：仓库历史上针对优化器也做过临时保守化修改（为避免错误的跨块/循环间的常量传播而临时禁用了一些传播优化）。如果你需要调试优化器，请查看 `ccpl/src/modules/opt.cc`。

---


## 清理

仓库根目录的 `Makefile` 提供 `clean` 目标，会删除生成的 `.s`/`.o` 和 `test_results/` 目录：

```bash
make clean
```

构建目录 `ccpl/build` 需要在 `ccpl/` 下用 Meson/Ninja 清理：

```bash
cd ccpl
meson setup build --reconfigure   # 或者重新配置
ninja -C build clean
```


