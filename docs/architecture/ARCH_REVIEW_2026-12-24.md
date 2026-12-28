# Deskflow-Pro 整体架构 / DDD 规划 / 级联故障审核（2026-12-24）

> **基线**：HEAD `f613c61`；只读审核，未改动任何 C++ 代码。  
> **执行单**：`docs/dev/CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md`（Phase 1 强化执行单）。  
> **关联**：`ARCH_RECTIFY_2026-12-22.md`（整改总纲）、`PRO_TARGET_ARCHITECTURE.md`（to-be）、`ARCH_STATUS.md`（as-built）、`docs/dev/clipboard_lazy_transfer.md`（剪贴板行为真源）。

---

## 0. 一句话结论

**不是「全混成一坨」，也不是「按 DDD 设计好了」——是「DDD 骨架 + 共享内核 + 同步端口」的中间态。**  
规划上四个限界上下文、剪贴板三路（文本/图片/文件）分得很清楚；代码里三者却共用同一个 `Clipboard` 对象、同一个 `ServerClipboardSlot`、同一个 57 虚函数 `IClipboardHost` 与同一条同步 `FilePromiseFetch` 流程。因此「改连接 → 坏粘贴 → 坏文件 → 坏图片」不是巧合，而是共享状态的结构性必然。

---

## 1. 架构与 DDD 规划：规划 vs 落地

真源：`PRO_TARGET_ARCHITECTURE.md`（To-Be）、`ARCH_STATUS.md`（As-Built）、`ARCH_RECTIFY_2026-12-22.md`（整改总纲）。

| 维度 | 规划（To-Be） | 实际代码（As-Built，HEAD `f613c61`） |
|------|---------------|--------------------------------------|
| 限界上下文 | Connection / Layout / Input / Clipboard 四域禁止互 include 平台头、禁止直读 wire 魔术字节 | `src/lib/deskflow/` 建了 `connection/ discovery/ layout/ input/ clipboard/ mesh/ pairing/ ipc/` 目录，但编排中心仍在 `Server.cpp`（2400+ 行）与 `Client.cpp` |
| 剪贴板分路 | `clipboard/text\|image\|file` 三路独立端口；`clipboard_lazy_transfer.md` §0 决策 3 明确「**文本/图片保持原有同步方式，不与文件走同一路径**」 | **三路未切开**：`IClipboard.h:60-72` 一个 `Format` 枚举含 Text/HTML/Bitmap/PNG/.../FileList；`Clipboard.h` 的 `m_added[TotalFormats]`/`m_data[TotalFormats]` 一槽装全部格式；`IClipboardImageSync.h` 只是 `using IClipboardImageSync = INonFileClipboardSync;`；`BarrierClipboardImageSync::pushToActive` 直接转发 `BarrierClipboardTextSync::pushToActive` |
| 策略模式 | `SwitchPolicy` 值对象注入、`SwitchConditionRegistry::fromPolicy`、`SwitchDecision{allowed, reason}` | `Server.cpp:945` `static const SwitchConditionRegistry` 硬编码，`:921` 直读 `Settings::value`，blocked 原因二次判定 |
| 静态插件 | `registerXxxModule()` 注册表、无静默默认 | `PlatformClipboardModuleRegistry` 有 `isFallback()` 静默降级；`IPlatformComputer.h:170` `fileClipboardPromiseActive()` 默认 `return false` |
| 端口契约 | 异步 `IFilePromiseProvider::fetchAsync`，零 `wait_for`/`pumpOnce`/`sleep` | `IClipboardFilePort.h:22` 仍是同步 `FilePromiseFetch`；`ClipboardOrchestratorFileClipboard.cpp:151/160` `wait_for` + `pumpOnce`；`IClipboardHost.h:41-50` `ClipboardFileFetchState` 带 `condition_variable` |
| 端口宿主 | 按角色拆 5 个瘦接口（SlotStore / PrimaryTransfer / PeerTransport / PolicyView / UiPort） | `IClipboardHost.h` **57 个纯虚函数**，横跨槽位、wire、IPC、UI、策略、事件队列、事件泵；`ARCH_STATUS.md:17` 自标 `partial` |
| 输入所有权 | `InputOwnershipService` 单一状态机 → O-25 单进程双角色 | 每机双 core + IPC 原子 + D-01b 时间窗/位移阈值启发式（`kMeshBorderSwitchGraceMs`、`kReclaim*`、`nudgeCursorOffJumpZone`） |

