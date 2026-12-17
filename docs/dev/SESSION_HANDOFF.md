# 会话交接（2026-12-17 · Cursor 升级前）

> 新开对话或升级 Cursor 后：**先读本文件 +** `.cursor/skills/deskflow-pro-development/SKILL.md` **+** `docs/dev/AI_HANDOVER.md`。

## 边界（务必遵守）

| 改 | 不改（除非用户明说） |
|----|----------------------|
| `Deskflow-Pro`（`github.com/ninghonggang/Deskflow-Pro` `main`） | `deskflow-src` / `ninghonggang/deskflow` / `/Applications/Deskflow-TIS.app` |
| `/Applications/Deskflow-Pro.app` | 稳定线构建目录 `build-clipboard/` |

## 当前环境快照

| 项 | 状态 |
|----|------|
| Mac Server | `Deskflow-Pro.app`，`deskflow-core server` 监听 **`:24800`**（升级前 PID 约 59235） |
| Mac IP | `192.168.0.53`，screen `NhgMacBook` |
| Windows Client | `DESKTOP-0J9OKKC`，**当前 IP `192.168.0.17`**（DHCP，勿用文档里的 `.51`） |
| Pro `main` HEAD | **`3c8db6e`** — `fix(win): include memory for unique_ptr...` |
| Windows 已部署构建 | **`3c8db6ec7` 制品**（`/tmp/deskflow-win-3c8db6ec7.zip`），**09:15 `DEPLOY_OK`**，`CONNECTED` → `192.168.0.53:24800` |
| Mac 构建 | `build-pro/`，脚本 `tools/ai/pro-deploy.sh`、`pro-mac-start.sh`、`pro-test.sh` |

## 本对话刚完成的事

1. **解释 `192.168.0.51`**：旧脚本默认 / 过时台账，不是当前连接；日志 `accepted client connection` **不含 IP**（见 `ClientListener.cpp`）。
2. **`tools/ai/resolve-win-host.sh`**：`lsof` 从 `deskflow-core server` 的 ESTABLISHED 解析对端 IP；`win-deploy.sh`、`logs.sh` 已接入。
3. **Windows 部署**：手动 scp + `deploy-final.ps1` 到 **`.17`**（因当时未 commit 的解析脚本 + 旧默认连错 `.51`）。
4. 上级目录 **`001-Deskflow/CLIENTS.md`** 当前 IP 已改为 `.17`；Pro **`AI_HANDOVER.md`** 已补充 DHCP / resolve 说明。

## 工作区未提交（Pro）

```
 M docs/dev/AI_HANDOVER.md
 M tools/ai/logs.sh
 M tools/ai/win-deploy.sh
?? tools/ai/resolve-win-host.sh
?? docs/dev/SESSION_HANDOFF.md   # 本文件
```

升级 Cursor 后若要固化：**commit + push `main`**（建议信息：`chore(ai): resolve Windows host from deskflow TCP peer`）。

## CI / 部署命令

```bash
cd /Volumes/NhgWork/01-work/99-我的资料/MyProgram/001-Deskflow/Deskflow-Pro

# Windows IP（客户端已连 Mac 时）
bash tools/ai/resolve-win-host.sh --print

# Pro 全流程：Mac 构建 + 可选 Win CI 部署（会设 Deskflow-Pro / main）
bash tools/ai/pro-deploy.sh          # 见脚本内 DESKFLOW_DEPLOY_WIN

# 仅 Windows（win-deploy 默认已是 Deskflow-Pro / main）
bash tools/ai/win-deploy.sh

# 日志
bash tools/ai/logs.sh --errors
bash tools/ai/logs.sh --mac
```

**升级前 CI**：`gh run list --repo ninghonggang/Deskflow-Pro` 曾有一轮 **`main` workflow_dispatch `49948280920` in_progress**（约 01:11 UTC）；成功后可用新 artifact 再部署，不必重复用 `3c8db6e` zip。

## 架构 / 后续开发

- **Phase 1**（端口、`CapabilityRegistry`、`SafeClipboardFilePort`、模块注册）已在 `main`（`bf89992` 等）。
- **Phase 2**：大块 COFR/CFET 编排仍在 `Server.cpp`，按 `docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md` 继续抽到 Orchestrator。
- 行为验收：`docs/dev/clipboard_lazy_transfer.md`；真机剪贴板用 **Pro Mac + Pro Win** 对照回归。

## 稳定线 `deskflow-src`（勿动）

- 分支 `feature/clipboard-images`；工作区有 **translations 脏文件**，与 Pro 无关，不要误提交到 Pro。

## 用户意图（上下文）

- Agent **自建、自部署、自查日志**，不要指挥用户手工操作。
- Windows DHCP 后 Agent 应 **自动跟 TCP 对端**，不靠死 IP。

---

*生成：2026-12-17 本地上午；用户去升级 Cursor。*