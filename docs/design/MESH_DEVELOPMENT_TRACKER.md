# Mesh / G1–G2 开发任务跟踪（状态真源）

> **维护规则**：每完成或开工一项，更新下表 **状态** 与 **更新日期**；真机验收通过标记 **verified**。  
> **规格**：[`MESH_PRODUCT_SPEC.md`](./MESH_PRODUCT_SPEC.md) · **全局**：[`MESH_GLOBAL_PLAN.md`](./MESH_GLOBAL_PLAN.md) · **验收口径**：[`MESH_IMPLEMENTATION_TASKS.md`](./MESH_IMPLEMENTATION_TASKS.md) §关门定义  

**当前阶段**：**P0 双机连通 + 过屏（R1）** — 架构 Epic MB/MA 代码已收口，**现场未签收**；**ARCH 整改 Phase 0–4 未执行**（与连通并行排期见下）。  
**最后更新**：2026-12-23 晚（Mac→Win 出站 OK @ `62e3b7c`；Win→Mac 入站仍欠稳；见 `docs/dev/SESSION_HANDOFF.md`）  

---

## 现场阻塞（2026-12-23）

| 现象 | 可能根因（按优先级排） | 对应任务 |
|------|------------------------|----------|
| UI「入站未就绪」 | Server listen 但 **无稳定** `client "DESKTOP-…" has connected` | P0-CONN-1、R1-4；对照 B-01/B-03 |
| UI「出站未启动」/ 底栏 disconnected | mesh-outbound **未由 GUI 拉起**、exit 15 重启循环、或 **孤儿 core** 与 `MeshOutboundProcess` 状态不同步 | P0-CONN-2 |
| Win 仍显示 `.19`，本机 `.53` | 漫游 **未 verified**；对端 deploy/发现 hint  stale | P0-CONN-3、ROAM-2 |
| 菜单栏无托盘图标 | Pro 主题 ID 与 qrc 路径不一致 → `No Icon set` | P0-GUI-1 `done` 待安装签收 |
| 日志反复 `opening new socket` + TLS | 出站 **握手未完成**（B-03）或 Win 未 listen | P0-CONN-1 |

**开发排期原则**：在 R1 **verified** 之前，不展开 **Phase 2–4** 大 refactor（输入所有权/O-25、策略注入大扫除）；Phase 0 止血 + 连通优先。  
**例外（2026-12-24 已合入）**：`ARCH_RECTIFY` **剪贴板 Phase 1a**（编排/三路 lane）可在 R1 并行；**Phase 1 封口**与 G3 **verified** 仍以 `CLIPBOARD_PHASE1_STATUS.md` §2 为准，**不等同**于 Tracker 上「Phase 1–4 全开」。

---

## 状态图例

| 状态 | 含义 |
|------|------|
| `done` | **代码 + 接线 + 单测**（或等价自动化验收）；非“仅有头文件/Null” |
| `partial` | 骨架、仅 Null 实现、或缺 handler/真机未签字 |
| `verified` | 双机或指定验收已通过（在 `done` 之上） |
| `in_progress` | 正在开发 |
| `todo` | 未开始 |
| `blocked` | 被依赖或环境问题阻塞 |
| `n/a` | 首期不做 |

实现对照：`docs/architecture/ARCH_STATUS.md`。

---

## Release 关门（R1 = G1/G2 最小可用）

| # | 验收项 | 状态 | 备注 |
|---|--------|------|------|
| R1-1 | Mac/Win **同 git 前缀** 部署 | `partial` | **`62e3b7c`** 双端 deploy；次晚补丁待 push+win-deploy |
| R1-2 | 每机 server + mesh-outbound 两 core | `partial` | Mac 常有 outbound 进程但 GUI 显示「未启动」；Win 待核 |
| R1-3 | 24800 Listen + 对端 ESTABLISHED | `partial` | Mac listen OK；对端 ESTABLISHED **未稳定** |
| R1-4 | 入站 `client "…" has connected` 稳定 | `partial` | `mesh-r1-stability.sh` 2026-12-23 PASS；待 verified |
| R1-5 | UI 入站·出站与底栏一致 | `partial` | 徽章/底栏共用 `symmetricSummaryLine`；待明早 UI 签收 |
| R1-6 | 越界双向 + switch 日志 | `partial` | 2026-12-23 1h 窗 34 switch；用户确认可过屏 |
| R1-7 | 文本剪贴板双向 | `partial` | 09:55/10:04 双向 grab 日志；待 verified |

