# Cursor 执行提示词 — Deskflow-Pro 架构整改（2026-12-22）

> 直接整段复制给 Cursor（新会话）。配套总纲：`docs/architecture/ARCH_RECTIFY_2026-12-22.md`。

---

你是 Deskflow-Pro（C++17 / Qt6，macOS + Windows）的工程师。本次任务不是修单个 bug，而是按既定方向做**架构整改**：让代码真正满足 DDD（四限界上下文 + 六边形端口）与策略模式，**去掉无用冗余，不允许中间态**，最后通过产品级功能验收。

## 0. 必读（动手前全部读完）

1. `AGENTS.md`、`.cursor/skills/deskflow-pro-development/SKILL.md`（强制遵守，不得绕过）
2. `docs/architecture/ARCH_RECTIFY_2026-12-22.md`（**本次总纲**：问题分析、目标架构、Phase 0–4、验收闸门）
3. `docs/architecture/ARCH_STATUS.md`（as-built 账本）、`docs/architecture/PRO_TARGET_ARCHITECTURE.md`（to-be）
4. `docs/design/USER_GOALS.md`（产品真源）、`docs/design/MESH_PRODUCT_SPEC.md` §5.2.2/§5.2.3（O-25 单进程收敛方向）
5. `docs/design/MESH_DEVELOPMENT_TRACKER.md`（D01-1~7 定义）、`docs/dev/AI_HANDOVER.md`（部署/日志命令）

## 1. 当前基线（先核对，不要假设）

- HEAD：`5feac89`。工作区有 43 个未提交文件（上一轮止血补丁），其中 `translations/*.ts`、`tools/research/sharemouse/*.dmg`、`.workbuddy-ai/` **不要提交**。
- 止血补丁里有一个**必须最先修的新缺陷（P0-1）**：
  - `src/lib/platform/OSXClipboardFileAdapter.mm` 的 `beginFulfillPendingPasteForEventTap` 把同步 `fetch(i)` 放到了 `dispatch_get_global_queue` 后台线程；
  - 而 `ClipboardOrchestrator::installPrimaryFilePromise` 的 fetch lambda（`ClipboardOrchestratorFileClipboard.cpp`）在等待时调用 `m_host.platformEventPump()->pumpOnce(20)`，`QtPlatformEventPump::pumpOnce` 会新建 `QEventLoop` 并 `processEvents`；
  - 后台线程泵 Qt 事件循环既不能驱动主线程传输，又违反 Qt 线程亲和 → 文件粘贴会挂起直到 `kInactivityTimeoutSeconds` 超时。
  - **Phase 0 第一件事**：把 `beginFulfillPendingPasteForEventTap` 改回在**主队列**执行原有同步 fetch（tap 回调侧保持异步派发、立即返回，不阻塞 tap 线程），先恢复文件粘贴可用。**禁止**在后台线程调用 `fetch`/`pumpOnce`。

## 2. 总目标与硬约束

目标架构四条硬标准（详见总纲 §3）：
1. **端口契约不阻塞**：`IClipboardFilePort` 的 `FilePromiseFetch` 同步函数改为异步 provider（`fetchAsync(itemIndex, done)`）；`ClipboardOrchestrator*` 中不得出现 `wait_for` / `sleep_for` / `pumpOnce` / 等待循环。
2. **输入所有权只有一个决策者**：新增 `InputOwnershipService` 纯领域状态机，`Server.cpp` 的鼠键滚轮 handler 只做「采集 → 交给服务 → 执行命令」；最终做 O-25 **单进程双角色**，删除每机双 core 及 D-01/D-01b 整栈启发式补丁。
3. **策略与配置注入**：`SwitchConditionRegistry` 按 `SwitchPolicy` 值对象构建并注入 `Server`；`Server.cpp` 内零 `Settings::value`、零 `static const` 注册表；`SwitchDecision{allowed, reason}` 单次判定，删除 blocked 日志的二次判定。
4. **端口无静默默认**：`fileClipboardPromiseActive()` 等改纯虚；`PlatformClipboardModuleRegistry` 非 fallback 环境工厂失败要报错；`SafeClipboardFilePort` 记录错误不静默。

