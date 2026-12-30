# Deskflow-Pro 架构实现状态（as-built 真源）

> 与 `PRO_TARGET_ARCHITECTURE.md`（to-be）对照使用。Agent 动手前更新本表；WP 完成后迁移状态并削减豁免行。  
> **剪贴板 Phase 1 是否「封口」**：见 **`CLIPBOARD_PHASE1_STATUS.md`**（完成定义 + §3.4.1 对照；勿仅因本表 Orchestrator 为 as-built 即宣称三路改完）。  
> 审查与整改真源：`ARCH_RECTIFY_2026-12-22.md` · `ARCH_REVIEW_2026-12-24.md`（§6 见 2026-12-28 复核）· `ARCH_REVIEW_2026-12-18.md` · 执行单：`docs/dev/CURSOR_HANDOVER_ARCH_FIX.md`（WP-0..WP-6，已被 2026-12-22 整改取代）

**状态词**：`as-built` 已接线可用 · `partial` 骨架/双路径 · `dead` 零引用待删 · `to-be` 仅设计

---

## 1. 剪贴板端口与策略

| 类型/接口 | 位置 | 状态 | 调用点 / 备注 | WP |
|-----------|------|------|---------------|-----|
| `IClipboardFilePort` | `deskflow/clipboard/` | as-built | `Computer::m_fileClipPort` | — |
| `SafeClipboardFilePort` | `deskflow/clipboard/` | as-built | 全 override try/catch + `Throwing*` 单测（WP-3） | — |
| `PlatformClipboardModuleRegistry` | `deskflow/clipboard/` | as-built | 工厂返回 `OSX`/`Win` 真适配器（WP-2） | — |
| `ClipboardOrchestrator` | `deskflow/clipboard/` | as-built | 三路分路 + `fetchAsync` 接口 + `ClipboardOwnership`；`ClipboardPrimaryTransfer` 持有 receive/senders/watchdog；`FilePromiseSyncFetchAdapter` 事件线程投递（§6 C-2 已关闭） | — |
| `ClipboardPrimaryTransfer` | `deskflow/clipboard/` | as-built | `Server` 不再持有 `m_primaryReceiver` / `m_fileSenders` | — |
| `IClipboardHost` | `deskflow/clipboard/` | as-built | 薄组合：7 个角色端口，自身纯虚函数数 0 | — |
| `ClipboardOwnership` | `deskflow/clipboard/` | as-built | `ownershipOrigin` / `pathResolution` 槽位字段 + echo grab 判定单测 | — |
| `CapabilityRegistry` / `TransferPolicy` | `deskflow/clipboard/` | as-built | `TransferPolicy::decide` + Orchestrator lazy 同步 | MB |
| `IClipboardAsyncFileFetchPort` | `deskflow/clipboard/` | as-built | `clipboardAsyncFileFetchPort()`；`ServerProxy1_9` 出站 lazy offer | MB |
| `IFileTransferUI` | `deskflow/clipboard/` | as-built | `IpcFileTransferUI` → `IGuiCoreIpcPort` | MB |
| `IFileClipSessionFactory` | `deskflow/clipboard/` | as-built | `fileClipSessionFactory()`；Orchestrator 建 Receiver/Sender | MB |
| `IConnectionSessionFactory` | `connection/` + `server/` | as-built | `ClientListener` 创建 `ClientProxyUnknown` | MB |
| `IInputOwnershipPort` / `ISwitchPolicyProvider` | `deskflow/input/` | as-built | `Server` / `ServerApp` 注入 | MB |
| `ICoreProcessLauncherPort` | `gui/ports/` | as-built | GUI 主 core start/stop/restart | MB |
| `ProConnectionPanelQuery` | `gui/usecases/` | as-built | 连接面板拓扑/徽章 ViewModel | MB |
| `IFileClipTransport` | — | removed (WP-1) | 需时按 to-be 重设计 | — |
| `INonFileClipboardSync` | `deskflow/clipboard/` | as-built | `BarrierClipboardTextSync` + `Server::syncClipboards` 以 `m_textSeqNum`/`m_syncedTextSeq` 去重 push | — |
| `IClipboardImageSync` | `deskflow/clipboard/` | as-built | `BarrierClipboardImageSync` + `Server::syncClipboards` 以 `m_imageSeqNum`/`m_syncedImageSeq` 去重 push | — |
| `ClipboardEagerLanes` / `ClipboardThreeWayContract` | `deskflow/clipboard/` | as-built | 三路格式契约与 lane 填充；单测 `ClipboardThreeWayIsolationTests` | — |
| `FileClipSession` / `FileDescriptor` | — | to-be | 高层会话命名；传输由 `IFileClipSessionFactory` 覆盖 | — |
| `LazyFileTransport` / `EagerFileTransport` | — | to-be | 协议 1.6/1.9 仍经 `fileclip` + Proxy | — |

