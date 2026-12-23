# Deskflow-Pro 架构整改方向与步骤（2026-12-22）

> **性质**：整改总纲 = 问题分析 + 目标架构（无中间态）+ 分阶段步骤 + 产品级验收闸门。  
> **执行单**：`docs/dev/CURSOR_PROMPT_ARCH_RECTIFY_2026-12-22.md`（可直接粘贴给 Cursor）。  
> **对照**：`PRO_TARGET_ARCHITECTURE.md`（to-be）、`ARCH_STATUS.md`（as-built 账本）、`docs/design/USER_GOALS.md`（产品真源）。  
> **基线**：`5feac89`（HEAD）+ 工作区未提交止血补丁。

---

## 0. 结论（先看这 8 条）

1. 骨架已有 DDD 形状（四域端口、Orchestrator、注册表、策略接口），但**纯度不够**，处于「DDD 形状 + 局部策略 + 大量启发式补丁」的**中间态**。
2. 近期「修了又坏」不是单点 bug，而是 **6 个架构性根因**（R-A ~ R-F）在持续产出新 bug：每修一个现象，就在补丁栈上再叠一层阈值/时间窗/守卫。
3. **最高优先级缺陷**：工作区止血补丁把 macOS 文件 promise 的同步 `fetch` 挪到 GCD 后台线程，而 `fetch` 内部依赖主线程事件泵（`pumpOnce()`）驱动传输 → 文件粘贴会挂起/超时（详见 §2.1 P0-1）。**修好前不得发布。**
4. 目标架构的硬标准只有四条：**端口契约不阻塞**、**输入所有权只有一个决策者**、**策略与配置注入而非 Server 直读**、**端口无静默默认**。
5. 整改分 5 个 Phase（0 止血 → 1 剪贴板 → 2 输入所有权/单进程双角色 → 3 策略注入与端口完整性 → 4 清理与验收），每阶段独立 commit、独立验收。
6. 「不要中间态」的判定：阶段收口时 `ARCH_STATUS.md` 不得有 `partial`；同一能力只允许一条生产路径；禁止以「默认关闭的新开关」保留旧路径；禁止时间窗/阈值/重试次数作为正确性依据。
7. 产品级验收（§5）是**发布闸门**：`arch-lint` 0、`pro-test` 全绿、双机同 SHA、D01-1~7 原始日志、tap timeout=0、非全屏 blocked=0、日志速率上限、剪贴板文本/图像/文件（含延迟渲染）双向、全屏/最大化开关、30 分钟混合稳定性。
8. 输入所有权的终局是 **O-25 单进程双角色**：一台机器一个 core 进程同时持有 server 与出站会话；跨机注入不再经「本机 client core → OS 注入 → 本机 server event tap 回流」，D-01/D-01b 整栈补丁（IPC 原子、grace、nudge、reclaim）随之删除。Phase 2A 先把决策收敛为单一状态机，Phase 2B 再做单进程收敛。

---

## 1. 基线现状

### 1.1 提交与工作区

- HEAD：`5feac89 fix(win): declare readClipboardFilePathsWhileOpen before Any()`
- 工作区未提交（止血补丁，43 文件 +3041/-148，其中 7 个 `translations/*.ts` 占大头）：
  - 剪贴板：`OSXClipboardFileAdapter.{h,mm}`（`beginFulfillPendingPasteForEventTap` 异步化）、`OSXComputer.{h,mm}`（`fileClipboardPromiseActive` override、tap 回调改异步）、`MSWindowsComputer.{h,cpp}`（promise active 跳过读、空快照丢弃）、`Client.cpp`（promise active 延迟上报 grab）、`ClipboardOrchestrator{Grab,FileClipboard,ContentChanged}.cpp`（2s 回声窗、offer 时间戳、`scheduleSyncWhenMouseIdle`）、`ServerClipboardSlotStore.*`、`IClipboardHost.h`、`ServerClipboardHost.cpp`、`FileClipboard.*`（`releaseKeptStaging`）。
  - 输入：`Server.{h,cpp}`（`refreshCachedPrimaryForeground` 150ms 缓存、`SwitchBlockFullscreen/Maximized` 开关、注入移动日志降 VERBOSE、blocked 日志降 VERBOSE 且 detail 变化才打）、`SwitchCondition.{h,cpp}`（ctx 增加两个开关位）、`ForegroundWindowSwitchProbe_Mac.mm`（改用 `cgTopYToCocoaOriginY` 转换）、`Settings.h`（两个新键）。
  - GUI/工具：`ComputerSetupModel.cpp`（DisplayRole 只返回 name）、`ScreenLayoutPresentation.cpp`、`ComputerSetupView.cpp`、`SymmetricMeshUseCase.cpp`（Win outbound ini 改 `$HOME`）、`tools/ai/windows/*.ps1`（部分路径改 `%USERPROFILE%`）。
  - 未跟踪：`MacWindowBounds.h`、`MacWindowBoundsTests.cpp`、`tools/ai/pro-mac-firewall-allow.sh`、若干 Win 诊断脚本、`tools/research/sharemouse/*.dmg`（大文件，**不应入库**）、`.workbuddy-ai/`。