**「不要中间态」判定（阶段收口必须满足）**：
- `ARCH_STATUS.md` 无 `partial`；同一能力只有一条生产路径；禁止默认关闭的新开关保留旧路径；正确性不得依赖时间窗/阈值/重试次数/sleep（OS 固有 settle 如 80ms ⌘V 可保留但必须注释依据）；同一决策不得有两份实现。

**禁令**：
- 不得调阈值（`kMeshBorderSwitchGraceMs`、`kReclaimPrimaryAfterSwitchMs`、`kReclaimPrimaryMinMotion`、`kOfferEchoIgnoreWindow`、probe tolerance 等）或加 sleep/重试来绕过问题；
- 不得在 `Server.cpp` 新增 mesh 条件分支；
- 不得修改 `translations/*.ts`；不得提交 `*.dmg`、`.workbuddy-ai/`；
- 不得 `git commit --amend`、不得 force push；每阶段独立 commit（conventional commit）；
- 不得声称未验证项完成；D01-* 必须贴原始日志时间窗。

## 3. 按 Phase 执行（每阶段：改动 → 删除 → 自测 → commit → 更新 ARCH_STATUS）

### Phase 0 — 止血收口与基线（2–3 commits）
1. 修 P0-1（见 §1），验证 Mac 文件粘贴恢复。
2. 拆 3 个 commit 提交工作区止血补丁：① clipboard hotfix ② input/switch/log hotfix ③ gui+win scripts hotfix；补 `.gitignore`（`*.dmg` 研究文件、`.workbuddy-ai/`）；`translations/*.ts` 保持工作区外/丢弃（用 `git checkout -- translations` 前先确认无用户手改）。
3. `Settings::Server::SwitchBlockFullscreen`（默认 true）/`SwitchBlockMaximized`（默认 false）在 `Settings.cpp` 注册默认值并在设置界面可见可改。
4. 工具链修复：`logs.sh` Win 最新 `deskflow.log` 路径；`mesh-d01-evidence.sh` 时间窗解析；`resolve-win-host.sh`；`mesh-client-once-log.ps1` 去硬编码 `C:/Users/nhg`；版本串随 commit SHA 刷新（`build-fingerprint.sh`/version 头）。
5. 双机同 SHA 部署，跑总纲 §5 的 G2/G3/G4/G5 基线取证，把失败项记入交付报告。
- 验收：文件粘贴双向成功且 tap timeout=0；非全屏/非最大化 `border cross … blocked`=0；空闲 INFO ≤5 行/秒；`git status` 干净（忽略项除外）。

