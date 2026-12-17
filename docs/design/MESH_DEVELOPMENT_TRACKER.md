# Mesh / G1–G2 开发任务跟踪（状态真源）

> **维护规则**：每完成或开工一项，更新下表 **状态** 与 **更新日期**；真机验收通过标记 **verified**。  
> **规格**：[`MESH_PRODUCT_SPEC.md`](./MESH_PRODUCT_SPEC.md) · **全局**：[`MESH_GLOBAL_PLAN.md`](./MESH_GLOBAL_PLAN.md) · **验收口径**：[`MESH_IMPLEMENTATION_TASKS.md`](./MESH_IMPLEMENTATION_TASKS.md) §关门定义  

**当前阶段**：**Release R1 / Epic M0**（连接产品级闭环）→ 接着 **M1 stableId**  
**最后更新**：2026-12-17  

---

## 状态图例

| 状态 | 含义 |
|------|------|
| `done` | 代码/文档已落地，单测或本地构建通过 |
| `verified` | 双机或指定验收已通过 |
| `in_progress` | 正在开发 |
| `todo` | 未开始 |
| `blocked` | 被依赖或环境问题阻塞 |
| `n/a` | 首期不做 |

---

## Release 关门（R1 = G1/G2 最小可用）

| # | 验收项 | 状态 | 备注 |
|---|--------|------|------|
| R1-1 | Mac/Win **同 git 前缀** 部署 | `todo` | 需 `win-deploy.sh` + Mac `Deskflow-Pro.app` |
| R1-2 | 每机 server + mesh-outbound 两 core | `todo` | Win `startCoreWithGui` |
| R1-3 | 24800 Listen + 对端 ESTABLISHED | `todo` | |
| R1-4 | 入站 `client "…" has connected` 稳定 | `todo` | B-02 代码已缓解，待 verified |
| R1-5 | UI 入站·出站与底栏一致 | `partial` | 双徽章 done；StatusBar 待 M0-5/6 验收 |
| R1-6 | 越界双向 + switch 日志 | `todo` | 依赖 R1-3/4 + 布局一致 |
| R1-7 | 文本剪贴板双向 | `todo` | M5 子集 |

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
| M0-2 | Win 自启 Core、禁 orphan core | `partial` | `deploy-final.ps1`、`restart-gui-mesh.ps1` | 脚本已有，需 verified |
| M0-3 | 对称启动强制 Server | `done` | `SymmetricMeshUseCase::prepareSymmetricStart` | 2026-12-17 |
| M0-4 | 同 **screenName** client 顶替 | `done` | `Server::adoptClient` | 2026-12-17 |
| M0-5 | mesh-outbound 握手阶段日志 | `done` | `MeshOutboundProcess` | 2026-12-17 |
| M0-6 | StatusBar ↔ Pro 双徽章一致 | `done` | `ConnectionDashboardUseCase`、`MainWindow` | 2026-12-17 |
| M0-7 | 布局过渡验收写入手册 | `done` | `AI_HANDOVER.md` §5.4 | 2026-12-17 |
| M0-8 | **R1 真机签字** | `todo` | 上表 R1-1~R1-7 | — |

---

## Epic M1 — W-01 屏幕稳定 ID（P0）

| ID | 任务 | 状态 | 落点 | 更新 |
|----|------|------|------|------|
| M1-1 | 协议登记 `kMsgDScreenCatalog` / Ack | `done` | `protocol_reference.md`、`ProtocolTypes` | 2026-12-17 |
| M1-2 | `IScreenIdentity` + OS 适配器 | `done` | `mesh/`、`OSX`/`MS` ScreenIdentity | 2026-12-17 |
| M1-3 | `MeshPeerEndpoint.stableId` | `done` | `MeshTypes.h` | 2026-12-17 |
| M1-4 | Client 握手发送 catalog | `done` | `Client::handleHello`、`MeshWireHooks` | 2026-12-17 |
| M1-5 | Server 解析 + **stableId 顶替** | `done` | `ClientProxyUnknown`、`Server::adoptClient` | 2026-12-17 |
| M1-6 | `lastPeerStableId` 持久化 | `partial` | `Settings::Pairing::LastPeerStableId` 已登记；写入口待 IPC | 2026-12-17 |

