# 架构审查 · 根因分析 · 整改方案 · 设计复核（2026-12-18）

> **范围**：Deskflow-Pro `main`（`4f0b260`）代码 + `.cursor/skills/deskflow-pro-development/` + `docs/design/`、`docs/architecture/`。
> **外部参照**：ShareMouse 7.0.33（macOS）/ 7.0.30（Windows）只读静态分析，见 `WorkBuddy/2026-12-17-14-10-08/ShareMouse-Intel/FACTS.md`（引用 ID 如 `SM-FEA-014`）。
> **配套交接**：[`docs/dev/CURSOR_HANDOVER_ARCH_FIX.md`](../dev/CURSOR_HANDOVER_ARCH_FIX.md)（可直接交给 Cursor 执行）。
> **性质**：审查结论 + 整改意见，**不是**新真源；真源仍是 `USER_GOALS.md`，任务状态仍是 `MESH_DEVELOPMENT_TRACKER.md`。

---

## 1. 结论摘要

| 维度 | 现状评分 | 核心问题 |
|---|---|---|
| DDD | 40% | 端口骨架在；聚合/值对象/防腐层未落地；mesh 领域直读写 `Settings` / `QNetworkInterface` / `QSettings` 文件 |
| 策略模式 | 50% | mesh / pairing 是真策略；剪贴板策略接口零引用，lazy/eager 分支仍在 `Server.cpp` 深嵌套 + 全局原子 |
| 插件模式 | 60% | 注册表 + Null 回退在；模块工厂桥回旧 `IPlatformComputer`，未产出真 Adapter；`SafeClipboardFilePort` 无异常捕获 |
| Skill 准确/完整 | 60% | frontmatter 合规、引用文档 12/12 存在；但列举的多个类型不存在，**且与代码存在直接矛盾规则** |
| 设计（对照 ShareMouse） | 方向正确，**有 3 个 P0 缺口** | 双 core 同机仲裁未定义；发现无组密钥鉴权；主机状态门闸（睡眠/锁屏）未设计 |

**一句话**：不是“不会分层”，而是**落地流程缺“完成定义”与机器门禁**，导致规范停留在 to-be 蓝图、代码以最小改动补丁叠在旧路径上；设计层面主体方向正确，但对 ShareMouse 已验证的三个真实痛点（同机双角色冲突、发现鉴权、主机状态门闸）尚未闭环。

---

## 2. 问题根因（机制层，不是“某个人写错”）

