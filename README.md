# Deskflow-Pro

**Deskflow-Pro** 是从 [ninghonggang/deskflow](https://github.com/ninghonggang/deskflow)（分支 [`feature/clipboard-images`](https://github.com/ninghonggang/deskflow/tree/feature/clipboard-images)）拆出的**独立演进仓库**，用于架构重构（剪贴板文件端口、能力注册、Linux 扩展等）。

本仓库**不会**替代日常使用的 **Deskflow-TIS**（本机 `/Applications/Deskflow-TIS.app`，构建目录 `build-clipboard/`）。两套源码与构建产物请分开维护。

## 架构

见 [docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md](docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md)（含 Mermaid 架构图与演进路线图）。

## 构建（建议）

```bash
cmake -S . -B build-pro -DCMAKE_BUILD_TYPE=Release
cmake --build build-pro
```

请勿在本仓使用 `build-clipboard/`，避免与稳定线构建产物混淆。

### 独立单测（不依赖 ninghonggang/deskflow）

```bash
bash tools/ai/pro-test.sh
```

仅构建 `build-pro/` 并运行剪贴板相关单元测试。

## 与稳定线的关系

| 仓库 | 用途 |
|------|------|
| [ninghonggang/deskflow](https://github.com/ninghonggang/deskflow) `feature/clipboard-images` | Mac↔Win 文件懒传等已验收能力 |
| **本仓库 Deskflow-Pro** | 端口化 / 多平台扩展实验 |

## 许可

与上游 Deskflow 相同（见 `LICENSE`）。