### 1.2 当前架构的真实状态（as-built）

| 域 | 已有 | 仍是中间态的部分 |
|----|------|------------------|
| Connection/Layout | `IMeshConnectionStrategy`+Registry、`IPeerHandshake`、`ITlsPeerAuthenticator`、`ILayoutStore/Compiler`、`MeshOrchestrator` | 对称 mesh 仍每机双 core（server + mesh-outbound client），靠 IPC 原子 + 启发式仲裁 |
| Input | `MeshInputOwnership` 纯规则、`SwitchCondition`+Registry、`IInputRouter`、`IPanicKeyHandler`、`IHostStateProvider` | 决策散在 `Server.cpp` 多个 handler；`isSwitchOkay` 直读 Settings；Registry `static const` 硬编码；blocked 原因二次判定；D-01b 阈值/grace/nudge/reclaim 补丁栈 |
| Clipboard | `ClipboardOrchestrator`（grab/内容变更/peer 生命周期）、`ServerClipboardSlotStore`、`IClipboardFilePort`、`SafeClipboardFilePort`、`PlatformClipboardModuleRegistry` | `IClipboardHost` 57 虚函数肥宿主；primary receive / senders 未迁；`FilePromiseFetch` 同步契约；grab 2s 回声窗；path read failed 走 `scheduleSyncWhenMouseIdle` 启发式 |
| Platform | `IPlatformEventPump`、`IPlatformStartupPolicy`、`*Computer`、`*ClipboardFileAdapter` | 平台层承担业务策略；`fileClipboardPromiseActive()` 默认返回 false（曾导致 macOS 死代码）；注入识别与合成 ⌘V 在 OSXComputer 内联 |

---

## 2. 问题分析

### 2.1 直接缺陷（现象 → 证据 → 状态 → 根治归属）

| # | 现象 / 缺陷 | 证据（文件:行，工作区现状） | 当前状态 | 根治 |
|---|-------------|------------------------------|----------|------|
| P0-1 | **文件粘贴挂起/超时**：止血补丁把 `fetch(i)` 放到 GCD 后台线程执行；而 `fetch` 内部 `postFileFetchEvent` 投递到 server 事件队列（主线程处理），随后 `cv.wait_for(20ms)` 循环并调 `platformEventPump()->pumpOnce(20)`（`QtPlatformEventPump.cpp:15` 新建 `QEventLoop` 并 `processEvents`）。在后台线程泵 Qt 事件循环既不能驱动主线程传输，又违反 Qt 线程亲和 → 只能等到 `kInactivityTimeoutSeconds` 超时失败 | `OSXClipboardFileAdapter.mm:154-198`（`dispatch_get_global_queue`）、`ClipboardOrchestratorFileClipboard.cpp:128-172`（`:151` wait_for、`:160` pumpOnce）、`QtPlatformEventPump.cpp:15-18` | **未修（止血补丁引入）** | Phase 0 先恢复主线程执行（异步派发不阻塞 tap）；Phase 1 真异步端口 |
| P0-2 | 文件粘贴阻塞 event tap：`quartz event tap was disabled by timeout` ×5，均对应 ⌘V 文件粘贴 3–6s | 现场日志 15:24:35 / 15:24:44 / 15:26:17 / 15:48:58 / 15:57:49；原实现 `OSXComputer.mm` tap 回调 `dispatch_sync(main_queue)` | 工作区已改异步（但见 P0-1） | Phase 1 异步 `FilePromiseFetch`，tap 回调零阻塞 |
| P1-1 | `LOG_INFO` 每事件刷屏（Win 15:58:38–39 约 50 行/秒） | `Server.cpp:1928`（工作区已改 `LOG_VERBOSE`）；旧版为 `LOG_INFO` | 已止血 | Phase 3 日志规范 + arch-lint 规则 |
| P1-2 | 跨屏被全屏/最大化硬门闸 + probe 坐标混用 CG/NS | `Server.cpp:921-927` 现读 `SwitchBlockFullscreen`（默认 true）/`SwitchBlockMaximized`（默认 false）；`ForegroundWindowSwitchProbe_Mac.mm:38-49` 已用 `cgTopYToCocoaOriginY`；`Server.cpp:2013+` blocked 日志已降 VERBOSE 且 detail 变化才打 | 已止血（仍直读 Settings + 二次判定） | Phase 3 策略注入 + `SwitchDecision` |
| P1-3 | 每帧重复 probe | `Server.cpp:856-870` 150ms 缓存 | 已止血 | Phase 3 移入 probe 适配器/事件驱动 |
| P1-4 | grab 守卫吞对端新复制 | `ClipboardOrchestratorGrab.cpp:28-41` 收窄为 2s 回声窗（`fileOfferSentTo == grabber && sentAt < 2s`）；`Client.cpp:795` 增加 `fileClipboardPromiseActive()` 延迟上报；`OSXComputer.mm:950` 补 override | 已止血（时间窗仍是启发式） | Phase 1 剪贴板所有权状态机（按来源而非时间） |
| P1-5 | `clipboard 0 has files but path read failed` 未生成 offer（16:09:27 Mac） | `ClipboardOrchestratorContentChanged.cpp:66-74` 现改为 `scheduleSyncWhenMouseIdle()` + return true（延迟渲染重试启发式） | 已止血（启发式） | Phase 1 显式 `NeedsPathResolution` 状态 + 延迟渲染路径解析 |
| P1-6 | Win outbound ini/TLS 路径分叉 | `SymmetricMeshUseCase.cpp:30-37`（Win 用 `$HOME/mesh-outbound-client.ini`）；`fix-pro-desktop-mode.ps1:69-71` 仍清理 LOCALAPPDATA 旧路径；`mesh-client-once-log.ps1:3` 硬编码 `C:/Users/nhg/...` | 部分统一 | Phase 2B 随单进程收敛整体删除 |
| P1-7 | `releaseKeptStaging` 保活已完成的暂存文件 | `FileClipboard.cpp:417-428`、`ServerClipboardHost.cpp:185-195` | 已修 | 保留并补单测 |
| P2-1 | 版本串不随 commit 刷新、`logs.sh` 取错 Win 路径、`mesh-d01-evidence.sh` 时间窗 awk 字段、`resolve-win-host.sh` 探测 | 工具链 | 未修 | Phase 4 |
| P2-2 | 仓库卫生：`translations/*.ts` 大量改动混在工作区、`*.dmg` 未忽略、`.workbuddy-ai/` 未忽略 | `git status` | 未处理 | Phase 0 |

