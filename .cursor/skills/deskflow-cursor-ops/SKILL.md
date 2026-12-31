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

**Agent 约定**：Windows 部署由 Agent 执行（`win-deploy.sh` / `pro-deploy.sh`），不要要求用户本机手动跑部署；默认 `DESKFLOW_WIN_HOST=192.168.0.19`。部署后核对 `deploy-final.out`，并按 **`deskflow-pro-dev-knowledge` §7** 验收双侧连通。

**禁止**用脚本写入 `mesh-outbound-client.ini` / TLS 指纹（由 GUI `SymmetricMeshUseCase` 自动生成）。部署后仅允许：

1. `deploy-final.ps1` 或 `fix-pro-desktop-mode.ps1`：**只改** `processMode=1` / `startCoreWithGui=true`，然后起 GUI。
2. 可选 `fix-mesh-two-computer-layout.ps1`：**仅** server 布局文件，不碰 pairing/mesh。
3. 验收：Win 应有两只 `deskflow-core`（server + mesh-outbound）；见 `win-diag-processes.ps1` + `logs.sh` 双侧 `has connected`。

**自动 Win 部署（用户约定 · 2026-12-18）**：凡改动会影响 Windows 运行时的代码（`src/` 下 core、gui、server、client、deskflow/mesh、platform 等），在本轮任务末尾 **Agent 应主动** `git commit`（若尚未提交）+ `bash tools/ai/win-deploy.sh`，不要等用户提醒「Win 没更新」。仅改 Mac 脚本/文档时可跳过。`win-deploy.sh` 要求推送到 `origin/main` 的提交与 CI 一致；有未提交 `src/` 时先提交或向用户说明无法让 CI 打出本地 diff。

```bash
bash tools/ai/pro-deploy.sh          # Mac 构建+测试+起 Pro server + Win 部署（推荐）
# 或仅 Win：bash tools/ai/win-deploy.sh   # 默认 push origin main → Deskflow-Pro CI
eval "$(bash tools/ai/resolve-win-host.sh)"   # DHCP：从 :24800 ESTABLISHED 解析 Win SSH 主机
bash tools/ai/logs.sh --errors
bash tools/ai/logs.sh --grep 'file clip'
bash tools/ai/logs.sh --mac
```

**日志纪律（用户约定 · 2026-12-24）**：部署、mesh/ROAM、连通类任务结束时 Agent **必须自己**跑上面日志命令并写入回复结论；**不得**要求用户粘贴 `deskflow.log`、看主界面徽章或贴截图。完整 **G1 自测门禁**（24800 LISTEN、双侧 `mesh outbound peer connected`、禁 reclaim 拉锯等）见 `.cursor/rules/deskflow-pro-agent-delivery.mdc` §G1 自测门禁。Mac core 默认 `~/deskflow.log`，GUI 默认 `/tmp/gui-launch.log`（与 `pro-mac-start.sh` 一致）。Win 主机：`logs.sh` 内部会 `resolve-win-host`；无 ESTABLISHED 时 fallback `192.168.0.20`，若 SSH 失败先用 `lsof -nP -iTCP:24800 -sTCP:ESTABLISHED` 或 `DESKFLOW_WIN_HOST=<peer>` 再拉日志。

**mesh 连通速查**（详见 `.cursor/rules/deskflow-pro-agent-delivery.mdc` §日志指纹）：
- `mesh outbound peer connected` — 本机出站 mesh 已连上。
- `fingerprint does not match` + `disconnected client before accept` — 入站 TLS 信任问题（例：Win mesh-outbound 指纹 `76D97691…` 未写入 Mac `Library/Deskflow Pro/tls/trusted-clients`）。
- `mesh ROAM: inbound peer` — 入站反拨地址已上报 GUI。

`win-deploy.sh` 默认 **Deskflow-Pro / main**；`pro-deploy.sh` 会设 `DESKFLOW_SKIP_WIN_DEPLOY=1` 可跳过 Windows。

## Mac 本地构建（Pro）

```bash
bash tools/ai/pro-test.sh            # configure build-pro + 剪贴板单测
bash tools/ai/pro-deploy.sh          # 完整构建、安装 /Applications/Deskflow-Pro.app、可选 Win 部署
```

勿提交 `translations/deskflow_*.ts`。