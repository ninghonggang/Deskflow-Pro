# 剪贴板三路架构 · Phase 1 状态与完成定义

> **效力**：与 `ARCH_STATUS.md` §1/§6 并列；解释「编排层 as-built」与「§3.4.1 字面完成」之差。  
> **代码基线**：`4bba5b2`（2026-12-28）。**产品闸门**：`ARCH_RECTIFY_2026-12-22.md` §5 G5 + 三路故障隔离专项。  
> **To-Be 硬约束**：`PRO_TARGET_ARCHITECTURE.md` §3.4.1 · 行为真源 `docs/dev/clipboard_lazy_transfer.md` §0 决策 3。

---

## 1. 一句话

**Phase 1 在 Server/编排层已落地大半，但按整改总纲尚未「封口」：**  
`CapabilityRegistry` 仍为 partial、平台剪贴板仍为单适配器 + 全格式 `IClipboard::copy`、G5/三路隔离真机未签收。  
**Windows 仅有一块系统剪贴板（`OpenClipboard`）不可消除**；架构目标是 **逻辑三路 + 调用门禁**，不是三块 OS 剪贴板。

---

## 2. 「完成」的判定（与 `ARCH_RECTIFY` 一致）

同时满足方可将剪贴板 Phase 1 标为 **done**（`ARCH_STATUS` 无相关 `partial`，`USER_GOALS` §7 可写已收口）：

| # | 闸门 | 真源 |
|---|------|------|
| F1 | `ARCH_STATUS.md` 剪贴板相关项 **无 `partial`**（含 `CapabilityRegistry` 或明确移出 Phase 1 范围） | `ARCH_RECTIFY` §「不要中间态」 |
| F2 | **§5 G5** 全项 + **三路故障隔离**（人为失败一路，另两路仍双向可用）有双机同 SHA 日志证据 | `ARCH_RECTIFY` §5、`USER_GOALS` G7 |
| F3 | `PRO_TARGET_ARCHITECTURE.md` §3.4.1 五条硬约束达到 **下文 §4 的「met」或已文档化的「裁决折中」** | §3.4.1 |
| F4 | `tools/ai/arch-lint.sh` 含三路隔离规则且 exit 0；`pro-test.sh` 全绿 | `CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md` 第四步 |
| F5 | 设计索引与 `USER_GOALS` §7 **与本文一致**（禁止「待执行 / Orchestrator partial」等滞后表述） | 本 PR 起生效 |

**未满足 F2/F3 时**：允许 `ARCH_STATUS` 将 Orchestrator / EagerLanes 标 `as-built`，但 **整体 Phase 1 状态必须为 `partial` 或「Phase 1a done / 1b 待做」**——不得对外称「三路架构改完」。

---

## 3. 已落地（Phase 1a · Server / 编排 · 基线 `4bba5b2`）

与 `ARCH_STATUS.md` §1、§6 变更日志（2026-12-24～25）一致，**不要求重复读代码**即可确认方向：

- `ClipboardOrchestrator`、`ClipboardPrimaryTransfer`、`ClipboardOwnership`、异步 `fetchAsync` 路径（C-2 已关闭）
- Per-lane 槽位：`m_text` / `m_image` / `m_file` 与各自 `m_*SeqNum`（C-3）
- `applyEagerLanesFromClipboard`、`BarrierClipboardTextSync` / `BarrierClipboardImageSync` **独立** push（非别名转发）
- `ClipboardEagerLanes` + `ClipboardThreeWayContract.h` + `ClipboardThreeWayIsolationTests`
- `IClipboardHost` 瘦角色拆分（相对 57 虚函数宿主）；`SafeClipboardFilePort`、平台模块注册表
- Lazy 文件开关唯一写点（§2 全局 lazy 表）

---

## 4. §3.4.1 硬约束对照（基线 `4bba5b2`）