**判定**：DDD 有骨架、无纯度。`ARCH_STATUS.md` 中 `ClipboardOrchestrator`、`CapabilityRegistry/TransferPolicy` 仍为 `partial`，说明切分尚未收口。

---

## 2. 级联故障的真实传导链（带文件:行证据）

```
连接/握手变更 ──► 能力位 / lazy 开关 / seq 归零 ──► 共享 ServerClipboardSlot
                                                        │
                              ┌─────────────────────────┴─────────────────────────┐
                              ▼                                                   ▼
                     eager 文本 / 图片                                    文件 offer / promise
                  IClipboard::marshall 同一 blob                 syncClipboardFileOffer 命中即跳过
                              └──────────── 同一槽位互斥 ───────────────────────────┘
```

### 2.1 改连接 → 影响双机粘贴

- `Server.cpp:2323` 客户端接入时 `m_clipboardOrchestrator.registerPeerCapabilities(name, client->fileClipboardSupported())`；
- `Server.cpp:2338-2342` 重连时 `resetFileOffer(id)` 并把 `clipboard.m_clipboardSeqNum = 0`；
- `Server.cpp:2359` `m_computer->applyLazyFileClipboardPolicy(ClipboardOrchestrator::lazyFileClipboardEnabled())`；
- `Server.cpp:582` / `:1874` 切屏时 `syncClipboardsBeforeInput()` / `syncClipboardsWhenMouseIdle()`；
- **现场实证 `5535297`**：为让 D-01 出站 core 不安装 COFR、把 offer 中继给 primary core，在 `Client::setOptions()` 里用本地 `Settings::Server::EnableClipboard` **覆盖服务端 hello 的 `m_enableClipboard`**——一个连接选项直接改写整条剪贴板链路。

### 2.2 改粘贴 → 影响文件复制

- `Server::syncClipboards()`（`:1559-1580`）在同一循环内：`if (m_clipboardOrchestrator.syncClipboardFileOffer(id)) continue;` 否则才 `defaultNonFileClipboardSync().pushToActive(...)`。文件 offer 与 eager 同步是同一槽位上的互斥分支。
- `ClipboardOrchestratorContentChanged.cpp:54-74`：先 `primaryGetClipboardFilePaths` → `tryHandlePrimaryFileOffer`；路径读取失败且 marshall 含文件 → `scheduleSyncWhenMouseIdle()` + `return true`，直接短路 eager 同步。
- 同文件 `:110-120`：一次内容变更同时 `Clipboard::copy` 覆盖全部格式、清空全部 `fileOffer*` 字段、`stopAllFileSenders("superseded")`、`failPrimaryReceive()`。
- `ClipboardOrchestratorGrab.cpp:28-41`：`kOfferEchoIgnoreWindow = 2s` 时间窗同时决定三类内容的 grab 是否被吞。

### 2.3 改文件复制 → 影响图片粘贴

- `IClipboard.h:60-72` `Format` 把 Text/HTML/Bitmap/GIF/SVG/PNG/JPEG/RTF/WebP/TIFF/FileList 全放进一个 `Clipboard`；`Clipboard.h` 的 `m_added[TotalFormats]` / `m_data[TotalFormats]` 一槽存全部格式。
- `BarrierClipboardImageSync::pushToActive` **直接转调 `BarrierClipboardTextSync::pushToActive`**，`IClipboardImageSync` 只是 `INonFileClipboardSync` 的别名——文本与图片没有独立管线。
- 文件 offer 一置位（`fileOfferActive`），`syncClipboards` 直接 `continue`，**图片与文本一起被跳过**。