---

## 2. 全局 lazy 文件开关（WP-1 已收口）

| 符号 | 位置 | 状态 |
|------|------|------|
| 写 | `ClipboardOrchestrator.cpp`（`setLazyFileClipboardEnabled` 内部） | **唯一写点** |
| 读 | `ClipboardLazyFileScope`（仅作用域注入；无 scope 为 false） | `IClipboard.cpp`、平台 clipboard |
| 策略同步 | `Client` / `Server::updateLazyFileClipboard` → `Computer::applyLazyFileClipboardPolicy` → 平台 `lazyFileClipboardReadPolicy` | 唯一从 Orchestrator 拉取 effective lazy 的边界 |

`fileclip::setLazyFileClipboard` / `lazyFileClipboard` 已从 `FileClipboard.*` 移除。WP-1B 参数注入已落地。

---

## 3. Connection / Layout / Input / Mesh

| 类型/接口 | 位置 | 状态 | 备注 | WP |
|-----------|------|------|------|-----|
| `IMeshConnectionStrategy` | `mesh/` | as-built | | — |
| `MeshPlanService` | `mesh/` | as-built | 纯函数 `isMeshGroupConfigured` / `runtimePlan`；Settings 在 `MeshRuntimeAccess` + adapters | — |
| `MeshOrchestrator` | `mesh/` | as-built | 无 plan 缓存；`runtimePlan()` 直算 | — |
| `SettingsLayoutStore` | `common/adapters/` | as-built | `ILayoutStore` 适配器 | — |
| `MeshLayoutSyncApply` | `mesh/` | as-built | 逻辑冻结 | — |
| `SwitchCondition` | `mesh/input/` + `deskflow/input/` | as-built | 注册表 + `CornerJumpZoneCondition` 别名 | — |
| D-01 mesh 输入仲裁 | `Server.cpp` + `InputOwnershipService` + `MSWindowsHook` | as-built | `InputOrigin`；Win hook 在投递时打包 `relayExecution`（非窗口线程读 `g_fakeServerInput`）；仅 OutboundEcho drop；`meshTryReclaimInjectedInput` 已删除（reclaim 走 `primaryMotion`） | M0-9 |
| `IPeerHandshake` | `connection/` | as-built | `Barrier19PeerHandshake` + `ClientProxyUnknown` | MB |
| `ITlsPeerAuthenticator` | `connection/` | as-built | `FingerprintTlsPeerAuthenticator` | MB |
| `IDiscoveryTransport` | `discovery/` | as-built | UDP 包装 `findServer` / `Responder` | MB |
| `IPeerEndpointStore` / `PeerEndpointService` | `pairing/` | as-built | ROAM/入站屏名；`SettingsPeerEndpointStore` + `peerEndpointService()` | MB |
| `IMeshGroupConfigSource` | `mesh/` | as-built | `SettingsMeshGroupConfigSource`；`MeshRuntimeAccess` 只经端口 | MB |
| `IMeshRuntimeQuery` | `mesh/` | as-built | `meshRuntimeQuery()`；GUI UseCase 读 plan/registry | MB |
| `IMeshOutboundLauncher` | `gui/ports/` | as-built | `MeshOutboundProcessPort`；`SymmetricMeshUseCase` 不绑具体进程类 | MB |
| `IMeshOutboundSettingsWriter` | `gui/ports/` | as-built | 出站 ini/TLS；`SymmetricMeshUseCase` 委托 | MB |
| `IPeerReachabilityPort` | `gui/ports/` | as-built | mesh 出站探测 | MB |
| `IDiscoveryPolicy` | `discovery/` | as-built | `TlsFingerprintDiscoveryPolicy` | MB |
| `IGroupMembershipValidator` | `pairing/` | as-built | UDP discovery proof | MB |
| `MeshInboundPeerConnectService` | `mesh/` | as-built | 入站 ROAM + pairing 持久化 | MB |
| `ILayoutCompiler` | `layout/` + `gui/layout/` | as-built | 端口在 deskflow；实现在 gui | MB |
| `IHostStateProvider` | mesh | as-built | `MeshHostStateRegistry` + `kMsgDHostState` | M4 |
| `IPanicKeyHandler` | mesh | as-built | `ConfigurablePanicKeyHandler` | M4 |
| `kMsgCInputSwitchHint` | `input/InputSwitchHintCodec` | as-built | Server handler + client wire hook | M3 |
| `IMeshHostStateWirePort` | `mesh/` | as-built | Server `broadcastMeshHostState` | MB |
| `IMeshInboundClientWirePort` | `mesh/` + `server/` | as-built | LPUL/LOFR/HSTA 入站分派 | MB |
| `IMeshLayoutRevisionWirePort` | `mesh/` + `server/` | as-built | 入站连接后 DLRV | MB |
| `IMeshInputSwitchRelayPort` | `mesh/` | as-built | 本地无 client 时 INSW → GUI IPC | MB |
| `INetworkMonitorPort` | `gui/ports/` | as-built | MainWindow 经端口启停/读地址 | MB |