| # | 根因 | 表现证据 | 为什么持续发生 |
|---|---|---|---|
| R-1 | **规范写 to-be，代码只交“壳”，缺 DoD** | `IFileClipTransport` / `INonFileClipboardSync` / `IClipboardImageSync` 头文件存在但**零引用**；`ClipboardOrchestrator` 只有 3 个方法 | “新建端口/接口”被当作完成；没有“旧路径必须删除、调用方必须迁移、必须单测”的完成定义 |
| R-2 | **文档把目标类型写成现存规范** | `SKILL.md` 列 `FileClipSession`、`IFileTransferUI`、`TransferPolicy` lazy/eager 变体、`IDiscoveryTransport`、`IUiThemePort`（实际 `IUiTheme`）——代码中均无 | 规范没有 `[as-built]` / `[to-be]` 标记；Agent 无法区分“已存在”与“计划中”，也无法校验 |
| R-3 | **没有可执行门禁** | 无反模式 grep 检查；“端口是否被引用/是否有实现”无检查；`pro-test.sh` 只跑既有单测 | 违反规则的代码能编译、能过测试；规则只靠 Agent 自觉 |
| R-4 | **全局原子是最小阻力路径** | `lazyFileClipboard()` 在 `IClipboard.cpp:210`（平台无关层）、两平台 `*Clipboard.cpp`、`*Computer.cpp` 被读；`ClipboardOrchestrator.cpp:49`、`Client.cpp:602/658` 在写 | skill §4 禁止“模块写全局原子”，但**唯一写它的就是 skill 指定的 Orchestrator**，且未给替代 API 与迁移清单 → 规则自相矛盾，被合理绕过 |
| R-5 | **插件只做到注册表，没做到工厂** | `MacClipboardModule::createFilePort` / `WinClipboardModule::createFilePort` 返回 `PlatformComputerFilePort(computer, caps)` 桥回旧对象；`OSXClipboardFileAdapter` / `MSWindowsClipboardFileAdapter` 另由 `*Computer` 内部 `new` | 为兼容旧 `IPlatformComputer` 选了“桥”这条最省事路径；平台 `#if` 放在模块里“看起来合规”，掩盖模块没解耦；**同一 OS 两套适配器路径** |
| R-6 | **TRACKER 状态通胀** | `M3-3` 标 `done`，但 `kMsgCInputSwitchHint` 只有常量（`ProtocolTypes.cpp:61`）无收发 handler；`M4-1/M4-2` 标 `done`，实际只有 `NullHostStateProvider` / `NullPanicKeyHandler`；`MB-CL1` 标 `in_progress`，实际只有两个死头文件 | “代码存在”= done；后续 Agent 在错误前提上继续叠加，不再回头补接线 |
| R-7 | **领域边界未定义（只写了 clipboard）** | mesh 域：`MeshGroupRegistryBuilder.cpp:8-12` 直接 `Settings` + `QNetworkInterface`；`MeshPlanService.cpp:26` 查询里写 `Settings::setValue`；`MeshLayoutNotify.cpp:8-15` 领域层写文件/QSettings/IPC；`MeshConnectionStrategyRegistry.cpp:98` 策略选择读 `Settings` | skill 几乎只详述 clipboard；没写“允许 Qt 基础类型，禁止 Settings/QSettings/QNetworkInterface/文件 I/O”；mesh 近期是主力改动区，**无规范可依** |
| R-8 | **缺架构审计节奏** | `SESSION_HANDOFF.md` 只记部署与 IP，不记“哪些端口是壳 / 哪些规则有豁免” | 无周期性架构复核 → 漂移只在人工审查时暴露 |

**派生问题（同一根因）**：
- `OSXClipboardFileAdapter.mm:24` 静态 `s_promiseContext` + 裸 `new/delete`，违反 skill 自己的插件检查清单；
- `SafeClipboardFilePort` 名为“故障防火墙”但无 `try/catch`；单测 `ThrowingFilePort`（`ClipboardModuleRegistryTests.cpp:15`）实际不抛异常，测试名与断言不符；
- `PlatformClipboardModuleRegistry.cpp:59` 用字符串 `"null"` 识别回退模块；注册表无锁；
- `MeshOrchestrator.cpp:19-23` `m_planDirty` 置 false 后无任何路径再置 true（缓存永不失效）；
- `SwitchConditionRegistry` 硬编码两个成员，不是注册表；`SwitchCondition.h:16` 注释引用 `Server::getCorner`（领域反向知道应用层）。

---

## 3. 整改原则

1. **先减法后加法**：零引用死接口要么删、要么“实现 + 接线 + 单测”一次到位；禁止“以后可能用”的预留端口。
2. **单一事实源 + 状态标记**：每个接口/类型标 `[as-built]` 或 `[to-be]`；`TRACKER` 的 `done` 定义改为“代码 + 接线 + 单测（或 verified）”，壳代码只能 `partial`。
3. **规则可执行**：每条禁止项配 grep 命令并接入 `pro-test.sh`（或 `tools/ai/arch-lint.sh`），否则不写进 skill。
4. **全局状态退役走三步**：先提供新 API（Orchestrator/Registry）→ 迁移全部调用方 → 删除全局原子/禁止读写；每步单独 commit，可 bisect。
5. **设计问题单独跟踪**：设计文档补强与代码整改并行，不互相阻塞 G1/G2（遵守 governance：不得以 Phase 挡 G1/G2）。