### 2.4 提交历史佐证：仍在症状层叠补丁

从 HEAD `f613c61` 往回看，最近修复并未按 `ARCH_RECTIFY_2026-12-22.md` Phase 0–4 收敛，而是继续在共享状态上叠补丁：

| commit | 症状 | 触达面 |
|--------|------|--------|
| `bf0c313` | relay mesh-outbound file offers | **25 文件 +382 行**，横跨 Client / ServerProxy1_9 / ServerApp / ClipboardOrchestrator* / IClipboardHost / NullClipboardHost / ServerClipboardSlotStore / CoreIpc / MeshOutboundFileRelay / Server / ServerClipboardHost |
| `f613c61` | Win 文件落盘路径与中继粘贴卡死 | FileClipboard / ClipboardOrchestratorFileClipboard / MeshOutboundFileRelay |
| `5535297` | outbound enableClipboard 覆盖 | Client::setOptions（覆盖 hello 的 enableClipboard） |
| `52475b5` | 单 outbound core | deskflow-core / MeshOutboundInstanceLock / MainWindow / MeshOutboundProcess |
| `6fc2c94` | 停掉 TLS 端口上的裸 TCP 探活 | PeerReachabilityProbe / ClientApp / SymmetricMeshUseCase |
| `6524848` | 无 screen catalog 时补完 Barrier 1.9 握手 | ClientProxyUnknown |

**守门尚未落地**：`tools/ai/arch-lint.sh` 仍只有 lazy 原子 / mesh 基础设施 / GUI 同步 DNS 等约 5 组规则，`ARCH_RECTIFY` §3.4 要求的 6 条 FAIL 规则一条未加；`tools/ai/pro-test.sh` 的 18 个单测中无 `AsyncFilePromiseTests` / `ClipboardOwnershipTests` / `SwitchPolicyTests` / `InputOwnershipServiceTests`。

---

## 3. 设计文档缺陷清单（已同步补全）

| # | 文档 | 缺陷 | 性质 |
|---|------|------|------|
| D-1 | `PRO_TARGET_ARCHITECTURE.md` §3.4 | 只规划了 `clipboard/text\|image\|file` 目录分路，**未禁止三路共享 `Clipboard` 槽位 / `seqNum` / 肥宿主 / 互斥分支**，也未定义三路独立状态与故障域——这是级联故障的设计根缺口 | **核心设计缺陷** |
| D-2 | `docs/dev/clipboard_lazy_transfer.md` §0 决策 3 | 写了「文本/图片不与文件走同一路径」，但未把「独立」落实成数据模型/状态/所有权契约与可校验规则 | **核心设计缺陷** |
| D-3 | `docs/design/USER_GOALS.md` G7 | 验收口径只写「回归 Mac↔Win 文本/文件」，**遗漏图片**，遗漏「三路故障隔离 / 异步端口 / 无中间态」；且 §8 排在 §7 之前 | 验收口径缺口 |
| D-4 | `docs/design/DESKFLOW_PRO_PRODUCT_DESIGN.md` | 第 4 行仍写「`[DECISION: 待用户确认]`，用户确认前不得冻结」；§3.2「生成配对码 [DECISION]」；§2.2/§7「未冻结」——与 USER_GOALS §4（长密钥、不做 6 位码、密钥轮换/多 profile out of scope）及治理规则直接冲突 | 过时冲突 |
| D-5 | `docs/design/feasibility/PHASE_MATRIX.md` | 「配对向导（6 位码）🔴」「建议施工顺序（待用户确认后执行）」；`client↔client 文件中继 📋/🔴 未定义` 与 `bf0c313` 已实现中继不符 | 过时冲突 |
| D-6 | `docs/design/ui/PAIRING_AND_SECURITY.md:42`、`ui/UI-1b_VERIFICATION.md:37`、`ui/UI_PLUGIN_ARCHITECTURE.md:149` | 「密钥轮换实现前问你」「多 profile 未冻结」「开发顺序可调整须用户确认」——违反治理「不得再拿 out of scope 问用户」 | 过时冲突 |
| D-7 | `docs/architecture/ARCH_STATUS.md` | `IClipboardImageSync` 写 `removed (WP-1)`，实际存在为别名；`INonFileClipboardSync` 备注「marshalled 槽位含 Text/Image」正好暴露未分路 | as-built 账本失真 |
| D-8 | `docs/design/MESH_PRODUCT_SPEC.md` | 验收只写「Mac↔Win 文本；文件 lazy 抽测」，**遗漏图片**；未声明与三路隔离契约的关系 | 验收口径缺口 |