### Phase 1 — 剪贴板：异步端口 + 所有权状态机 + host 瘦身（4–5 commits）
1. 引入 `IFilePromiseProvider`（`fetchAsync(int itemIndex, std::function<void(bool, std::vector<std::string>)> done)`，事件循环线程调用、完成回调保证在事件循环线程、可取消），`IClipboardFilePort::setFilePromise(itemNames, shared_ptr<IFilePromiseProvider>)`；`ClipboardOrchestrator` 实现 provider（投递 `ServerFileFetchRequest` + 回调，事件处理器在完成/失败/超时时回调）；OSX/Win 适配器改 `fetchAsync`，tap/hook 回调零阻塞；删除 `FilePromiseFetch` 同步类型与所有等待循环。保留 80ms 合成 ⌘V 并注释为 OS settle。
2. `ClipboardOwnership{owner, seq, origin: LocalUserCopy|RemoteOfferInstall|RemoteGrab}`：Client 仅 `LocalUserCopy` 上报 `ClipboardGrabbed`；`installPrimaryFilePromise` 成功置 `RemoteOfferInstall`；**删除** `ClipboardOrchestratorGrab.cpp` 的 2s 回声窗与 `fileOfferSentAt/fileOfferSentAtSet` 字段；`promiseActive()` 由 `IClipboardFilePort` 纯虚承担，删除 `IPlatformComputer::fileClipboardPromiseActive()` 默认实现（平台必须 override 或改由端口查询）。
3. 按角色拆 `IClipboardHost`（57 虚函数）：`IClipboardSlotStore`、`IPrimaryTransferPort`、`IPeerClipboardTransport`、`IClipboardPolicyView`、`IClipboardUiPort`；primary receive 与 senders 全部迁入 `ClipboardOrchestrator`（或 `FileTransferUseCase`）；`ServerClipboardHost` 退化为薄适配器；`NullClipboardHost` 同步瘦身；`ARCH_STATUS.md` 中 `ClipboardOrchestrator` 由 `partial` → `as-built`。
4. 延迟渲染路径解析显式化：`slot.pathResolution = Ready | NeedsResolution`；`NeedsResolution` 时在 offer 发送/粘贴请求走 `renderDelayedClipboardFormats()`（Win）或下一次 changeCount 回调（Mac）；**删除** `scheduleSyncWhenMouseIdle` 调用点与 `ClipboardOrchestratorContentChanged.cpp` 的启发式重试。
5. 单测：`AsyncFilePromiseTests`（tap 回调耗时 <1ms、回调线程、取消后不回调、超时）、`ClipboardOwnershipTests`（echo 拒绝、对端新复制不被吞、空剪贴板不覆盖、promise active 不上报 grab）。
- 验收：G5 全通过；tap timeout=0；`ClipboardOrchestrator*` 无等待/泵调用；无 `partial`。

### Phase 2 — 输入所有权：单一状态机 → 单进程双角色（3–4 commits）
1. 新增 `InputOwnershipService`（`src/lib/deskflow/input/`，纯领域、无 Qt/平台头）：事件 `LocalPointerMove/Button/Wheel/Key`、`RemotePointerMove/Button/Wheel/Key`、`PeerDisconnected`、`ExplicitSwitch(peer)`、`PanicKey`；命令 `InjectLocal`、`ForwardToRemote(peer)`、`Drop`、`SwitchActiveTo(peer)`、`SwitchActiveToLocal`；规则：本地物理输入永远拥有所有权并立即 reclaim；远端输入永不触发本机越界切屏；非 active 远端输入丢弃；peer 断开所有权回本地；panic 强制回本地；**无时间窗、无位移阈值**。表驱动单测覆盖 D01-1~7 场景序列（含交叉态、20 次来回、断连重连）。
2. `Server.cpp` 的 `onMouseMovePrimary/onMouseMoveSecondary/onMouseDown/onMouseUp/onKeyDown/onKeyUp/onKeyRepeat/onMouseWheel` 改为薄事件适配器；删除 `MeshInputOwnership` 中 grace/reclaim 阈值函数、`shouldReclaimPrimaryFromMeshPointer`、`nudgeCursorOffJumpZone`、`avoidJumpZone` mesh 特判、`m_meshSuppressedKeyButtons` 等补丁状态及对应 `mesh D-01b` 日志分支。
3. **O-25 单进程双角色**：一台机器一个 core 进程同时运行 `Server` 与出站 `ClientSession`（同一事件循环、同一 `InputOwnershipService`）；远端输入进程内注入并标记 `Origin::Remote`，本地 event tap 识别为注入后不产生本地业务事件；GUI（`SymmetricMeshUseCase`）每机只启动一个 core。删除：`mesh-outbound-client.ini` 及路径逻辑、`meshOutboundPeer` IPC 原子（`ipcMeshOutboundPeerConnectedForArbitration`）、Win outbound 启动/修复脚本、`--new-instance` 出站用法。
4. 更新 `MESH_PRODUCT_SPEC`/`ARCH_STATUS`/`MESH_DEVELOPMENT_TRACKER`。
- **闸门**：进入 2.3 前先写 ≤80 行评估 `docs/architecture/O25_SINGLE_PROCESS_ASSESSMENT.md`（触点文件、事件循环合并方式、风险、回滚）。若 `pro-test` 与双机验收可全绿则直接完成；否则停在 2.2 交付并报评估。
- 验收：G3（D01-1~7 原始日志窗）、G4、G7；`Server.cpp` 无 `Settings::value`；arch-lint 0。