---

## 4. Server / GUI / 平台适配豁免（临时）

| 项 | 位置 | 原因 | 移除 WP |
|----|------|------|---------|
| Server 平台启动策略实现 | `server/DefaultPlatformStartupPolicy.*`、`server/LibPortalPlatformStartupPolicy.*`、`server/ServerPlatformStartupDefaults.cpp` | 实现调用 `InputFilter` / `PrimaryClient`（`server` 类型）；`platform` 库不得反向依赖 `server`，故工厂与实现与 `Server` 同层；端口头 `IPlatformStartupPolicy` 在 `deskflow/platform/` | —（有意保留） |

`tools/ai/arch-lint.allowlist`：仅登记 **仍在迁出中的** 适配器；`src/lib/deskflow/mesh/` 内不得直连 Settings/QFile（bootstrap 在 `MeshInfrastructureBootstrap.cpp` app 层）。

---

## 5. 变更日志

| 日期 | 变更 |
|------|------|
| 2026-12-18 | 初版（WP-0）；登记 dead 接口与 lazy 豁免表 |
| 2026-12-18 | WP-1：删三个死端口；lazy 原子迁入 `ClipboardOrchestrator`；`arch-lint.sh` |
| 2026-12-18 | WP-4a：`IPlatformEventPump` / `IPlatformStartupPolicy` 注入 `Server` |
| 2026-12-18 | WP-4a-followup：端口头迁 `deskflow/platform/`；`QtPlatformEventPump` 与 event-pump 工厂迁 `src/lib/platform/`；删除 `server/platform/` |
| 2026-12-18 | WP-4b：`IClipboardHost` + `ServerClipboardHost`；Server 文件剪贴板用例迁入 `ClipboardOrchestrator` |
| 2026-12-20 | WP-3 收口 Safe/OSX adapter/注册表；WP-5 mesh 无基础设施 include；bootstrap 迁出 `mesh/`；`app` 链 OpenSSL 修 Win CI |
| 2026-12-18 | D-01：对称 mesh 同机双 core 输入仲裁（IPC `meshOutboundPeer`、reclaim 抑制、边界 grace）；真机 R1 待 verified |
| 2026-12-18 | Epic MB/M3：INSW、四域端口骨架、`mesh-code-verify.sh`；MB-CL3 / M4 / M5 真机仍 partial |
| 2026-12-18 | M4 恐慌键/主机状态、D-02 发现组密钥 proof、`HSTA` 协议 |
| 2026-12-19 | 全屏/最大化：`ForegroundWindowSwitchProbe`（Mac/Win）；client 消费 `HSTA` |
| 2026-12-20 | WP-4b 内容变更、INSW 中继 IPC、恐慌键 Settings、D-11 磁盘预检、X11 前台探测 |
| 2026-12-22 | 整改总纲 `ARCH_RECTIFY_2026-12-22.md` + Cursor 提示词：止血补丁收口 → 剪贴板异步端口/所有权状态机/host 瘦身 → 输入所有权单一状态机/O-25 单进程双角色 → 策略注入与端口完整性 → 清理与产品验收（目标：无 `partial`） |
| 2026-12-24 | `ARCH_REVIEW_2026-12-24.md` 整体架构/DDD 审核 + `CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md`（Phase 1 三路隔离强化执行单）；据实修正 `IClipboardImageSync` / `INonFileClipboardSync` 状态为 `partial` |
| 2026-12-24 | **Phase 1 剪贴板整改收口（代码）**：三路 eager lane、`fetchAsync`、`ClipboardOwnership`、`IClipboardHost` 角色拆分、`ClipboardPrimaryTransfer`、`IClipboardFilePort::promiseActive`；双机部署 SHA `52fd22be`；`pro-test` 纳入 `ClipboardOwnershipTests` / `ClipboardThreeWayIsolationTests`。G5 真机粘贴验收与三路人为故障注入 **未签收**；`CapabilityRegistry`/`TransferPolicy` 仍 to-be。 |
| 2026-12-24 | `383a06c`：per-lane 槽位字段（`m_textClipboard`/`m_imageClipboard`/`m_textSeqNum`/`m_imageSeqNum`/`m_fileSeqNum`）+ `ClipboardLaneSlotUpdate` + `FilePromiseSyncFetchAdapter` detached 线程；`c0be92b`：O-25 单进程双角色评估；`e4a3536`：ROAM refresh 时跳过 outbound 重启；`1bf924c`：按 ini 文件名限定 D-01 `enableClipboard` 覆盖、outbound 打开剪贴板、`Server::syncClipboards` 增加 primary OS 镜像。 |
| 2026-12-24 | **文档重梳与代码基线复核（HEAD `1bf924c`）**：新增 §6 客观代码债清单；`ARCH_REVIEW_2026-12-24.md` §6 复核更新；同步 `PRO_TARGET_ARCHITECTURE.md` §3.4.1、`USER_GOALS.md` §7、`docs/design/README.md`。仅代码事实，不引用未确认使用症状。 |
| 2026-12-25 | §6 收口：`pro-test.sh` 全绿；文件 lane `m_fileSeqNum`；`InputOwnershipService` 边界 grace；C-2..C-7 关闭 |
| 2026-12-25 | C-8：`ServerClipboardLanes.h` 三路物理槽 + barrier 缓存；`ARCH_STATUS` §6 C-8 关闭（server 层） |
| 2026-12-25 | P0 Win 截图剪贴板 DIB；P1 `InputOwnershipService` / `SwitchPolicy` 收口；`arch-lint` Server 策略字面量守门 |
| 2026-12-28 | P0-2 回归修复：Win `SetClipboardData` 须在 `WM_RENDERFORMAT` 内完成；offer 时预取 staging（error 1418） |
| 2026-12-28 | G5：`tools/ai/g5-clipboard-acceptance.sh`；首轮结论 partial（P0-WIN BLOCK、B-2 lazy/eager 冲突）；C-1 删除未使用的 `syncText/ImageLanesToActive` 宿主 API |
| 2026-12-29 | Win 剪贴板 worker + `FilePromisePhase` FSM；`InputOrigin`；P1-1 输入热路径不同步剪贴板；`arch-lint` 增窗口线程剪贴板阻塞守门 |
| 2026-12-29 | 竞态收口：B-1 `notifyInputMayPaste` 重调度 idle sync；file offer generation；Win hook `relayExecution` 打包；`getClipboard`/`fileClipGetPaths` 无同步 OpenClipboard；worker `postAfter` 重试；修饰键仅释 synthetic；`fakeKeyUp` 保留失败语义。macOS：`OSXComputer` 本进程注入 `sourcePid==getpid()` → `LocalPhysical`；外进程 → `OutboundEcho`；无 Win 式 `relayExecution` 通道 |

