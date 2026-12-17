---
name: deskflow-cursor-ops
description: >-
  Deskflow fork Mac↔Windows 开发运维：Cursor Agent 拉起 Mac server、win-deploy、查日志。
  在改剪贴板/部署/ Mac 又退出、24800 无监听时使用。
---

# Deskflow（Cursor）运维

> **在 Deskflow-Pro 仓库内**：只操作 Pro（`build-pro/`、`Deskflow-Pro.app`）。稳定线见 sibling `../deskflow-src/`，勿混用默认脚本目标。

权威设计：`docs/dev/clipboard_lazy_transfer.md`、`docs/dev/AI_HANDOVER.md`。

## Mac server（Cursor Agent · Deskflow-Pro）

**一次性**：系统设置 → 隐私与安全性 → **辅助功能** → 勾选 **Cursor.app** 与 **Deskflow-Pro**（若仍维护 TIS，另勾选 Deskflow-TIS）。

**拉起**（勿 `nohup`、勿 LaunchAgent、勿裸 `deskflow-core`）：

```bash
bash tools/ai/pro-mac-start.sh
bash tools/ai/pro-mac-start.sh --status
```

`mac-start.sh` 在 Pro 仓库内会自动默认 `Deskflow-Pro.app`；稳定线请在 `deskflow-src` 目录执行并设 `DESKFLOW_MAC_APP=/Applications/Deskflow-TIS.app`。

脚本用 `python3` + `subprocess.Popen(..., start_new_session=True)` 起 GUI，由 GUI **QProcess** 拉 `deskflow-core`（TCC responsible process）。

成功：`lsof -nP -iTCP:24800 -sTCP:LISTEN`；`~/deskflow.log` 有 `accepted client connection`，无 `assistive devices does not trust`。

WorkBuddy 等价物是 BashTool **后台任务** `exec`（见 `~/.workbuddy/skills/deskflow-troubleshooting/SKILL.md` §9）。禁止 Agent `pkill -f Deskflow`。

## Windows 部署与日志（Pro）

```bash
bash tools/ai/pro-deploy.sh          # Mac 构建+测试+起 Pro server + Win 部署（推荐）
# 或仅 Win：bash tools/ai/win-deploy.sh   # 默认 push origin main → Deskflow-Pro CI
bash tools/ai/logs.sh --errors
bash tools/ai/logs.sh --grep 'file clip'
bash tools/ai/logs.sh --mac
```

`win-deploy.sh` 默认 **Deskflow-Pro / main**；`pro-deploy.sh` 会设 `DESKFLOW_SKIP_WIN_DEPLOY=1` 可跳过 Windows。

## Mac 本地构建（Pro）

```bash
bash tools/ai/pro-test.sh            # configure build-pro + 剪贴板单测
bash tools/ai/pro-deploy.sh          # 完整构建、安装 /Applications/Deskflow-Pro.app、可选 Win 部署
```

勿提交 `translations/deskflow_*.ts`。