---

## 4. 根治方向

按 `ARCH_RECTIFY_2026-12-22.md` Phase 1 + 本文 §3 的 D-1/D-2 设计缺口，执行 `docs/dev/CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md`：

1. **先把设计隔离写成硬约束**（三路独立数据模型/状态/所有权/故障域，禁止共享 `Clipboard` 槽位与肥宿主），再改代码；
2. **异步文件拉取端口** `IFilePromiseProvider::fetchAsync`，删 `FilePromiseFetch` 同步契约与所有 `wait_for`/`pumpOnce`；
3. **剪贴板所有权状态机** `ClipboardOwnership` 替代 2 秒回声窗与 `scheduleSyncWhenMouseIdle` 启发式；
4. **拆 57 虚函数 `IClipboardHost`** 为 5 个角色接口，primary receive / senders 迁入 Orchestrator；
5. **text/image/file 真分路**：三路独立端口、独立同步策略、独立槽位/seq、独立开关与故障隔离；
6. **arch-lint 增 FAIL 规则 + 单测** 固化隔离，杜绝回退到共享槽位。

只有这六项落地，`ARCH_STATUS.md` 去掉 `partial`，才能止住「改一个坏一片」。

---

## 5. As-built 复核（2026-12-28 · 基线 `4bba5b2`）

> 本节不推翻 §0–§4 对 **共享内核** 的诊断；仅对照 2026-12-24 之后已合入的 Phase 1a 代码与当前文档。

| §4 根治项 | 2026-12-28 状态 | 备注 |
|-----------|-----------------|------|
| 1. 设计隔离硬约束成文 | **met** | `ClipboardThreeWayContract.h`、`CLIPBOARD_PHASE1_STATUS.md` |
| 2. 异步 `fetchAsync` | **met** | C-2 关闭；见 `ARCH_STATUS` §6 |
| 3. `ClipboardOwnership` 状态机 | **met** | 替代纯 2s 回声窗为方向；真机 G5 未签收 |
| 4. 拆 `IClipboardHost` | **largely met** | 角色端口 + `ClipboardPrimaryTransfer` |
| 5. text/image/file 真分路 | **partial** | **Server push / lane 槽** 已分；**`IClipboard` 全格式容器、平台单适配器、`copy` 全表扫描** 仍在 |
| 6. arch-lint + 单测 | **partial** | `ClipboardThreeWayIsolationTests` 等已有；**G5/隔离专项、平台 lane 规则** 未闭环 |

**§1 表格勘误（相对 HEAD `f613c61`）**：`ClipboardOrchestrator` 在 `ARCH_STATUS` §1 已为 **as-built**；`IClipboardImageSync` **不再**为 `INonFileClipboardSync` 别名（实现已独立）。**但** §0「中间态」结论仍成立，直至 `CLIPBOARD_PHASE1_STATUS.md` §2 F1–F5 全满足。

**2026-12-28 运行时摘录（文件 lane）**：Mac `file clip: primary offered` 有日志；Win 延迟 `CF_HDROP`（handle null）+ 后台读 `OpenClipboard` error=5 — 属 **平台层未 lane-scoped**，非 wire 中断证据。

---

## 6. 变更记录

| 日期 | 说明 |
|------|------|
| 2026-12-24 | 初版：整体架构/DDD 审核、级联故障传导链、设计文档缺陷清单与根治方向 |
| 2026-12-28 | §5 As-built 复核（`4bba5b2`）；与 `CLIPBOARD_PHASE1_STATUS.md` 对齐 |