### 2.2 架构性根因

**R-A 同步端口契约（阻塞式端口）**
- `IClipboardFilePort.h:22`：`using FilePromiseFetch = std::function<std::vector<std::string>(int itemIndex)>;`——拉取是同步函数，调用方只能阻塞等待。
- `ClipboardOrchestratorFileClipboard.cpp:128-172`：为等传输完成，Orchestrator 自己 `wait_for` + `pumpOnce`（重入事件循环）。这是「端口契约逼出来的」反模式，不是实现失误。
- 后果：tap 线程/主线程被拖住 → 系统禁用 tap；把阻塞挪到后台线程又破坏线程亲和（P0-1）。**任何在调用点做的异步包装都是假异步**，必须改端口签名。

**R-B 对称双 core、无单一输入所有者**
- 每机同时跑 `deskflow-core server` 与本机出站 client（`mesh-outbound-client.ini`）。对端注入到本机的事件经本机 client core 写 OS，再被本机 server 的 event tap 读回，被识别为「injected」；两个 core 只能靠 IPC 原子 `ipcMeshOutboundPeerConnectedForArbitration()` + 一套时间/位移启发式（`kMeshBorderSwitchGraceMs=400`、`kReclaimPrimaryAfterSwitchMs=600`、`kReclaimPrimaryMinMotion=12`、`nudgeCursorOffJumpZone`、`avoidJumpZone` 特判、`shouldReclaimPrimaryFromMeshPointer`）来仲裁。
- 后果：补丁栈越叠越厚；调任一阈值都会在另一侧产生回归（近期「修了又坏」的主因）；`onMouseMovePrimary/Secondary`、`onKey*`、`onMouse*` 长 if 链，状态机不可单测。
- 目标：一个进程一个输入所有者（O-25）；本地物理输入与远端输入是同一状态机上的两类事件，不再有「本机注入回流」。

**R-C 策略与配置未注入，Server 直读基础设施**
- `Server.cpp:945`：`static const SwitchConditionRegistry kSwitchConditions;`——注册表硬编码、无法按配置/会话构建、无法在 Server 测试中替换。
- `Server.cpp:921-927`：`Settings::value(...)` 在每次越界判定里直读 QSettings；`Server.cpp:2013+` blocked 日志分支又直接 `CornerSwitchCondition{}.preventsSwitch(cornerCtx)` 二次判定，与 `isSwitchOkay` 逻辑重复（两份真相）。
- `SwitchCondition.h:23-28`：开关位塞进 `SwitchEvaluationContext`，条件类再判断 `!ctx.preventSwitchWhen...`——开关语义渗进每个条件。
- 后果：策略模式形似而神不似（注册表是装饰）；配置变更需重启/难测；日志与判定可能不一致。

**R-D 端口契约不完整 + 静默默认 + 肥宿主**
- `IPlatformComputer.h:170`：`virtual bool fileClipboardPromiseActive() const { return false; }` 静默默认 → macOS 漏实现成死代码直到现场才暴露。同类问题：`PlatformClipboardModuleRegistry` 的 `isFallback()` 静默降级。
- `IClipboardHost.h` 57 个纯虚函数，一个「宿主」同时承担槽位存储、wire 发送、主屏接收、IPC、UI 通知、策略查询；Orchestrator 只迁了 grab/内容变更/peer 生命周期，primary receive/senders 仍经 host（`ARCH_STATUS.md` 标 `partial`）。
- `ClipboardOrchestratorGrab.cpp:28-41` 2s 回声窗、`ContentChanged.cpp:66-74` `scheduleSyncWhenMouseIdle`：用时间/延迟兜底正确性 → 必然偶发吞内容或延迟。
- `SwitchConditionRegistry` 只能 `preventsSwitch` 返回 bool，不返回原因，逼出 Server 的二次判定。