---

## 4. 整改工作包（WP）

> 详细执行步骤、文件清单与验收命令见交接文档；此处为范围与验收口径。

### WP-0 规范与状态校准（先做，防 Cursor 照错文档改）
- `SKILL.md` / `reference.md`：每个类型加 `[as-built]` / `[to-be]`；删除或标注不存在类型（`FileClipSession`、`FileDescriptor`、`IFileTransferUI`、`LazyFileTransport`/`EagerFileTransport`、`TransferPolicy::decide`、`IDiscoveryTransport`、`IUiThemePort`）；修正 `** never **`。
- 自相矛盾规则改写：§4 “模块不得写 `lazyFileClipboard()`” 改为“禁止**新增**对 `lazyFileClipboard()` 的读取/写入；存量清单见 `ARCH_STATUS`；唯一写点 = `ClipboardOrchestrator`”。
- 新增 `docs/architecture/ARCH_STATUS.md`：接口清单 + 状态（as-built/partial/dead/to-be）+ 豁免项（如 `Server.cpp` 平台宏）。
- `TRACKER` 纠偏：`M3-3`、`M4-1`、`M4-2` → `partial`；`MB-CL1` → `todo`（或随 WP-1 决定删除）；`M5-1/M5-2` 的 `done` 注明“单测覆盖，真机待签字”。
- 架构文档修订：`DESKFLOW_PRO_ARCHITECTURE.md` 章节编号（§8 排到 §5 前）、§3.2 “唯一入口/已实现”与代码对齐。

### WP-1 剪贴板策略收口 + 全局原子退役（P0）
- 死接口处置（二选一，**默认删除**）：`IFileClipTransport`、`INonFileClipboardSync`、`IClipboardImageSync` 及 `CapabilityFlags` 中未被引用的常量；`reference.md` 同步改为 to-be。
- `ClipboardOrchestrator` 增 `lazyFileClipboardEnabled()`、`syncClientLazyFileClipboard(serverSupportsLazy, localCaps)`；成为**唯一**读写 `lazyFileClipboard` 的地方（或把原子收进 `FileClipboard.cpp` 的私有静态并由 Orchestrator 传参）。
- 调用方迁移：`IClipboard.cpp:210`（平台无关层禁止读全局）、`OSXClipboard.cpp:298`、`MSWindowsClipboard.cpp:339`、`MSWindowsComputer.cpp:547/1713`、`OSXComputer.mm`（经 `OSXClipboard.cpp`）、`Client.cpp:598-602/657-658`。
- 验收：`grep -rn "setLazyFileClipboard\|lazyFileClipboard" src/lib` 仅剩 `FileClipboard.cpp`（定义）与 `ClipboardOrchestrator.cpp`（调用）；`IClipboard.cpp` 零命中；`pro-test.sh` 通过；新增单测覆盖 Client/Server 两侧决策。

### WP-2 插件工厂产出真适配器（P0）
- `MacClipboardModule` / `WinClipboardModule::createFilePort` 返回 `OSXClipboardFileAdapter` / `MSWindowsClipboardFileAdapter`（构造仍可传入 `IPlatformComputer*`，但由模块 new，Computer 不再内部 new）。
- `Computer` 只持有模块产出的 `m_fileClipPort`：`getClipboardFilePaths` 去掉回退 `m_computer->...`；`setFilePromise` 去掉重复能力检查（由 `SafeClipboardFilePort` 统一）；`clearFilePromise` 只调 port 一次。
- `PlatformComputerFilePort`：删除，或仅保留为“无模块时的兼容桥”并在 `ARCH_STATUS` 标注豁免（默认删除）。
- 验收：`grep -rn "PlatformComputerFilePort" src/lib` 仅剩定义或 0；`grep -n "m_computer->getClipboardFilePaths\|m_computer->setFilePromise" src/lib/deskflow/Computer.cpp` 为 0；单测断言模块返回的 port 动态类型。