### Phase 3 — 策略注入与端口完整性（3 commits）
1. `SwitchPolicy{blockFullScreen, blockMaximized, cornerMask, cornerSize, lockedToComputer}` 值对象，在配置加载/变更边界由 Settings 适配器构建并注入 `Server`；`SwitchConditionRegistry::fromPolicy(policy)`；条件构造函数接收各自开关（不再把开关塞进 `SwitchEvaluationContext`）；`SwitchDecision evaluate(ctx) -> {allowed, reason}`，`Server` 直接用 `reason` 输出 VERBOSE（detail 变化才打）；删除 `isSwitchOkay` 内 `Settings::value`、`static const` 注册表、blocked 日志二次判定、`m_lastBorderBlockDetail`。
2. 端口纯虚化与启动自检：`PlatformClipboardModuleRegistry` 非 fallback 失败 `LOG_ERR` + 启动自检失败；`SafeClipboardFilePort` 记录 `LOG_ERR`；删除静默默认。
3. `tools/ai/arch-lint.sh` 新增 6 条 FAIL 规则：①`ClipboardOrchestrator*`/`IClipboardFilePort.h` 禁 `wait_for|sleep_for|pumpOnce|condition_variable` ②`server/Server.cpp` 禁 `Settings::value(` ③禁 `static const .*Registry` 在 `Server.cpp` ④禁 `dispatch_sync` 到主队列出现在 `OSXComputer.mm` tap 回调 ⑤禁 `LOG_INFO` 出现在 `onMouseMovePrimary|onMouseMoveSecondary|isSwitchOkay|onKeyDown|onKeyUp|onMouseWheel` ⑥禁 `fileClipboardPromiseActive()` 带默认实现。`pro-test.sh` 纳入 `SwitchPolicyTests`、`PlatformPortContractTests`。
- 验收：G6；arch-lint 全绿；`isSwitchOkay` 可注入 fake registry 验证四类 reason。

### Phase 4 — 冗余清理、文档与产品验收（2 commits）
1. 清理：`m_cellSubtitles` 仅 ToolTip；`clipboardPreparingCancelled` 保留则注释用途否则删；`IClipboardImageSync.h` 别名删除并统一 `INonFileClipboardSync`；`IClipboardHost.h` 重复 `<chrono>`；`tools/ai/windows/*.ps1` 旧 LOCALAPPDATA 路径清理；`*.dmg` 移出版本库。
2. 文档：`ARCH_STATUS.md` 全量刷新（无 `partial`/`dead`）、`PRO_TARGET_ARCHITECTURE.md` 同步、`docs/dev/CURSOR_HANDOVER_ARCH_FIX.md` 标 superseded、`MESH_DEVELOPMENT_TRACKER.md`、`AI_HANDOVER.md`。
3. 跑完整总纲 §5 G1–G8，证据归档。

## 4. 每阶段交付格式（汇报给我时逐项给出）

```
Phase X — commit <sha>（可多个）
改动：<文件:要点>
删除：<符号/文件/脚本>
验证：arch-lint exit ? / pro-test ?/? 通过 / 新增单测名
真机证据：<命令 + 原始日志时间窗 + 关键行>（D01-* 逐项；无证据写「未验证」）
残留与风险：<无则写「无」；有则给原因与下一步>
```

## 5. 开始方式

先读 §0 文档，然后输出：
1. 你对 §1 P0-1 的判断与 Phase 0 具体改动清单（文件:行）；
2. 工作区止血补丁的拆分 commit 计划（哪些文件进哪个 commit，哪些排除）；
3. 确认「不要中间态」判定与禁令无异议后，直接开始 Phase 0，不要停下来等确认；Phase 2.3 前按闸门交评估。