**R-E 没有发布闸门，修复不可验证**
- 没有自动化拦「tap timeout / blocked 刷屏 / 日志速率 / 剪贴板双向 / 同 SHA 部署」；每次靠人贴日志；修完就部署，回归靠用户发现。
- `mesh-d01-evidence.sh`、`pro-test.sh`、`arch-lint.sh` 存在但未串成关门条件；D01-1~7 长期 `verified 待签收`。

**R-F 工具链与仓库卫生**
- Win 脚本路径三套（`$HOME` / `%LOCALAPPDATA%` / 硬编码 `C:/Users/nhg`）；`mac-start` 重签风险；translations 与 dmg 混在工作区；`.workbuddy-ai/` 未忽略。工具链不一致会制造「部署的不是最新版」的假故障。

### 2.3 为什么「修了又坏」

```
同步端口契约 ──► 调用方自阻塞/自泵 ──► tap 超时/线程亲和破坏 ──► 异步包装 ──► 假异步挂起
双 core 无单一所有者 ──► 注入回流 ──► 需要识别+仲裁 ──► 阈值/grace/nudge ──► 调阈值 ──► 另一侧回归
策略未注入+肥宿主 ──► 逻辑重复/静默默认 ──► 漏实现与自抓 ──► 时间窗守卫 ──► 吞对端新复制
无发布闸门 ──► 回归不可见 ──► 上线后由用户发现
```

---

## 3. 目标架构（无中间态）

### 3.1 剪贴板（Clipboard 域）

1. **异步文件拉取端口**（替换 `FilePromiseFetch`）：
   ```cpp
   // deskflow/clipboard/IClipboardFilePort.h
   class IFilePromiseProvider {
   public:
     virtual ~IFilePromiseProvider() = default;
     // 必须在事件循环线程调用；完成回调保证在事件循环线程触发；可取消（cancel/析构不再回调）
     virtual void fetchAsync(int itemIndex, std::function<void(bool ok, std::vector<std::string> paths)> done) = 0;
   };
   virtual bool setFilePromise(const std::vector<std::string>& itemNames,
                               std::shared_ptr<IFilePromiseProvider> provider) = 0;
   ```
   - `ClipboardOrchestrator` 实现 provider：`fetchAsync` 只做「投递 `ServerFileFetchRequest` + 注册回调」，事件处理器在拉取完成/失败/超时时调用回调；**零 `wait_for`、零 `pumpOnce`、零 sleep 轮询**。
   - 平台适配器（OSX/Win）在 tap/hook 回调里只调用 `fetchAsync` 并立即返回；完成回调在事件循环线程里写剪贴板/`WM_RENDERFORMAT` 返回数据，OSX 写完 pasteboard 后投递合成 ⌘V（80ms settle 常量保留并注释为 OS 约束）。
   - 线程规则写进头文件注释 + 单测：用 fake provider 验证 tap 回调耗时 < 1ms、回调线程正确、取消后不回调。

2. **剪贴板所有权状态机**（替换 2s 回声窗）：
   - `ClipboardOwnership { ownerPeerId, seq, origin: LocalUserCopy | RemoteOfferInstall | RemoteGrab }`；客户端只在 `LocalUserCopy` 时上报 `ClipboardGrabbed`；`installPrimaryFilePromise` 成功即置 `RemoteOfferInstall`，该状态下的 grab 一律按状态拒绝，不依赖时间窗。
   - `fileClipboardPromiseActive` 不再靠平台虚函数默认值，改为 `IClipboardFilePort` 纯虚 `promiseActive()`（见 3.4）。

3. **按角色拆分 `IClipboardHost`**（删除 57 虚函数肥宿主）：
   - `IClipboardSlotStore`（槽位读写）、`IPrimaryTransferPort`（主屏接收/文件拉取回调）、`IPeerClipboardTransport`（wire 发送/请求）、`IClipboardPolicyView`（启用/大小上限/能力）、`IClipboardUiPort`（进度/失败通知）。
   - `ClipboardOrchestrator` 只依赖上述角色接口；primary receive 与 senders 全部迁入 Orchestrator（或 `FileTransferUseCase`），`ServerClipboardHost` 退化为薄适配器；`ARCH_STATUS.md` 中 `ClipboardOrchestrator` 由 `partial` → `as-built`。

4. **延迟渲染路径解析显式化**：`slot.pathResolution = Ready | NeedsResolution`；`NeedsResolution` 时在 offer 发送/粘贴请求时走 `renderDelayedClipboardFormats()`（Win）或等下一次 changeCount 回调（Mac），禁止 `scheduleSyncWhenMouseIdle` 这类定时重试。

### 3.2 输入所有权（Input 域）

