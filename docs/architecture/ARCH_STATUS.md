# Deskflow-Pro 架构实现状态（as-built 真源）

> 与 `PRO_TARGET_ARCHITECTURE.md`（to-be）对照使用。Agent 动手前更新本表；WP 完成后迁移状态并削减豁免行。  
> 审查与整改真源：`ARCH_RECTIFY_2026-12-22.md` · `ARCH_REVIEW_2026-12-24.md`（含 §6 复核更新）· `ARCH_REVIEW_2026-12-18.md` · 执行单：`docs/dev/CURSOR_HANDOVER_ARCH_FIX.md`（WP-0..WP-6，已被 2026-12-22 整改取代）

**状态词**：`as-built` 已接线可用 · `partial` 骨架/双路径 · `dead` 零引用待删 · `to-be` 仅设计

---

## 1. 剪贴板端口与策略

| 类型/接口 | 位置 | 状态 | 调用点 / 备注 | WP |
|-----------|------|------|---------------|-----|
| `IClipboardFilePort` | `deskflow/clipboard/` | as-built | `Computer::m_fileClipPort` | — |
| `SafeClipboardFilePort` | `deskflow/clipboard/` | as-built | 全 override try/catch + `Throwing*` 单测（WP-3） | — |
| `PlatformClipboardModuleRegistry` | `deskflow/clipboard/` | as-built | 工厂返回 `OSX`/`Win` 真适配器（WP-2） | — |
| `ClipboardOrchestrator` | `deskflow/clipboard/` | as-built | 三路分路 + `fetchAsync` 接口 + `ClipboardOwnership`；`ClipboardPrimaryTransfer` 持有 receive/senders/watchdog；**实际异步实现仍为 `FilePromiseSyncFetchAdapter` detached 线程包装阻塞 fetch**（见 §6 C-2） | — |
| `ClipboardPrimaryTransfer` | `deskflow/clipboard/` | as-built | `Server` 不再持有 `m_primaryReceiver` / `m_fileSenders` | — |
| `IClipboardHost` | `deskflow/clipboard/` | as-built | 薄组合：7 个角色端口，自身纯虚函数数 0 | — |
| `ClipboardOwnership` | `deskflow/clipboard/` | as-built | `ownershipOrigin` / `pathResolution` 槽位字段 + echo grab 判定单测 | — |
| `CapabilityRegistry` / `TransferPolicy` | `deskflow/clipboard/` | partial | 无 `decide(ClipboardPayload)` | to-be |
| `IFileClipTransport` | — | removed (WP-1) | 需时按 to-be 重设计 | — |
| `INonFileClipboardSync` | `deskflow/clipboard/` | as-built | `BarrierClipboardTextSync` + `ClipboardEagerLanes::fillTextLaneView`（仅 Text/HTML/RTF）→ `Server::syncClipboards` 独立调用；`m_textClipboard`/`m_textSeqNum` 已填充但 seq 生产代码零读取 | Phase 1 槽位字段已落地，seq/清空语义待收口（§6 C-3/C-4） |
| `IClipboardImageSync` | `deskflow/clipboard/` | as-built | 独立虚接口 + `BarrierClipboardImageSync`（`fillImageLaneView`，不转发文本端口）；`Server::syncClipboards` 第二路 `pushToActive`；`m_imageClipboard`/`m_imageSeqNum` 已填充但 seq 生产代码零读取 | Phase 1 槽位字段已落地，seq/清空语义待收口（§6 C-3/C-4） |
| `ClipboardEagerLanes` / `ClipboardThreeWayContract` | `deskflow/clipboard/` | as-built | 三路格式契约与 lane 填充；单测 `ClipboardThreeWayIsolationTests` | — |
| `FileClipSession` / `FileDescriptor` | — | to-be | 现状 `fileclip::Receiver/Sender/Manifest` | — |
| `IFileTransferUI` | — | to-be | 现状 progress dialog 在基础设施 | — |
| `LazyFileTransport` / `EagerFileTransport` | — | to-be | 现状 Proxy + `fileclip` | — |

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
| D-01 mesh 输入仲裁 | `Server.cpp` + core IPC | as-built | D-01a IPC + 边界 grace；D-01b 四态 + 键/按钮/滚轮 `fromInjected` 与 relay 门控（`Server.cpp` 12 处 `mesh D-01b`）；`InputOwnershipService` 尚未建立，属 Phase 2.1/2.2 待替换的补丁栈；`drop injected` 为 `MeshInputOwnership.cpp:67-81` 对注入回流的刻意丢弃，非故障证据 | M0-9 |
| `IPeerHandshake` | `connection/` | as-built | `Barrier19PeerHandshake` + `ClientProxyUnknown` | MB |
| `ITlsPeerAuthenticator` | `connection/` | as-built | `FingerprintTlsPeerAuthenticator` | MB |
| `IDiscoveryTransport` | `discovery/` | as-built | UDP 包装 `findServer` / `Responder` | MB |
| `ILayoutCompiler` | `layout/` + `gui/layout/` | as-built | 端口在 deskflow；实现在 gui | MB |
| `IHostStateProvider` | mesh | as-built | `MeshHostStateRegistry` + `kMsgDHostState` | M4 |
| `IPanicKeyHandler` | mesh | as-built | `ConfigurablePanicKeyHandler` | M4 |
| `kMsgCInputSwitchHint` | `input/InputSwitchHintCodec` | as-built | Server handler + client wire hook | M3 |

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

---

## 6. 当前 as-built 的客观代码债（2026-12-24 收口后 · 基线 `1bf924c`）

> 纯代码核验结论。**不代表任何已确认的用户使用症状**；`mesh D-01b: drop injected` 仍为 `MeshInputOwnership` / `InputOwnershipService` 的刻意防回流语义。

| # | 状态 | 说明 |
|---|------|------|
| C-1 | **已关闭** | `Settings::Core::MeshOutboundSession` 注入出站 core；`Client` 以会话标志抑制本地 grab（D-01）；删除 `isMeshOutboundSettingsFile`；出站 ini 不再写 `[server] enableClipboard` |
| C-2 | **已关闭** | `FilePromiseSyncFetchAdapter` 事件投递 + `EventData`；`ServerProxy1_9PasteBroker` + `pending`/`flush` 事件驱动拉取；`arch-lint` 禁 thread/detach/`for(;;)`/`sleep_for`；`AsyncFilePromiseTests` |
| C-3 | **部分** | `Server::syncClipboards` 以 `m_textSeqNum`/`m_imageSeqNum` 驱动 push 去重；文件 lane 仍部分依赖 `m_clipboardSeqNum` 协议序号 |
| C-4 | **部分** | grab/格式消失时 lane 清空；primary 镜像与 sync push 统一读 lane；槽位仍保留 `m_clipboard` 与 lane 并存（见 C-8） |
| C-5 | **已关闭** | `arch-lint` 语义规则（`syncFetch`、per-lane 读取点、核心层 ini 字面量、`Server.cpp` Settings/静态 Registry） |
| C-6 | **部分** | `ServerBootstrapOptions` + `SwitchPolicy` + `InputOwnershipService` 注入；`Server.cpp` 零 `Settings::value`；`mesh D-01b` 日志与 grace/reclaim 时间窗仍在 Server（非表驱动状态机全集） |
| C-7 | **已关闭** | `shouldRelayMouseButtonToActive` 收敛；`InputOwnershipService` + `InputOwnershipServiceTests` |
| C-8 | **未关闭** | `Clipboard.h` / `ServerClipboardSlot` 仍非三路独立物理模型；需后续垂直切片收敛 §3.4.1 |