### WP-3 安全边界与异常（P0）
- `SafeClipboardFilePort` 每个方法包 `try { ... } catch (const std::exception&) / catch (...)`，失败返回 `false` / no-op + `LOG_WARN`；单测改为真抛异常的 `ThrowingFilePort`（`getFilePaths`/`setFilePromise`/`clearFilePromise` 至少各抛一次），断言不崩溃且返回 false。
- `OSXClipboardFileAdapter` 去静态 `s_promiseContext`：改实例成员 `std::unique_ptr<PromiseContext>`；`fulfillPendingPasteForEventTap()` 改实例方法，`OSXComputer.mm:1236-1241` 改调 `m_fileClipAdapter->...`；若 event tap 回调需要静态入口，仅保留“单实例注册”的受控访问并在类注释写明约束。
- 注册表：`m_builtinRegistered` 改 `std::once_flag`/`std::call_once`；`selectModule` 去掉字符串 `"null"` 判断，改 `IPlatformClipboardModule::isFallback()` 虚函数。
- 验收：`grep -n "static.*s_promiseContext\|new PromiseContext" src/lib/platform/OSXClipboardFileAdapter.*` 为 0；单测构造两个 adapter 互不影响；`ClipboardModuleRegistryTests` 含真实异常用例。

### WP-4 Server/Client 平台分支与 Orchestrator 扩权（P1）
- `Server.cpp:2627` `QEventLoop` 等待逻辑 → 端口 `IPlatformEventPump`（macOS 实现 processEvents，其他 sleep）注入 `Server`/`ClipboardOrchestrator`；`:555` secure-input 通知 → 走 `PrimaryClient` 已有方法或平台端口；`:179/:246` `WINAPI_LIBPORTAL` 启动顺序 → 平台启动策略端口。
- `Server.cpp` 文件剪贴板大块（`handlePrimaryFileOffer` / `installPrimaryFilePromise` / `syncClipboards` 文件分支 / `onFileClipboard*`）**先委托、后删除**迁入 `ClipboardOrchestrator`；`Client::sendClipboard` 文件分支同样委托。
- 验收：剪贴板相关 `Server.cpp` 仅剩事件注册与委托调用；`grep -n "#if defined(__APPLE__)" src/lib/server/Server.cpp` 在剪贴板区域为 0；`pro-test.sh` 通过。

### WP-5 mesh 领域净化 + 小缺陷（P1）
- `MeshPlanService::isMeshGroupConfigured()` 去掉写 `Settings`（迁移到 GUI 启动迁移器/`SettingsMigrator`）；`MeshGroupRegistryBuilder` 的 `Settings` + `QNetworkInterface` 探测移到 adapter（`ISettingsStore` / `ILocalAddressProbe`）；`MeshConnectionStrategyRegistry::activeStrategy()` 的策略 id 由调用方（UseCase）传入，不读 `Settings`；`MeshLayoutNotify` 的文件/QSettings/IPC 移到 `gui`/`net` adapter，领域层只暴露 `notifyAuthorityLayoutChanged(revision, json, sink)` 纯逻辑或事件。
- `MeshOrchestrator`：删除 `m_planDirty` 缓存（每次 `buildPlan` 很便宜）或提供 `invalidate()` 并在 registry/layout 变化时调用。
- `SwitchConditionRegistry` 改真注册表：`std::vector<std::unique_ptr<SwitchCondition>>` + `registerCondition()`；`SwitchCondition.h:16` 注释去掉 `Server::` 引用，改 `SwitchEvaluationContext`。
- 验收：`grep -rn "Settings\|QSettings\|QNetworkInterface\|QFile" src/lib/deskflow/mesh/*.cpp` 仅剩已登记豁免（目标 0，若保留 adapter 则移出 `mesh/` 目录）；`MeshConnectionStrategyRegistryTests`、`MeshOrchestratorTests` 通过。