1. **单一状态机 `InputOwnershipService`**（`deskflow/input/`，纯领域、无 Qt/无平台头）：
   - 输入事件：`LocalPointerMove/Button/Wheel/Key`、`RemotePointerMove/Button/Wheel/Key`、`PeerDisconnected`、`ExplicitSwitch(peer)`、`PanicKey`。
   - 输出命令：`InjectLocal`、`ForwardToRemote(peer)`、`Drop`、`SwitchActiveTo(peer)`、`SwitchActiveToLocal`。
   - 规则（无时间窗、无位移阈值）：本地物理输入永远拥有所有权并立即 reclaim；远端输入永不触发本机越界切屏；非 active 的远端输入丢弃；peer 断开所有权回本地；panic 强制回本地。
   - `Server.cpp` 的 `onMouseMovePrimary/Secondary/onMouseDown/Up/onKey*/onMouseWheel` 只做「采集事件 → 交给服务 → 执行命令」，禁止再出现 mesh 条件分支。
   - 单测：表驱动覆盖 D01-1~7 场景序列（含交叉态、20 次来回、断开重连）。

2. **Phase 2B 终局：O-25 单进程双角色**（`MESH_PRODUCT_SPEC.md` §5.2.2/§5.2.3 既有方向）：
   - 一台机器一个 core 进程，同时持有 `Server`（接受对端连接）与出站 `ClientSession`（连接对端 server），共享一个事件循环与一个 `InputOwnershipService`。
   - 远端输入在进程内直接注入并标记 `Origin::Remote`；本地 event tap 识别为注入后不产生本地业务事件（不再经第二个进程回流）。
   - **删除**：`meshOutboundPeer` IPC 原子（`ipcMeshOutboundPeerConnectedForArbitration`）、`SymmetricMeshUseCase` 启动第二个 core、`mesh-outbound-client.ini` 及其路径逻辑、Win outbound 启动/修复脚本、`--new-instance` 出站用法、`MeshInputOwnership` 中的 grace/reclaim 启发式、`nudgeCursorOffJumpZone`、`avoidJumpZone` 的 mesh 特判、`shouldReclaimPrimaryFromMeshPointer` 等。
   - 保留：`SwitchCondition` 体系、jump zone 几何（纯几何）、恐慌键、`HSTA`、`InputSwitchHint`。

### 3.3 策略与配置注入（SwitchPolicy）

- `SwitchPolicy` 值对象：`{ blockFullScreen, blockMaximized, cornerMask, cornerSize, lockedToComputer }`；由 `Settings` 适配器在**配置加载/变更边界**构建（仿 `applyLazyFileClipboardPolicy`），注入 `Server`（`ServerConfig`/provider 端口），`isSwitchOkay` 内**零** `Settings::value`。
- `SwitchConditionRegistry::fromPolicy(policy)` 每次按策略构建条件集合（条件构造函数接收自己的开关，不再把开关塞进 `SwitchEvaluationContext`）；`Server` 成员 `m_switchConditions`，可注入 fake 供单测。
- `SwitchDecision evaluate(ctx) -> { allowed, reason: None|Corner|FullScreen|Maximized|LockedToComputer|TwoTap|EdgeWait }`；`Server` 直接用 `decision.reason` 输出（VERBOSE、detail 变化才打），删除 `m_lastBorderBlockDetail` 的二次判定与字符串比较。
- GUI 设置项（全屏阻止越界、最大化阻止越界）注册默认值并持久化，可在设置界面修改；默认 `blockFullScreen=true`、`blockMaximized=false`（与 ShareMouse `CanSwitchCorners/CanSwitchMaximized` 选项语义一致）。

### 3.4 端口完整性（编译期/启动期报错，无静默默认）

- `IPlatformComputer::fileClipboardPromiseActive()` 改纯虚（或删除，由 `IClipboardFilePort::promiseActive()` 纯虚承担）；所有平台适配器必须实现。
- `PlatformClipboardModuleRegistry`：非 fallback 环境下工厂失败直接 `LOG_ERR` + 启动自检失败（不再静默 `isFallback()` 运行）；单测覆盖。
- `SafeClipboardFilePort` 保留 try/catch 防火墙，但记录 `LOG_ERR` 一次而非静默吞。
- `arch-lint.sh` 新增规则（全部 FAIL）：
  1. `ClipboardOrchestrator*` / `IClipboardFilePort.h` 中禁止 `wait_for`、`sleep_for`、`pumpOnce`、`condition_variable` 等待循环；
  2. `server/Server.cpp` 禁止 `Settings::value(`（配置必须经注入的 policy/provider）；
  3. 禁止 `static const .*Registry` 在 `Server.cpp`；
  4. 禁止 `dispatch_sync` 到 `dispatch_get_main_queue` 出现在 `OSXComputer.mm` 的 tap 回调函数体内；
  5. `LOG_INFO` 不得出现在 `onMouseMovePrimary` / `onMouseMoveSecondary` / `isSwitchOkay` / `onKeyDown` / `onKeyUp` / `onMouseWheel` 函数体内（`LOG_VERBOSE`/`LOG_DEBUG` 允许）；
  6. 禁止 `fileClipboardPromiseActive()` 带默认实现（`= 0`）。

### 3.5 仓库与工具

