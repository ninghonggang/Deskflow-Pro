# Mesh / G1–G2 开发任务跟踪（状态真源）

> **维护规则**：每完成或开工一项，更新下表 **状态** 与 **更新日期**；真机验收通过标记 **verified**。  
> **规格**：[`MESH_PRODUCT_SPEC.md`](./MESH_PRODUCT_SPEC.md) · **全局**：[`MESH_GLOBAL_PLAN.md`](./MESH_GLOBAL_PLAN.md) · **验收口径**：[`MESH_IMPLEMENTATION_TASKS.md`](./MESH_IMPLEMENTATION_TASKS.md) §关门定义  

**当前阶段**：**Epic MB 端口化（一次到位）**；**M0-9 D-01/D-01b 代码 `done`**，**M0-8 / R1 / D01-* 真机 `verified` 待签收**  
**最后更新**：2026-12-20（功能债队列见 `DEV_DEBT_QUEUE.md`）  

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
| R1-1 | Mac/Win **同 git 前缀** 部署 | `partial` | 随提交 `pro-deploy`+`win-deploy`；签收以 fingerprint 为准 |
| R1-2 | 每机 server + mesh-outbound 两 core | `todo` | |
| R1-3 | 24800 Listen + 对端 ESTABLISHED | `todo` | |
| R1-4 | 入站 `client "…" has connected` 稳定 | `todo` | B-02 代码已缓解，待 verified |
| R1-5 | UI 入站·出站与底栏一致 | `partial` | 双徽章 done；R1 真机待核 |
| R1-6 | 越界双向 + switch 日志 | `todo` | |
| R1-7 | 文本剪贴板双向 | `todo` | M5 抽测随 R1 |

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
| M0-8 | **R1 真机签字** | `todo` | 上表 R1-1~R1-7 + D01-1~D01-7 | — |
| M0-9 | **D-01 同机双 core 输入仲裁** | `done` | D-01a IPC + D-01b `MeshInputOwnership`/键鼠滚轮门控；**D01-* verified 未签收** | 2026-12-18 |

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

## 执行顺序（快照）

```text
[done] MA / M1 / M2 / M3–M7 代码 + 2026-12-20 功能债队列（`DEV_DEBT_QUEUE.md` 已清空）
[next] R1 verified；Orchestrator 剩余 primary receive（可选深化，不挡 R1）
[用户验收] M0-8 R1 verified（部署 + 双机，不在开发队列）
```

---

## 变更日志

| 日期 | 变更 |
|------|------|
| 2026-12-17 | 初版 TRACKER；MA-1~MA-9 done |
| 2026-12-17 | M1-4/5；M2-1/2/3/5 |
| 2026-12-17 | M2-4/6/7；M1-6；M3–M7 收口；R1 待 verified |
| 2026-12-18 | WP-0：done 定义收紧；M3-1/3-3、M4-1/2、M5、MB-CL1 → partial/todo |

---

## Agent / 开发者更新说明

1. 动手前看 **Release R1** 与当前 Epic **状态**。  
2. 提交代码后把对应 ID 改为 `done` 并填 **更新** 日期。  
3. 双机验收后改为 `verified` 或更新 R1 表。  
4. 不要删除任务行；阻塞用 `blocked` + 备注。