### G1 签收标准（D-01 · 每个 WP 回归必跑）

| # | 标准 | 通过判据 |
|---|------|----------|
| D01-1 | 单次越界 | 目标侧日志 **仅 1 次** `switch A→B`，随后 **5s 内** 无反向 `switch`、无 `reclaiming primary` |
| D01-2 | 对端注入 | 对端 core 有 enter/注入记录；目标屏鼠标移动、点击、键盘 **真实生效**（非仅 server 状态机切屏） |
| D01-3 | 反向 | 同 D01-1 / D01-2 |
| D01-4 | 压力 | 连续 **20 次** 来回越界无边界回跳 |
| D01-5 | 剪贴板 | 无双边 `grabbed clipboard … from` 自机自抓 |
| D01-6 | 交叉态 | Mac 越界到 Win 后，在 Win 屏将**注入**光标推过边界：**Win**（`active==primary`）日志**不得**出现 `switch DESKTOP→NhgMacBook`（规则 1：不 switch、本机光标保持可见）；若 Mac 侧 `active==DESKTOP` 收到**注入**移动，Mac 日志须 `mesh D-01b: reclaiming primary from injected` + entering/showing cursor。**Win 用户物理**越界回 Mac 时 Win 才 `switch`。**全程**不得双方连续 `hiding cursor` 后无 reclaim/物理 switch；单次 Mac 发起越界 **≤1** 次 `switch` |
| D01-7 | 空闲 | 双机空闲 **5 分钟** 无异常重连 |

取证脚本：`bash tools/ai/mesh-d01-evidence.sh`；日志：`tools/ai/logs.sh`（Mac 默认 `~/deskflow.log`）。

---

## Epic MB — 四域一次到位（真源：`PRO_TARGET_ARCHITECTURE.md`）

| ID | 任务 | 状态 | 落点 | 更新 |
|----|------|------|------|------|
| MB-C1 | `connection/IPeerHandshake` + `Barrier19PeerHandshake` | `done` | `deskflow/connection/` + 单测 | 2026-12-18 |
| MB-C2 | `ClientProxyUnknown` 委托握手端口 | `done` | `consumeServerSideExtensions` | 2026-12-18 |
| MB-C3 | `ITlsPeerAuthenticator` 从 `SecureSocket` 抽 | `done` | `FingerprintTlsPeerAuthenticator`、`SecureSocket` 委托 | 2026-12-18 |
| MB-D1 | `IDiscoveryTransport` + UDP 实现 | `done` | `IDiscoveryClientTransport` / `UdpDiscoveryServerResponder` | 2026-12-18 |
| MB-L1 | `ILayoutCompiler` 从 `LayoutSyncUseCase` 抽 | `done` | `ILayoutCompiler` + `gui/layout/ServerConfigLayoutCompiler` | 2026-12-18 |
| MB-I1 | `input/` 包与 `mesh/input` 合并公开 | `done` | `deskflow/input/PublicInputApi.h`、INSW codec | 2026-12-18 |
| MB-CL1 | 文/图独立端口 | `done` | `INonFileClipboardSync` + `IClipboardImageSync`/Barrier 适配器 | 2026-12-18 |
| MB-CL2 | `BarrierClipboardTextSync` 适配器 + Orchestrator 接线 | `done` | `Server::syncClipboards` 经 `defaultNonFileClipboardSync` | 2026-12-18 |
| MB-CL3 | Server/Client 删剪贴板重复分支 | `done` | eager 非文件经 `defaultNonFileClipboardSync`；grab/文件 offer 迁 Orchestrator；槽位仍在 Server | 2026-12-19 |

---

## Epic MA — 架构对齐（DDD / 策略 / 静态插件）