- `.gitignore`：`tools/research/sharemouse/*.dmg`、`.workbuddy-ai/`（若需保留本地记忆目录则忽略）。
- Win 脚本统一 `%USERPROFILE%\mesh-outbound-client.ini` 与 `%USERPROFILE%\tls`；`mesh-client-once-log.ps1` 去硬编码用户名；Phase 2B 后删除 outbound 专用脚本。
- `build-fingerprint.sh` / version 头：保证启动日志版本串含 commit SHA；`logs.sh` 取 Win 最新 `deskflow.log`；`mesh-d01-evidence.sh` 修时间窗解析。
- 部署脚本：`pro-deploy.sh` 构建后一次性 `codesign-dev`（不在每次启动重签）；文档记录 TCC 权限注意事项。

### 3.6 「中间态」判定与禁令

以下任一存在即视为中间态，阶段不得收口：
- `ARCH_STATUS.md` 任一能力为 `partial`；
- 同一能力两条生产路径并存（新旧端口、开关默认关闭的新实现、双 core 与单进程并存）；
- 正确性依赖时间窗/阈值/重试次数/sleep（除 OS 固有 settle，如 80ms ⌘V，且必须注释依据）；
- 端口存在静默默认实现（`= false`、空实现、fallback 静默）；
- 决策逻辑存在两份实现（如判定与日志原因各算一遍）。

---

## 4. 分阶段步骤

> 每阶段结束必须：`arch-lint.sh` exit 0、`pro-test.sh` 全绿、独立 commit（conventional commit）、更新 `ARCH_STATUS.md`、按 §5 对应闸门自测并贴证据。**不得跨阶段预留半成品开关。**

### Phase 0 — 止血收口与基线（目标：可发布、可验证；预计 2~3 commit）

| 步骤 | 内容 | 文件 |
|------|------|------|
| 0.1 | 修 P0-1：`beginFulfillPendingPasteForEventTap` 改回在主队列执行同步 fetch（tap 回调侧已异步派发，不再阻塞 tap 线程）；恢复文件粘贴可用。**禁止**在后台线程调用 `fetch`/`pumpOnce` | `OSXClipboardFileAdapter.mm`、`OSXComputer.mm` |
| 0.2 | 把工作区止血补丁按主题拆 3 个 commit 提交：①clipboard hotfix ②input/switch/log hotfix ③gui+win scripts hotfix。**排除** `translations/*.ts`、`tools/research/sharemouse/*.dmg`、`.workbuddy-ai/`；补 `.gitignore` | 工作区 |
| 0.3 | `SwitchBlockFullscreen/Maximized` 两个键在 Settings 注册默认值并在设置界面可见；确认 `Options`/GUI 读写一致 | `Settings.cpp/.h`、设置 UI |
| 0.4 | 工具链：`logs.sh` Win 路径、`mesh-d01-evidence.sh` 时间窗、`resolve-win-host.sh`、`mesh-client-once-log.ps1` 硬编码、版本串刷新 | `tools/ai/*` |
| 0.5 | 双机部署同 SHA，跑 §5 G2/G3/G4/G5 基线取证，记录哪些通过/哪些失败（作为 Phase 1 输入） | 证据归档 |

**验收**：文件粘贴 Win→Mac、Mac→Win 成功且 `quartz event tap was disabled by timeout` = 0；非全屏/非最大化时 `border cross … blocked` = 0（VERBOSE）；空闲 INFO 速率 ≤ 5 行/秒；双机同 SHA；`git status` 干净。

### Phase 1 — 剪贴板：异步端口 + 所有权状态机 + host 瘦身（预计 4~5 commit）

| 步骤 | 内容 | 删除 |
|------|------|------|
| 1.1 | 引入 `IFilePromiseProvider` 异步端口（3.1.1）；Orchestrator 实现回调式拉取；OSX/Win 适配器改 `fetchAsync`；删 `FilePromiseFetch` 同步类型与所有等待循环 | `ClipboardOrchestratorFileClipboard.cpp` 的 `wait_for/pumpOnce`；`kInactivityTimeout` 等待循环；`beginFulfill` 的 GCD 包装 |
| 1.2 | `ClipboardOwnership` 状态机（3.1.2）：Client 仅 `LocalUserCopy` 上报 grab；offer 安装置 `RemoteOfferInstall`；删除 2s 回声窗与 `fileOfferSentAt/AtSet` 字段 | `ClipboardOrchestratorGrab.cpp:28-41`；`ServerClipboardSlotStore` 时间戳字段；`IClipboardHost.h` 对应引用 |
| 1.3 | 按角色拆 `IClipboardHost`（3.1.3）；primary receive / senders 迁入 Orchestrator；`ServerClipboardHost` 变薄适配器；`ARCH_STATUS` 去 `partial` | 旧 `IClipboardHost.h` 57 虚函数接口；`NullClipboardHost` 同步瘦身 |
| 1.4 | 延迟渲染路径解析显式化（3.1.4）；删 `scheduleSyncWhenMouseIdle` 重试；Win `CF_HDROP` 延迟渲染回归测试（Excel/Outlook 或测试程序） | `scheduleSyncWhenMouseIdle` 调用点、`fileOfferSentAt` 残留 |
| 1.5 | 单测：`AsyncFilePromiseTests`（回调线程、取消、超时、tap 零阻塞）、`ClipboardOwnershipTests`（echo、对端新复制、空剪贴板、promise active） | — |

