# pre-commit 钩子

提交前自动检查：密钥（gitleaks）、Windows 绝对路径、个人隐私。任一命中即阻止提交。

## 克隆后启用（每台机器执行一次）

    git config core.hooksPath .githooks
    git config hooks.gitleaksPath <gitleaks 可执行文件路径>

未安装 gitleaks 时只跳过密钥扫描，绝对路径与隐私检查照常执行。

## 误报处理

    git commit --no-verify

跳过前须确认确为误报；提交后仍要人工复查 diff。