| ID | 任务 | 状态 | 落点 | 更新 |
|----|------|------|------|------|
| MA-1 | `IMeshConnectionStrategy::strategyId()` | `done` | `mesh/IMeshConnectionStrategy.h` | 2026-12-17 |
| MA-2 | `MeshConnectionStrategyRegistry` | `done` | `mesh/MeshConnectionStrategyRegistry.*` | 2026-12-17 |
| MA-3 | `MeshPlanService` 组装计划 | `done` | `mesh/MeshPlanService.*` | 2026-12-17 |
| MA-4 | `MeshGroupRegistryBuilder` | `done` | `mesh/MeshGroupRegistryBuilder.*` | 2026-12-17 |
| MA-5 | `ITopologyPort` / `ServerConfigTopologyPort` | `done` | `gui/ports/*` | 2026-12-17 |
| MA-6 | `SymmetricMeshUseCase` 瘦身（无硬编码策略） | `done` | `usecases/SymmetricMeshUseCase.cpp` | 2026-12-17 |
| MA-7 | `pairing/meshConnectionStrategyId` 设置项 | `done` | `Settings.h` | 2026-12-17 |
| MA-8 | 单测 `MeshConnectionStrategyRegistryTests` | `done` | `unittests/deskflow/` | 2026-12-17 |
| MA-9 | `UI_PLUGIN_ARCHITECTURE` §3.5/3.6 同步 | `done` | `docs/design/ui/` | 2026-12-17 |

---

## Epic M0 — 连接闭环（P0）

| ID | 任务 | 状态 | 落点 / 动作 | 更新 |
|----|------|------|-------------|------|
| M0-1 | 双端同版本部署纪律 | `done` | `build-fingerprint.sh`、`pro-deploy`、`AI_HANDOVER` | 2026-12-17 |
| M0-2 | Win 自启 Core、禁 orphan core | `done` | `deploy-final.ps1` + GUI `AutoStartCore`；R1 签收见 M0-8 | 2026-12-18 |
| M0-3 | 对称启动强制 Server | `done` | `SymmetricMeshUseCase::prepareSymmetricStart` | 2026-12-17 |
| M0-4 | 同 **screenName** client 顶替 | `done` | `Server::adoptClient` | 2026-12-17 |
| M0-5 | mesh-outbound 握手阶段日志 | `done` | `MeshOutboundProcess` | 2026-12-17 |
| M0-6 | StatusBar ↔ Pro 双徽章一致 | `done` | `ConnectionDashboardUseCase`、`MainWindow` | 2026-12-17 |
| M0-7 | 布局过渡验收写入手册 | `done` | `AI_HANDOVER.md` §5.4 | 2026-12-17 |
| M0-8 | **R1 真机签字** | `in_progress` | `tools/ai/mesh-m0-8-signoff.sh` → `docs/dev/evidence/R1_signoff_latest.txt` | 2026-12-23 |
| M0-9 | **D-01 同机双 core 输入仲裁** | `done` | D-01a IPC + D-01b；**D01-* verified 未签收（无 R1）** | 2026-12-18 |
| M0-10 | ShareMouse 式对端漫游 | `partial` | `2301a8a`：`MeshPeerRediscoveryUseCase`、`SymmetricMeshUseCase`、MainWindow 维护；**90s 未 verified** | 2026-12-23 |
| M0-11 | B-01~B-06 连通缺陷矩阵签收 | `todo` | `MESH_PRODUCT_SPEC.md` §2；逐项证据 | 2026-12-23 |
| M0-12 | Win `fix-pro-desktop-mode.ps1` mesh/TLS 路径 | `partial` | 勿删 LocalAppData ini；`enableClipboard=false` outbound | 2026-12-23 |

---

## Epic P0-C — 连通止血（用户优先级 · 2026-12-23）

