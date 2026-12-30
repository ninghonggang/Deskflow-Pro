# 功能开发债队列（开发排期 · 非 R1 签收）

> **维护**：完成一项标 `done` 并写落点；与 **`MESH_DEVELOPMENT_TRACKER.md`** 双向同步。  
> **真机签收**：R1 / D01 只记在 TRACKER Release 表，不入本队列「完成」。

**最后更新**：2026-12-23

---

## 执行顺序（当前 P0：双端连上 + 能跨屏）

| 序 | ID | 任务 | 状态 | 说明 |
|----|-----|------|------|------|
| **S1** | P0-CONN-3 | `src/` 变更提交 + **win-deploy**；Mac/Win 指纹一致 | `done` | `5f5ae83` deploy 2026-12-23 |
| **S2** | P0-CONN-1 | Win **入站**稳定：`client "DESKTOP-0J9OKKC" has connected` | `partial` | `mesh-r1-stability.sh` PASS；R1-4 待 TRACKER verified |
| **S3** | P0-CONN-2 | Mac **出站**：修 exit **15** 重启风暴；UI 勿长期「出站未启动」 | `done` | `bf3b005`；10:10 后无新 restart 风暴 |
| **S2b** | P0-CONN-1 | R1-4 自动化：`tools/ai/mesh-r1-stability.sh` | `done` | 2026-12-23 现场 PASS |
| **S4** | P0-CONN-5 | 握手/TLS 链路验收（排除 `opening new socket` 无 connected） | `todo` | 对齐 `FingerprintDatabase`、groupKey |
| **S5** | P0-CONN-4 | 布局邻接：`deskflow-pro-server.conf` / 布局页 DESKTOP 在 Mac 右侧（或用户边） | `todo` | B-06；必要时一次 `sync-mesh-layout.sh` |
| **S6** | — | **R1-6** 越界双向 + `switch` 日志 | `partial` | 1h 窗 34× switch；`mesh-m0-8-signoff.sh` |
| **M0-8** | M0-8 | **R1 + D01 签收** | `in_progress` | 证据 `docs/dev/evidence/R1_signoff_latest.txt` |
| **S7** | ROAM-2 | 只改 Win IP，**90s** 内双向恢复（`MESH_PEER_ROAMING.md`） | `todo` | 代码已有 `2301a8a` |
| **S8** | ROAM-3 | UI/pairing **stale IP**（如 `.19` vs 本机 `.53`）刷新逻辑 | `done` | mesh plan host + LastPeerHost UI |
| **S9** | P0-GUI-2 | 全屏/最大化阻止越界 **设置页**可见 | `done` | `ServerConfigDialog` 两复选框 |
| **S9b** | P0-GUI-3 | Mac **Dock 图标**（仅「关闭到托盘」时隐藏） | `done` | `hide()` 不再默认 Accessory |
| **S7** | ROAM-2 | 改 Win IP **90s** 恢复 | `partial` | `mesh-roam-smoke.sh`；需真机改 IP |
| **S10** | M0-11 | B-01~B-06 矩阵逐项附日志证据 | `todo` | `MESH_PRODUCT_SPEC.md` §2 |

---

## 架构整改（R1 verified 前仅 Phase 0）

| 序 | ID | 任务 | 状态 |
|----|-----|------|------|
| A1 | ARCH-0.2 | 止血补丁按主题拆 commit + `.gitignore`（dmg、`.workbuddy-ai/`） | `todo` |
| A2 | ARCH-0.4 | `logs.sh` Win 路径、`mesh-d01-evidence.sh`、构建 SHA 入启动日志 | `partial` | `win-deploy`/`deploy-final` 连接复检 |
| A3 | ARCH-0.5 | 双机 §5 基线取证归档 | `blocked` |
| — | ARCH-1~4 | Phase 1–4 全表 | `todo`（**闸门**：R1 后） |

---

## 近期已完成（不入上表）

| ID | 摘要 | 日期 |
|----|------|------|
| P0-GUI-1 | Mac 托盘：`MainWindow::setTrayIcon` Pro 资源回退 + `Deskflow.icns` | 2026-12-23 |
| ARCH-0.1 | macOS 文件 promise 主线程 fetch（P0-1） | 2026-12-23 |
| M0-10 代码 | ShareMouse 式漫游 hint/重发现（`2301a8a`） | 2026-12-23 |
| WP-4b / M3-INSW / D-01-clip 等 | 见 2026-12-20 历史表 | 2026-12-20 |

---

## 明确不在此队列

- 用户 **R1 / D01 verified** 签字（TRACKER Release 表）
- `translations/*.ts`、ShareMouse `.dmg`、`.workbuddy-ai/` 入库
- QML、覆盖 Deskflow-TIS（剪贴板 **24802 数据通道** 见 Epic CT，非 ShareMouse 6555 复刻）
- Phase 1–4 大 refactor（除非 R1 已 verified）

---

## 2026-12-20 历史（队列曾清空）

<details>
<summary>展开</summary>

| ID | 摘要 |
|----|------|
| WP-1B | lazy 全链注入 |
| WP-4b-slot / WP-4b-1 / WP-4b-2 | Orchestrator + slot store |
| M3-INSW | mesh-outbound IPC + switch hint |
| M4-panic-cfg | Mesh panic 设置 |
| D-04-linux / D-11-disk / D-01-clip / MB-CL-img / WP-6-doc | 见 TRACKER |

</details>