### WP-6 设计补强（P1，与 WP-1..5 并行；改文档，不改 wire）
见 §5 设计问题清单 D-01..D-12 的“建议动作”，落到 `MESH_PRODUCT_SPEC.md`、`PAIRING_AND_SECURITY.md`、`MESH_DEVELOPMENT_TRACKER.md`、`SHAREMOUSE_PUBLIC_MODEL.md`、`USER_GOALS.md`（仅统一措辞，不改目标）。

---

## 5. 设计复核（对照 ShareMouse 事实）

### 5.1 设计做对的部分（保持）

| 设计决策 | ShareMouse 对照 | 评价 |
|---|---|---|
| 不抄 CRLF 文本协议，沿用 Deskflow 消息表 | `SM-PRO-003` 40 条命令 | ✅ 正确（`07-vs-deskflow.md` 同结论） |
| TCP 24800 / UDP 24801，不抄 6555/1046 | `SM-PRO-001/002` | **已修订 2026-12-30**：24802 数据通道采纳 `SM-PRO-005` 语义，见 `CLIPBOARD_AND_DATA_TRANSPORT.md` |
| TLS 默认开 + 组密钥 + 指纹 | `SM-ENC-006` 默认明文、`SM-SEC-002` 无认证发现 | ✅ 方向领先（但见 D-02/D-09：代码尚未强制） |
| W-01 稳定屏 ID（`CGDisplayCreateUUIDFromDisplayID` / `DeviceID`） | `SM-CMD-014` 显示器序列号、`SM-MON-004` | ✅ 语义对齐 |
| W-02 `ScreenLayout` + revision/timestamp/editSource 冲突裁决 | `SM-CMD-015`~`019` 布局命令 | ✅ 比 ShareMouse 更清晰；DisplayTile 不变量（§5.2.1）解决“扩展屏被当节点”的真实坑 |
| 双 core（server + outbound）作为过渡 | ShareMouse 单进程双角色 | ✅ 务实（USER_GOALS §3 已接受），但见 D-01 |
| 剪贴板热键 `ClbHotkey` 不做（D-01） | `SM-FEA-005` 默认占 Cmd+V | ✅ 合理规避 |
| `rc_*` 远控 out of scope（D-02） | `SM-CMD-035`~`037` | ✅ 定位清晰 |
| 剪贴板格式（Text/HTML/RTF/Bitmap/PNG/JPEG/…/FileList） | `SM-DAT-002` 6 种旧格式 | ✅ Deskflow 更全，无需补 RTFD/ANSI |
| 文件懒传 + 能力协商 | ShareMouse 直接走第二数据通道 | ✅ 领先；见 D-11 磁盘空间预检缺口 |

### 5.2 设计问题清单