---

## 6. 当前 as-built 的客观代码债（2026-12-24 收口后 · 基线 `1bf924c`）

> 纯代码核验结论。**不代表任何已确认的用户使用症状**；出站 mesh 的 **drop injected** 仍为 `MeshInputOwnership` / `InputOwnershipService` 的刻意防回流语义（日志前缀已改为 `mesh outbound:`，产品规则仍为 D-01b）。

| # | 状态 | 说明 |
|---|------|------|
| C-1 | **已关闭** | `Settings::Core::MeshOutboundSession` 注入出站 core；`Client` 以会话标志抑制本地 grab（D-01）；删除 `isMeshOutboundSettingsFile`；出站 ini 不再写 `[server] enableClipboard` |
| C-2 | **已关闭** | `FilePromiseSyncFetchAdapter` 事件投递 + `EventData`；`ServerProxy1_9PasteBroker` 事件驱动拉取；`tools/ai/pro-test.sh` 含 `AsyncFilePromiseTests` 已绿 |
| C-3 | **已关闭** | 文本/图片/文件各自 `m_*SeqNum` + `Server::m_synced*Seq`；文件 offer/fetch 以 `m_fileSeqNum` 与协议序号分离 |
| C-4 | **已关闭** | eager grab/变更走 `applyEagerLanesFromClipboard`；`syncClipboards` 镜像与 push 读 text/image lane；`m_clipboard` 仅屏障 marshall/对端 get |
| C-5 | **已关闭** | `arch-lint`：per-lane sync、`onRenderFormat` 禁泵队列、`sendRemaining` 禁忙等、`Server` 策略字面量 |
| C-6 | **已关闭** | `isSwitchOkay` 与边界阻塞诊断均经 `m_switchPolicy.evaluate(switchCtx)`；`ServerBootstrapOptions` 注入 |
| C-7 | **已关闭** | `InputOwnershipService` 内联 mesh 运动/回收规则 + `nudgeCursorOffJumpZone`；`Server` 仅传形状上下文 |
| C-8 | **已关闭** | Server：`ServerClipboardLaneSync` 三路同步；Orchestrator `Offer`/`Fetch`/`Receive`；Win `WinClipboardLaneGate`；`ServerClipboardHost` 按 role 分编译单元转发；lazy 由 Orchestrator/Client 实例 + `Computer::applyLazyFileClipboardPolicy`，`ClipboardLazyFileScope` 仅 RAII。**裁决**：`Clipboard.h` 仍为屏障专用全格式容器，lane 槽不得回退共用 |
| — | **记录** | `NullClipboardHost`：单测/空实现桩（`ClipboardCapabilityTests` 等），**非生产路径**，不列入待拆生产债务 |
| **Phase 1 封口** | **partial · 不可签字** | 2026-12-28 G5：`tools/ai/g5-clipboard-acceptance.sh` 已入仓；**P0-WIN / G5-4 BLOCK**（Win `3497982c` 部署后无 `file promise: rendered` 日志）；**B-2 FAIL**（lazy 开启仍见 Mac `file clip: streaming` / Win offer 预取）。结构债 C-8 已关，真机文件粘贴与 lazy 语义待复测后签字 |

