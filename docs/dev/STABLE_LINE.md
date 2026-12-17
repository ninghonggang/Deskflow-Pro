# 稳定线（Deskflow-TIS）— 与本仓隔离说明

Deskflow-Pro **不**在此仓库维护稳定线构建与部署。日常「只修 bug、不改架构」或 TIS 安装包，请用 **独立目录 + 独立 Git**：

| 项 | 稳定线 | 本仓 Deskflow-Pro |
|----|--------|-------------------|
| 本机目录 | `../deskflow-src` | 本仓库根 |
| 远程 | `github.com/ninghonggang/deskflow` | `github.com/ninghonggang/Deskflow-Pro` |
| 分支 | `feature/clipboard-images` | `main` |
| 构建 | `build-clipboard/` | `build-pro/` |
| Mac 应用 | `/Applications/Deskflow-TIS.app` | `/Applications/Deskflow-Pro.app` |
| AI 交接 | `../deskflow-src/docs/dev/AI_HANDOVER.md` | `docs/dev/AI_HANDOVER.md` |

**禁止**：用 Pro 的 `build-pro` 产物覆盖 `Deskflow-TIS.app`，或在本仓 `win-deploy.sh` 未设环境变量时误以为在部署稳定线（本仓脚本默认 **Pro**）。

从稳定线向 Pro **同步行为修复**（仅用户要求时）：在 `deskflow-src` 定位 commit → cherry-pick / 手工迁到 Pro 的 Adapter 层 → Pro 单测 + A1–A15 真机回归。