| ID | 级别 | 问题 | 证据（代码/事实） | 建议动作 |
|---|---|---|---|---|
| **D-01** | **P0** | **双 core 同机仲裁未定义**：每机同时跑 `deskflow-core server` + `mesh-outbound client`。两进程都会监听本机剪贴板、都可能接触输入注入；设计只在 O-25 写“后续收敛单进程”，没定义 R1 的仲裁规则 | `SymmetricMeshUseCase.cpp` 写 `mesh-outbound-client.ini` 并拉 client core；ShareMouse 单进程双角色（`SM-ARCH`）不存在此问题；`fakeInputBegin/End` 只在单进程内有效 | 在 `MESH_PRODUCT_SPEC.md` 增“同机双 core 仲裁”节，至少写死：① **剪贴板归属**：仅 server core 抓取/广播本机剪贴板；outbound client 的剪贴板同步由对端 server 的 `DSetOptions` 关闭，或显式忽略其触发的本地变更；② **输入回环**：outbound 注入的事件不得被本机 server 再捕获（给出 OS 层判定或 IPC 令牌）；③ 加 R1 真机用例：Mac 复制→Win 粘贴→Mac 再粘贴 不产生回环、不重复弹窗；在收敛单进程前**不得**把双 core 当最终形态 |
| **D-02** | **P0** | **发现无组密钥鉴权**：设计写“UDP 24801 + 组密钥过滤/同组才展示”，但 `ServerDiscovery.cpp` 广播/查询 payload 无任何 `groupKey`/HMAC 字段，等于与 ShareMouse 同风险 | `SM-SEC-002`（UDP 广播无认证）；`grep groupKey src/lib/deskflow/ServerDiscovery.cpp` 零命中 | 设计补 discovery 报文认证：`HMAC-SHA256(groupKey, nonce‖timestamp‖screenName)` + 接收方验签/防重放；或首期明确“发现仅提示，入组必须配对密钥校验”，并在 `PAIRING_AND_SECURITY.md` 写明威胁模型；补单测（错误密钥丢弃、重放丢弃） |
| **D-03** | **P0** | **主机状态门闸（W-03）设计不完整**：`IHostStateProvider` 只有 `isDarkThemeActive()` / `isScreensaverActive()`，没有 `acceptsRemoteInput()`，也没有睡眠/锁屏/注销状态；协议只有 `kMsgCScreenSaver` | `SM-FEA-014` `SyncPCState_0..6`（电源/休眠/屏保/锁屏/登录），`07-vs-deskflow.md` 称“真实痛点”；`IHostStateProvider.h:14-15` | 扩展端口为 `HostState { Active, Idle, Locked, Sleeping, LoggingOff, ShuttingDown }` + `acceptsRemoteInput()`；新增 `kMsgDHostState`（定宽字段，先登记 `protocol_reference.md`）或扩展 `kMsgCScreenSaver`；在 `*Computer` 注入入口前置门闸；写入 W-03 验收（对端睡眠→停止注入并提示） |
| **D-04** | **P1** | **SwitchCondition 语义与 ShareMouse 相反**：Pro 的 `CornerSwitchCondition::preventsSwitch` 是“角落**阻止**切换”（Deskflow 热角语义），而 ShareMouse `CanSwitchCorners=1` 是“**允许**角落切换”；且设计里的 FullScreen/Maximized/Force 条件不存在 | `SwitchCondition.cpp:10-16`；`SM-FEA-009~011`；`MESH_GLOBAL_PLAN.md:89` 标 📋 但 `TRACKER` `M3-1` 标 `done` | 改名 `CornerJumpZoneCondition`（或 `BlockedCornerCondition`）避免接反；补 `FullScreenCondition` / `MaximizedCondition` / `ForceCondition`（`manualswitch` 语义）；`SwitchConditionRegistry` 真注册表化（WP-5）；`TRACKER M3-1` 改 `partial` |
| **D-05** | **P1** | **Panic 键设计过简**：`IPanicKeyHandler::onPanicKeyPressed()` 无本地捕获优先级、无连按计数、无键配置；默认 Esc 与“把 Esc 发给远端”冲突 | `SM-FEA-013` `PanicKey=Esc` + `PanicCount=2`；`IPanicKeyHandler.h:15` | 明确“本地事件钩子先于远端转发消费 Esc/组合键”；接口扩为 `setKey/PanicCount` 或配置对象；写入 W-04 验收（远端控制中按 Esc 立即夺回且**不**向远端发送 Esc；连按 2 次断开） |
| **D-06** | **P1** | **单权威（stableId 字典序最小）缺离线降级**：权威节点不在线时布局是否可编辑、如何合并未定义 | `USER_GOALS` D-03a；`MeshLayoutSyncPolicy` 只处理两端都有 layout 的冲突 | W-02 补“权威离线”分支：非权威只读 + 允许“临时本地编辑，重连后按 `Manual > modifiedAt > revision` 合并”；不新增 profile（守 USER_GOALS §4） |
| **D-07** | **P1** | **TLS“不可关闭”只写在文档**：`SettingsDialog.cpp:234` 仍可切换 `security/tlsEnabled`，`ServerApp.cpp:382/473` 按值分支 | `SM-ENC-006`（ShareMouse 默认明文）是 Pro 的差异化优势；`GAP-ANALYSIS.md` N-02 | 设计明确“产品级不可关”：GUI 隐藏/禁用该开关，core 忽略 `false`（或仅测试构建可关）+ 单测；`PAIRING_AND_SECURITY.md` 加验收门禁 |
| **D-08** | **P1** | **`kMsgCInputSwitchHint` 只登记未接线**：`ProtocolTypes.cpp:61` 有常量，无任何发送/处理；`TRACKER M3-3` 标 `done` | `grep INSW src/lib` 仅常量 | 二选一：① 接线（发送 + Server handler + 单测）；② 从 TRACKER 退回 `todo` 并在协议文档标“已登记未实现”，避免假完成 |
| **D-09** | **P1** | **TRACKER 状态与设计标注互相矛盾**：`M4-1/M4-2` 标 `done` 但只有 Null 实现；`M5-1/M5-2` 标 `done` 但 R1-7 真机 `todo`；`MESH_GLOBAL_PLAN` 标 `SwitchCondition` 📋 而 `M3-1` 标 `done` | `NullHostStateProvider.h`、`NullPanicKeyHandler.h`；TRACKER 行 M4-1/M4-2/M3-3/M5-1 | 统一状态口径：`done` = 代码 + 接线 + 单测；`verified` = 真机签字；Null 实现只能 `partial`（接口 + 空实现） |
| **D-10** | **P2** | **Windows 稳定屏 ID 的稳定性未定义**：`DeviceID` 在换驱动/换接口时可能变化；macOS UUID 跨重启稳定 | `SM-MON-004` 用 NSScreen 序列号；`MESH_PRODUCT_SPEC.md §5.1` 仅写 `EnumDisplayDevices → DeviceID` | 补规范化与 fallback 规则（EDID serial → DeviceID → 名+分辨率 hash），以及“未识别屏”在布局页的重映射交互 |
| **D-11** | **P2** | **文件接收缺磁盘空间预检**：ShareMouse 传输前预检（`SM-DAT-006`），Deskflow lazy 接收直接写 staging，空间不足到中途才失败 | `FileClipboard.cpp Sink::open` 只建目录；`clipboard_lazy_transfer.md` 失败表未列“磁盘不足” | `clipboard_lazy_transfer.md` 增“接收前可用空间 ≥ manifest 总大小（含余量）”预检 + 失败提示 token；`Sink::start` 前置检查 + 单测 |
| **D-12** | **P2** | **文档口径冲突**：`USER_GOALS §4` 写“反编译 ShareMouse 闭源包”out of scope，而 `MESH_GLOBAL_PLAN` 大量引用 `SM-*` 逆向事实 ID；`SHAREMOUSE_PUBLIC_MODEL.md` 写“禁止反编译作为真源”，`MESH_PRODUCT_SPEC` 头部又写“禁止反编译”却引用 `ShareMouse-Intel/` | `USER_GOALS.md §4`、`MESH_GLOBAL_PLAN.md` 头部、`SHAREMOUSE_PUBLIC_MODEL.md` 头部 | 统一措辞：“逆向产物仅作**能力语义参考**，不入库、不进运行时、不复制代码/密钥；产品真源仍是 USER_GOALS；线协议/代码按 DDD 重写”。修订 `USER_GOALS §4` 该条为“不依赖/不复制 ShareMouse 闭源实现” |