| ID | 任务 | 状态 | 验收 | 更新 |
|----|------|------|------|------|
| P0-CONN-1 | **Win 入站**：Mac 日志稳定 `client "DESKTOP-0J9OKKC" has connected` ≥30s | `in_progress` | `~/deskflow.log` 时间窗 + Win 24800 listen | 2026-12-23 |
| P0-CONN-2 | **Mac 出站**：GUI 显示「出站已连接」与进程一致；消除 exit 15 抖动 | `done` | `62e3b7c` DLRV + 同 host 不 SIGTERM；探测失败仍 dial | 2026-12-23 |
| P0-CONN-3 | **双端同 SHA** commit → `win-deploy` → 指纹按钮一致 | `todo` | R1-1 | 2026-12-23 |
| P0-CONN-4 | **布局 bootstrap**：组内 DESKTOP 在 `deskflow-pro-server.conf` 邻接可切换 | `todo` | 屏幕布局页 + sync 脚本必要时一次 | 2026-12-23 |
| P0-CONN-5 | **TLS/Hello**：排除 B-03（握手超时、DINF 链路） | `todo` | 双方 core 日志握手阶段 | 2026-12-23 |
| P0-GUI-1 | Mac 托盘图标（Pro qrc/捆绑回退） | `done` | 无 `No Icon set`；菜单栏可见 | 2026-12-23 |
| P0-GUI-2 | 全屏/最大化阻止越界 **设置 UI 可见可改** | `done` | `ServerConfigDialog` | 2026-12-23 |
| P0-GUI-3 | Mac Dock：启动隐藏主窗时仍显示 Dock 图标 | `done` | 仅 close-to-tray 用 Accessory | 2026-12-23 |

---

## Epic ROAM — 对端漫游（G2 · `MESH_PEER_ROAMING.md`）

| ID | 任务 | 状态 | 验收 | 更新 |
|----|------|------|------|------|
| ROAM-1 | 生产路径：UDP 24801 + hint + 本机过滤 | `done` | 代码 `2301a8a` | 2026-12-23 |
| ROAM-2 | **真机**：只改 Win IP，90s 内双向恢复 | `partial` | 广播优先+TCP 失败发现+即时 announce；待 verified | 2026-12-24 |
| ROAM-3 | `resolve-win-host` / pairing 列表 stale IP 清理 | `done` | Pro 连接列表用 plan/LastPeerHost | 2026-12-23 |

---

## Epic ARCH — 架构整改（`ARCH_RECTIFY_2026-12-22.md`）

> **闸门**：R1 verified 前 **不做** Phase 1–4；Phase 0 可与 P0-C 交错。

| Phase | 步骤 | 状态 | 备注 |
|-------|------|------|------|
| **0** | 0.1 P0-1 文件 promise 主线程 fetch | `done` | `OSXClipboardFileAdapter.mm` | 2026-12-23 |
| **0** | 0.2 止血补丁 **按主题拆 commit**（排除 translations/dmg） | `todo` | 工作区仍脏 | — |
| **0** | 0.3 全屏/最大化设置 UI | `todo` | 同 P0-GUI-2 | — |
| **0** | 0.4 工具链：logs.sh / evidence / 版本 SHA / Win 脚本路径 | `partial` | `resolve-win-host` fallback `.20` | 2026-12-23 |
| **0** | 0.5 双机 §5 基线取证归档 | `blocked` | 依赖 R1 | — |
| **1** | 1.1–1.5 异步剪贴板端口 + 所有权状态机 + host 拆分 | `todo` | §3.1 | — |
| **2** | 2.1–2.4 `InputOwnershipService` + **O-25 单进程** | `todo` | §3.2；2.3 需评估文档 | — |
| **3** | 3.1–3.3 `SwitchPolicy` 注入 + arch-lint 6 条 | `todo` | §3.3–3.4 | — |
| **4** | 4.x 清理 + 产品级验收 §5 | `todo` | 30min 稳定性等 | — |

---

## Epic G — USER_GOALS G1–G8 签收（总表）

| 目标 | 状态 | 阻塞 |
|------|------|------|
| G1 对等键鼠过屏 | `blocked` | R1-6、D01-* |
| G2 对称 mesh 连接 | `blocked` | R1-1~5、ROAM-2 |
| G3 剪贴板（含文件延迟） | `partial` | Phase 1a 编排已合入；**封口**见 `CLIPBOARD_PHASE1_STATUS.md`（G5 文件/三路隔离、平台 lane）；R1-7 文本 partial |
| G4 屏幕布局权威 | `done` 代码 | R1 真机布局一致待核 |
| G5–G8 | `todo`/`partial` | 见 `USER_GOALS.md`；无签收证据 |