**验收**：§5 G5 全部通过；tap timeout=0；`ClipboardOrchestrator*` 无等待/泵调用（arch-lint 规则 1）；无 `partial`。

### Phase 2 — 输入所有权：单一状态机 → 单进程双角色（预计 3~4 commit）

| 步骤 | 内容 | 删除 |
|------|------|------|
| 2.1 | `InputOwnershipService` 纯领域状态机（3.2.1）+ 表驱动单测（D01-1~7 序列）；`Server` 鼠键滚轮 handler 全部改为「采集 → 服务 → 执行」 | `MeshInputOwnership` 中的 grace/reclaim 阈值函数、`shouldReclaimPrimaryFromMeshPointer`、`nudgeCursorOffJumpZone`、`avoidJumpZone` mesh 特判 |
| 2.2 | 接入真实事件流（仍双 core 传输时，服务输出命令由 Server 执行；IPC 原子只作为「本机是否有出站会话」的事实输入，不参与规则）；删 `Server.cpp` mesh 分支与 `m_meshSuppressedKeyButtons` 等补丁状态 | `mesh D-01b` 相关日志分支与成员 |
| 2.3 | **O-25 单进程双角色**：`deskflow-core` 单进程同时运行 `Server` 与出站 `ClientSession`（同一事件循环、同一 `InputOwnershipService`）；远端注入标记 `Origin::Remote` 且不回流入本地业务事件；GUI 每机只启动一个 core | `SymmetricMeshUseCase` 双进程启动、`mesh-outbound-client.ini`、`meshOutboundPeer` IPC、Win outbound 脚本、`--new-instance` 用法 |
| 2.4 | 更新 `MESH_PRODUCT_SPEC`/`ARCH_STATUS`/`MESH_DEVELOPMENT_TRACKER`（D01 项由 `done` 转 `verified` 需真机证据） | 旧文档中「双 core 长期方案」表述 |

**验收**：§5 G3（D01-1~7 原始日志窗）、G4、G7；`Server.cpp` 无 `Settings::value`（规则 2）；`arch-lint` 0；单测覆盖交叉态/20 次/断连。

> **闸门**：2.3 改动面大，进入前先产出 ≤80 行评估（`docs/architecture/O25_SINGLE_PROCESS_ASSESSMENT.md`：触点文件、事件循环合并方式、风险、回滚）；若 `pro-test` 与双机验收可全绿则直接完成，否则停在 2.2 交付并报评估。

### Phase 3 — 策略注入与端口完整性（预计 3 commit）

| 步骤 | 内容 | 删除 |
|------|------|------|
| 3.1 | `SwitchPolicy` 值对象 + 配置边界构建 + 注入 `Server`；`SwitchConditionRegistry::fromPolicy`；`SwitchDecision{allowed, reason}`；条件构造函数收编开关 | `Server.cpp` 内 `Settings::value`、`static const` 注册表、blocked detail 二次判定、`m_lastBorderBlockDetail`、`SwitchEvaluationContext` 开关位 |
| 3.2 | 端口纯虚化与启动自检（3.4）；`PlatformClipboardModuleRegistry` 失败报错；`SafeClipboardFilePort` 记录错误 | `IPlatformComputer::fileClipboardPromiseActive()` 默认实现；静默 fallback |
| 3.3 | `arch-lint.sh` 新增 6 条规则并全绿；`pro-test.sh` 纳入新单测（`SwitchPolicyTests`、`PlatformPortContractTests`） | — |

**验收**：§5 G6；arch-lint 规则 1–6 全绿；`isSwitchOkay` 单测可注入 fake registry 验证 fullscreen/maximized/corner/lock 四类 reason。

### Phase 4 — 冗余清理、文档与产品级验收（预计 2 commit）

| 步骤 | 内容 | 删除 |
|------|------|------|
| 4.1 | 清理：`m_cellSubtitles` 仅 ToolTip（DisplayRole 已改）；`clipboardPreparing` 残留统一（`clipboardPreparingCancelled` IPC 保留则注释用途，否则删）；`IClipboardImageSync.h` 别名去留（要么删除并统一 `INonFileClipboardSync`，要么标 as-built）；`IClipboardHost.h` 重复 `<chrono>` include；`tools/ai/windows/*.ps1` 旧路径清理；`tools/research` dmg 移出版本库 | 全部死代码/重复/旧脚本 |
| 4.2 | 文档：`ARCH_STATUS.md` 全量刷新（无 `partial`）、`PRO_TARGET_ARCHITECTURE.md` 同步、`CURSOR_HANDOVER_ARCH_FIX.md` 标 superseded、`MESH_DEVELOPMENT_TRACKER.md` 更新、`AI_HANDOVER.md` 部署/验收命令 | 过期 WP 表述 |
| 4.3 | 跑完整 §5 发布闸门（G1–G8），产出证据目录 `docs/dev/evidence/2026-12-22/`（或仓库外归档，索引入库） | — |