### 5.3 与 ShareMouse 能力对齐复核（只列有偏差的）

| 能力 | ShareMouse 事实 | 设计/代码现状 | 结论 |
|---|---|---|---|
| 同机双角色 | 单进程，`clientConnected`/`serverConnected` 两布尔 | 双 core（过渡） | 可接受，但缺仲裁规则（D-01） |
| 发现鉴权 | 无认证（`SM-SEC-002`） | 设计称组密钥过滤，代码未实现 | **设计领先、实现未达**（D-02） |
| 主机状态 | `SyncPCState_0..6` 七态 | 仅屏保/暗色 bool | 缺口（D-03） |
| 切换条件 | 角落/全屏/最大化/强制（`SM-FEA-009~011`、`SM-CMD-011`） | 仅“热角阻止” + 锁屏 | 语义需校正（D-04） |
| Panic | Esc + 连按 2 次（`SM-FEA-013`） | Null 实现、接口过简 | 缺口（D-05） |
| 布局名/自动排布/显示器热键 | `SM-CMD-016/020/012` | 归 P2 / 不做 | 与 USER_GOALS §4 一致，保留 |
| 暗色同步 | `godark` 仅广播 | 有 `HostAppearanceBroadcast`（仅 macOS 读取） | 方向一致，Win 只广播（D-04 决策） |
| 传输预检 | `SM-DAT-006` 磁盘空间 | 无 | 小缺口（D-11） |
| 更新分发 | `getupdate`/`updateavail` | 规划 W-06 | 与 R4 一致 |