### 6.1 运行时未决（仅记录，不臆断根因）

| 项 | 观察 | 状态 |
|---|---|---|
| Win 周期 `client "…" is dead` | 根因链：对端 **core 事件线程** 或 Win **钩子/窗口线程** 在剪贴板上同步阻塞 → 无法按时读 socket/发 keep-alive → `ClientProxy1_0` 闹钟到期。已落地：Win `MSWindowsClipboardWorker`（P0-1）、`notifyInputMayPaste` 去掉 `syncClipboards()`（P1-1）、`InputOrigin` 止误 drop/reclaim（P0-2）。真机同 SHA 复测待记日志窗 | **partial · 待同 SHA 验收** |
| Mac↔Win **文件**剪贴板 | 2026-12-28：`3497982c` 已部署；Win 全日志仅见旧 `WM_RENDERALLFORMATS`，**无**部署后 `registered→prefetched→WM_RENDERFORMAT→rendered` 链；需真机 Mac 发 offer + Win 双击粘贴取证 | **G5 阻塞**（见 `g5-clipboard-acceptance.sh` P0-WIN） |

---

## 7. 变更日志（续）

| 日期 | 变更 |
|------|------|
| 2026-12-28 | 新增 `CLIPBOARD_PHASE1_STATUS.md`；§6 增 Phase 1 封口 partial、文件剪贴板 open 项；统一「Orchestrator as-built ≠ Phase 1 done」口径 |