---

## Epic M1 — W-01 屏幕稳定 ID（P0）

| ID | 任务 | 状态 | 落点 | 更新 |
|----|------|------|------|------|
| M1-1 | 协议登记 `kMsgDScreenCatalog` / Ack | `done` | `protocol_reference.md`、`ProtocolTypes` | 2026-12-17 |
| M1-2 | `IScreenIdentity` + OS 适配器 | `done` | `mesh/`、`OSX`/`MS` ScreenIdentity | 2026-12-17 |
| M1-3 | `MeshPeerEndpoint.stableId` | `done` | `MeshTypes.h` | 2026-12-17 |
| M1-4 | Client 握手发送 catalog | `done` | `Client::handleHello`、`MeshWireHooks` | 2026-12-17 |
| M1-5 | Server 解析 + **stableId 顶替** | `done` | `ClientProxyUnknown`、`Server::adoptClient` | 2026-12-17 |
| M1-6 | `lastPeerStableId` 持久化 | `done` | `Server::adoptClient` → `Settings` | 2026-12-17 |

---

## Epic M2 — W-02 布局同步（P0 · G4）

| ID | 任务 | 状态 | 落点 | 更新 |
|----|------|------|------|------|
| M2-1 | `ScreenLayout` / `ILayoutStore` | `done` | `ScreenLayout.h`、`SettingsLayoutStore` | 2026-12-17 |
| M2-2 | 协议 `kMsgDLayoutRevision` / `kMsgCLayoutPull` | `done` | `ProtocolTypes`、`protocol_reference` | 2026-12-17 |
| M2-3 | `LayoutBroadcastService` | `done` | `MeshLayoutRevisionPublisher`、LPUL/DLRV 收发 | 2026-12-17 |
| M2-4 | 消费 `layoutAuthority*` | `done` | `MeshLayoutNotify`、IPC、GUI reload、`LayoutSyncUseCase` | 2026-12-17 |
| M2-5 | 布局 → `ServerConfig` 编译 | `done` | `LayoutSyncUseCase::applyCached…` | 2026-12-17 |
| M2-6 | 布局页权威/只读 UI | `done` | `ScreenLayoutUseCase`、`ServerConfigDialog` | 2026-12-17 |
| M2-7 | sync 脚本降为灾难恢复 | `done` | 无缓存才 `ensurePeerInGrid` | 2026-12-17 |

---

## Epic M3 — 输入路由（P1）

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M3-1 | `SwitchCondition` + 注册表 | `done` | 向量注册表 + `CornerJumpZoneCondition` 别名 | 2026-12-18 |
| M3-2 | `IInputRouter` 多屏/布局绑定 | `done` | `MeshRuntime::rebindRuntimeInputRouter` | 2026-12-17 |
| M3-3 | `kMsgCInputSwitchHint`（可选） | `done` | Server recv + client `MeshWireHooks` 发送 + 单测 | 2026-12-18 |

---

## Epic M4 — 主机状态 / Panic / 外观（P1）

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M4-1 | `IHostStateProvider` | `done` | 屏保/锁注册表 + `kMsgDHostState` 广播 + `acceptsRemoteInput` 门闸 | 2026-12-18 |
| M4-2 | `IPanicKeyHandler` | `done` | `ConfigurablePanicKeyHandler`（Esc×2 断 outbound）+ Server 本地消费 | 2026-12-18 |
| M4-3 | `kMsgDHostAppearance` 广播 | `done` | `HostAppearanceBroadcast` | 2026-12-17 |

---

## Epic M5 — 剪贴板 mesh 回归（G7）

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M5-1 | A1–A15 子集（对称连接） | `done` | `pro-test.sh` / `mesh-code-verify.sh`；**verified** 待 R1-7 | 2026-12-18 |
| M5-2 | 双 client + CFET 回归 | `done` | 单测覆盖；**verified** 待 R1-7 | 2026-12-18 |
| M5-3 | 数据通道落地后 A1–A15 复验 | `todo` | 依赖 Epic **CT** CT-2+ | 2026-12-30 |