---

## 6. 文档一致性修订清单（WP-0 / WP-6 会改）

| 文件 | 修订点 |
|---|---|
| `.cursor/skills/deskflow-pro-development/SKILL.md` | 类型加 `[as-built]`/`[to-be]`；删/标不存在类型；改写全局原子规则；补 mesh/layout/input/connection 四域 DDD 表；补“Qt 基础类型可用，Settings/QSettings/QNetworkInterface/文件 I/O 禁止进领域”；加 `pro-test.sh` + `arch-lint.sh` 必跑；修 `** never **` |
| `.cursor/skills/deskflow-pro-development/reference.md` | §5 状态改真实（1 骨架 / 2-3 双路径 / 4 仅 legacy 映射 / 5 仅包全局开关）；决策树补“Qt 基础设施归属”分支 |
| `.cursor/rules/deskflow-pro-design-governance.mdc` | 文档阅读顺序 §8 与架构文档编号对齐（或修文档编号） |
| `docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md` | 章节编号重排；§3.2 “唯一入口/已实现”与 WP-2 后代码一致 |
| `docs/architecture/PRO_TARGET_ARCHITECTURE.md` | 已基本正确；补 `ARCH_STATUS` 链接与“状态标记”要求 |
| `docs/design/MESH_PRODUCT_SPEC.md` | 补 D-01 仲裁节、D-03 主机状态、D-05 Panic、D-06 权威离线、D-08 switch hint 状态、D-10 stableId fallback、D-11 磁盘预检 |
| `docs/design/MESH_GLOBAL_PLAN.md` | 统一逆向产物措辞（D-12）；`SwitchCondition` 状态与 TRACKER 对齐 |
| `docs/design/MESH_DEVELOPMENT_TRACKER.md` | M3-3/M4-1/M4-2 → partial；M3-1 → partial；MB-CL1 → todo/删除；补“done 定义” |
| `docs/design/ui/PAIRING_AND_SECURITY.md` | 补发现鉴权（D-02）与 TLS 不可关（D-07） |
| `docs/design/research/SHAREMOUSE_PUBLIC_MODEL.md` | 与 D-12 统一措辞，保留“公开模型”定位 |
| `docs/dev/clipboard_lazy_transfer.md` | 补磁盘预检（D-11）与“全局原子退役后”的决策入口说明 |

---

## 7. 本次明确不做

- 不改线协议（除 WP-6 文档中“登记待实现”的 `kMsgDHostState` 设计草案，不落代码）。
- 不做单进程双角色收敛（保留 `--new-instance` 过渡，仅补仲裁规则与验收）。
- 不补 ShareMouse 的 `rc_*`、`ClbHotkey`、多 layout profile、peer 更新分发（守 `USER_GOALS §4`）。
- 不动稳定线 `deskflow-src` / `ninghonggang/deskflow` / `/Applications/Deskflow-TIS.app`。
- 不提交 `translations/deskflow_*.ts`。