| 约束 | 状态 | 说明 |
|------|------|------|
| **独立数据模型** | **partial** | Server 三路 marshall 槽已分；**屏障与 OS 同步仍用** `Clipboard` 全格式容器 + `IClipboard::copy` 扫 `kCopyOrder`（`ARCH_STATUS` C-8 **裁决保留**，见 §5） |
| **独立端口** | **partial** | 域端口 Text/Image/File 已拆；**`MSWindowsClipboard` / `OSXClipboard` 仍为单类**，未拆 `clipboard/text|image|file` 平台模块（Epic **MB-CL**） |
| **独立序号与所有权** | **met（server）** | 三路 seq + `ClipboardOwnership`；平台后台读/setClipboard **仍可能**牵动全剪贴板 |
| **独立开关与故障域** | **partial** | 意图在 Orchestrator；**未通过 G5 隔离专项验收**；现象：改 image `get()` 可波及 file-only 剪贴板 |
| **独立同步入口** | **partial（server）** | `syncClipboards` 分 lane 读 push；**Win `Clipboard::copy` / 后台读** 非 lane-scoped |

---

## 5. 刻意裁决（非遗漏）

| 裁决 | 内容 | 后续 |
|------|------|------|
| **C-8 屏障容器** | `Clipboard.h` 保留为 **Barrier wire / OS marshall 全格式容器**，不并入 lane 槽位 | To-Be 若要求「零共享容器」，属 **Phase 1b 或 MB-CL**，需单独 ADR |
| **单系统剪贴板** | Windows/macOS **仅一块剪贴板**；互斥来自 OS | 平台层实现 **lane-aware API**（file-promise 激活时不跑 image 延迟渲染、后台读只读 file 等） |
| **12-24 代码 vs Tracker 闸门** | `MESH_DEVELOPMENT_TRACKER` 曾写「R1 verified 前不做 Phase 1–4」；2026-12-24 已合入 Phase 1 剪贴板代码 | **以 `ARCH_RECTIFY` Phase 1 为准**；Tracker 闸门指 **Phase 2+ 大 refactor**，见 Tracker 脚注 |

---

## 6. 未完成清单（Epic CT 与 Phase 1b → MB-CL）

**Epic CT（传输 · P0，与 1b 并行）**：见 `docs/design/CLIPBOARD_AND_DATA_TRANSPORT.md` CT-1→CT-5（24802、CLCH/CLBF、数据面 DCLP/FCHK、移除 mesh eager relay）。

**Phase 1b / MB-CL（逻辑三路）**：

1. **文档**：`USER_GOALS`、`CLIPBOARD_AND_DATA_TRANSPORT`、本表与 `ARCH_STATUS` 一致。  
2. **平台 lane 门禁（P0）**：`MSWindowsClipboard` / `MSWindowsComputer` — `filePromiseActive`、仅 CF_HDROP 时 **禁止** `renderDelayedImageClipboardFormats` / 全格式 `copy`；后台读 **file-scoped**。  
3. **Mac↔Win 文件 G5 子集**：延迟 CF_HDROP 接收、CFET 粘贴链；对照 `clipboard_lazy_transfer.md` A1–A15。  
4. **`CapabilityRegistry` / `TransferPolicy`**：decide(payload) 或移入 Epic MB 并更新 `ARCH_STATUS`。  
5. **目录分路 MB-CL**：`clipboard/text|image|file` 平台实现；削减 `Server.cpp` / `*Computer` 重复。  
6. **验收**：`ARCH_RECTIFY` §5 G5 + 三路隔离专项 → `MESH_DEVELOPMENT_TRACKER` G3 转 verified。

---

## 7. 文档真源分工

| 读者问题 | 读哪份 |
|----------|--------|
| 接口是否已接线？ | `ARCH_STATUS.md` §1 |
| Phase 1 算不算完？ | **本文 §2–§4** |
| To-Be 长什么样？ | `PRO_TARGET_ARCHITECTURE.md` §3.4.1、§3.4.2 |
| 控制/数据双 TLS？ | `docs/design/CLIPBOARD_AND_DATA_TRANSPORT.md` |
| 怎么修/怎么验收？ | `ARCH_RECTIFY_2026-12-22.md`、`CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md` |
| 懒传行为？ | `clipboard_lazy_transfer.md` |

---

## 8. 变更记录

| 日期 | 说明 |
|------|------|
| 2026-12-30 | 传输 To-Be：`CLIPBOARD_AND_DATA_TRANSPORT.md`；§6 增 Epic CT |
| 2026-12-28 | 初版：统一 Phase 1 完成定义、§3.4.1 对照、C-8/OS 剪贴板裁决、Phase 1b backlog |