---

## Epic CT — 剪贴板控制/数据双 TLS（G7 · `CLIPBOARD_AND_DATA_TRANSPORT.md`）

| ID | 任务 | 状态 | 备注 |
|----|------|------|------|
| CT-1 | 24802 listen + Hello `dataPort` + `IClipboardDataSession` | `done` | CDPT/CDPN·CDPO；协议 1.10；`core/dataPort` 默认 24802 |
| CT-2 | CLCH/CLBF + 数据面 DCLP；24800 停 eager DCLP（新 peer） | `done` | 代码已接线；Win 需 commit+push 后 win-deploy 复验 |
| CT-2.5 | 回声闸门·per-lane 单航班·seq·CLCH 合并·会话重建 | `done` | `CLIPBOARD_TRANSPORT_CT_SPEC.md` §CT-2.5；`arch-lint`+`pro-test` 2026-12-31 |
| CT-2.6 | CDPT 能力位·数据通道 TLS·监听器硬化·文档 | `todo` | 规格 §CT-2.6 |
| CT-3 | FCHK/FFIN 迁数据面 | `todo` | COFR/CFET 仍在 24800 |
| CT-4 | 移除 mesh eager relay；lint 禁止控制连接大块 DCLP | `todo` | 对称 mesh 单路径 |
| CT-5 | 旧 peer 降级 + 设置默认强制数据通道 | `todo` | |

---

## Epic M6 — 文档与矩阵

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M6-1 | `AI_HANDOVER` mesh 故障树 | `done` | §5.4 |
| M6-2 | `USER_GOALS` §8 + 本 TRACKER 索引 | `done` | 2026-12-17 |
| M6-3 | `PHASE_MATRIX` 随 Epic 刷新 | `done` | 2026-12-17 |
| M6-4 | **本 TRACKER** 作状态真源 | `done` | 2026-12-17 |

---

## Epic M7 — 协议纪律（W-07）

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M7-1 | skill/rule：wire 定宽整数 | `done` | `deskflow-pro-development/SKILL.md` | 2026-12-17 |
| M7-2 | 协议变更评审清单 | `done` | `docs/dev/mesh_protocol_checklist.md` | 2026-12-17 |

---

## 执行顺序（快照 · 2026-12-23）

```text
S1  P0-CONN-3  双端同 SHA 部署（commit src + win-deploy，不含 translations）
S2  P0-CONN-1  Win 入站 has connected 稳定（B-01/B-03/B-05）
S3  P0-CONN-2  Mac 出站 exit 15 / UI「未启动」与 MeshOutboundProcess 对齐
S4  P0-CONN-4  布局邻接确认 → R1-6 越界 + switch 日志
S5  M0-8       R1-1~R1-7 + D01-1~7 取证（mesh-d01-evidence.sh）
S6  ROAM-2     改 Win IP 90s 恢复
S7  ARCH-0.2~0.4 拆 commit、设置 UI、工具链（不挡 S1–S5）
S8  ARCH Phase 1–4  （仅 R1 verified 后启动）
```

明细队列：**`DEV_DEBT_QUEUE.md`**（与上表 S1–S8 同步）。

---

## 变更日志

| 日期 | 变更 |
|------|------|
| 2026-12-17 | 初版 TRACKER；MA-1~MA-9 done |
| 2026-12-17 | M1-4/5；M2-1/2/3/5 |
| 2026-12-17 | M2-4/6/7；M1-6；M3–M7 收口；R1 待 verified |
| 2026-12-18 | WP-0：done 定义收紧；M3-1/3-3、M4-1/2、M5、MB-CL1 → partial/todo |
| 2026-12-23 | 增补 P0-C / ROAM / ARCH / G 签收；R1→blocked；M0-10~12；执行顺序 S1–S8 |

---

## Agent / 开发者更新说明

1. 动手前看 **Release R1** 与当前 Epic **状态**。  
2. 提交代码后把对应 ID 改为 `done` 并填 **更新** 日期。  
3. 双机验收后改为 `verified` 或更新 R1 表。  
4. 不要删除任务行；阻塞用 `blocked` + 备注。