**验收**：§5 全部通过；`ARCH_STATUS.md` 无 `partial`/`dead`；`git status` 干净。

---

## 5. 产品级功能验收（发布闸门）

> 全部为**阻断项**；任一失败不得发布。证据为原始日志时间窗 + 命令输出，不接受口头描述。

| 闸门 | 项目 | 通过标准 |
|------|------|----------|
| G1 | 构建与静态检查 | `tools/ai/arch-lint.sh` exit 0（含新规则）；`tools/ai/pro-test.sh` 全绿；新增单测通过 |
| G2 | 同版本部署 | `pro-deploy.sh` + `win-deploy.sh` 同一 commit；Mac/Win 启动日志版本串含同一 SHA；`logs.sh` 能取到两端最新日志 |
| G3 | 跨屏 D01-1~7 | D01-1 单次越界仅 1 次 `switch A→B`，5s 内无反向 switch/reclaim；D01-2 对端注入真实生效（移动/点击/键盘）；D01-3 反向同；D01-4 连续 20 次来回无回跳；D01-5 无双边 `grabbed clipboard … from` 自机自抓；D01-6 交叉态规则（Win active==primary 时注入推过边界不得 `switch DESKTOP→NhgMacBook`；Mac 侧见 `reclaiming primary from injected`）；D01-7 双机空闲 5 分钟无异常重连 |
| G4 | 日志健康 | 全流程 `quartz event tap was disabled by timeout` = 0；非全屏/非最大化 `border cross … blocked` = 0；空闲/正常移动 INFO ≤ 5 行/秒且无单秒 > 20 行；`LOG_INFO` 不在每事件路径 |
| G5 | 剪贴板 | 文本双向（中文/emoji）；图像双向（截图）；文件双向：Mac→Win 单/多文件、Win→Mac 单/多文件、Win 延迟渲染源（Excel/Outlook 或测试程序）→ Mac 粘贴、Mac Finder→Win 资源管理器粘贴；≥50MB 文件粘贴期间 tap 不超时、UI 可响应、进度正常；复制后立即切屏再粘贴成功；对端新复制不被吞；空剪贴板不覆盖对端；无 `clipboard 0 has files but path read failed` 未生成 offer |
| G6 | 越界开关与策略 | 默认（block fullscreen=true / maximized=false）：全屏 app 前不可越界；普通 zoom/最大化窗口可越界；普通大窗口可越界；关闭 fullscreen 开关后可越界；四角开关、锁定电脑、恐慌键生效；设置持久化且 GUI 可见；`isSwitchOkay` 单测 reason 正确 |
| G7 | 稳定性 | 30 分钟混合操作（跨屏/复制/粘贴/全屏切换/断开重连）无崩溃、无卡死、无自抓、无振荡；断开一端后另一端输入正常且可重连；内存/句柄无持续增长 |
| G8 | 仓库卫生 | `git status` 干净；无 `translations/*.ts` 混入本次整改；无 `*.dmg`、无 `.workbuddy-ai/`；`ARCH_STATUS.md` 无 `partial`；旧路径/旧脚本/死代码已删 |

**证据命令（示例）**：
```bash
tools/ai/arch-lint.sh
tools/ai/pro-test.sh
tools/ai/pro-deploy.sh && tools/ai/win-deploy.sh
tools/ai/mesh-d01-evidence.sh --since "<本地时间窗>"
tools/ai/logs.sh mac | grep -c "event tap was disabled by timeout"
tools/ai/logs.sh win | grep -E "border cross|switch |reclaiming|grabbed clipboard"
```

---

## 6. 顺序与风险

- **顺序不可颠倒**：Phase 0 先让文件粘贴恢复可用并提交基线；Phase 1 解决阻塞与吞内容；Phase 2 解决补丁栈根源；Phase 3 把策略模式做实；Phase 4 清理与验收。Phase 3 的策略注入可在 Phase 1/2 并行做，但不得在 Phase 0 前动 `Server.cpp` 大结构。
- **最大风险**：Phase 2.3 单进程双角色。缓解：2.1/2.2 先把规则收敛为可单测状态机；2.3 独立 commit 可回滚；进入前交评估；`pro-test` + G3 全绿才合入。
- **回滚**：每阶段独立 commit；Phase 2.3 保留前一 commit 为 `main` 可回退点；不做数据迁移（配置仅新增键）。
- **禁止的「捷径」**：调 `kMeshBorderSwitchGraceMs`/`kReclaim*`/`kOfferEchoIgnoreWindow`/tolerance；加 `sleep`/`pumpOnce`/重试；在 Server 加 mesh if 分支；把新实现藏在默认关闭的开关后；改 `translations/*.ts` 掩盖；跳过 `arch-lint`/`pro-test` 直接部署。

---

## 7. 文档维护

- 本文件为整改总纲；Phase 完成在 `ARCH_STATUS.md` §5 变更日志追加一行并链到本文件。
- `docs/design/README.md` 文档地图已登记本文件与 Cursor 提示词文件。
- 真机签收仍以 `MESH_DEVELOPMENT_TRACKER.md` 为准（D01-* 由 `done` 转 `verified` 需 §5 G3 证据）。