**下一开工**：**M2 线网广播 + 布局页权威 UI** → R1 后再 **M0-8 部署验收**。

---

## Epic M2 — W-02 布局同步（P0 · G4）

| ID | 任务 | 状态 | 落点 | 更新 |
|----|------|------|------|------|
| M2-1 | `ScreenLayout` / `ILayoutStore` | `done` | `ScreenLayout.h`、`SettingsLayoutStore` | 2026-12-17 |
| M2-2 | 协议 `kMsgDLayoutRevision` / `kMsgCLayoutPull` | `done` | `ProtocolTypes`、`protocol_reference` | 2026-12-17 |
| M2-3 | `LayoutBroadcastService` | `done` | `MeshLayoutRevisionPublisher`、LPUL/DLRV 收发 | 2026-12-17 |
| M2-4 | 消费 `layoutAuthority*` | `partial` | core 写 Settings；**GUI reload 待接** | 2026-12-17 |
| M2-5 | 布局 → `ServerConfig` 编译 | `done` | `LayoutSyncUseCase::applyCached…` | 2026-12-17 |
| M2-6 | 布局页权威/只读 UI | `todo` | Pro 布局页 | — |
| M2-7 | sync 脚本降为灾难恢复 | `partial` | `ensurePeerInGrid` 仍为 bootstrap | 2026-12-17 |

---

## Epic M3 — 输入路由（P1）

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M3-1 | `SwitchCondition` + 注册表 | `todo` | — |
| M3-2 | `IInputRouter` 多屏/布局绑定 | `todo` | — |
| M3-3 | `kMsgCInputSwitchHint`（可选） | `todo` | — |

---

## Epic M4 — 主机状态 / Panic / 外观（P1）

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M4-1 | `IHostStateProvider` | `todo` | — |
| M4-2 | `IPanicKeyHandler` | `todo` | — |
| M4-3 | `kMsgDHostAppearance` 广播 | `todo` | — |

---

## Epic M5 — 剪贴板 mesh 回归（G7）

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M5-1 | A1–A15 子集（对称连接） | `todo` | 依赖 R1-6 |
| M5-2 | 双 client + CFET 回归 | `todo` | — |

---

## Epic M6 — 文档与矩阵

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M6-1 | `AI_HANDOVER` mesh 故障树 | `done` | §5.4 |
| M6-2 | `USER_GOALS` §8 + 本 TRACKER 索引 | `done` | 2026-12-17 |
| M6-3 | `PHASE_MATRIX` 随 Epic 刷新 | `partial` | — |
| M6-4 | **本 TRACKER** 作状态真源 | `done` | 2026-12-17 |

---

## Epic M7 — 协议纪律（W-07）

| ID | 任务 | 状态 | 更新 |
|----|------|------|------|
| M7-1 | skill/rule：wire 定宽整数 | `todo` | 与 M1-2 同步 |
| M7-2 | 协议变更评审清单 | `todo` | — |

---

## 执行顺序（快照）

```text
[done] MA 架构对齐
[in_progress] M2 线网布局广播 + M2-6 UI → 再 M0-8 部署验收
[next] M3–M7（P1/G7）与 R1 verified
[parallel after R1] M5
```

---

## 变更日志

| 日期 | 变更 |
|------|------|
| 2026-12-17 | 初版 TRACKER；MA-1~MA-9 done；M0-3/4/6/7 done |
| 2026-12-17 | 准备开工：M0-1/8、M1 列为下一迭代 |
| 2026-12-17 | M0-1/5 done；M1-1~3 done；M1-4 in_progress |
| 2026-12-17 | M1-4/5 done；M2-1/2/5 + 布局缓存/同步骨架 |

---

## Agent / 开发者更新说明

1. 动手前看 **Release R1** 与当前 Epic **状态**。  
2. 提交代码后把对应 ID 改为 `done` 并填 **更新** 日期。  
3. 双机验收后改为 `verified` 或更新 R1 表。  
4. 不要删除任务行；阻塞用 `blocked` + 备注。