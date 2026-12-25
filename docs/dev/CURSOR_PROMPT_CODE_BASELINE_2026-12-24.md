任务：以当前 HEAD `1bf924c` 为基线，按 `docs/architecture/ARCH_STATUS.md` §6 的客观代码债 C-1..C-8 逐项收口。本轮**只依据可静态核验的代码事实**，不假设、不引用任何未经用户确认的使用症状；特别地，日志中的 `mesh D-01b: drop injected` 是 `MeshInputOwnership.cpp:67-81` 对 `!localPhysical` 注入回流的刻意防回流丢弃，**不是 bug，不得设为「归零」目标**。不要调阈值、加 sleep、加重试规避；不得引入默认关闭的新开关保留旧路径；禁止中间态。

【先读真源，再动手】
- `docs/architecture/ARCH_RECTIFY_2026-12-22.md`（四条硬标准 / Phase 0–4 / G1–G8）
- `docs/architecture/ARCH_STATUS.md` §6（C-1..C-8 清单，本轮验收基准）
- `docs/architecture/ARCH_REVIEW_2026-12-24.md` §6（Phase 1 已落地项与剩余客观代码债）
- `docs/architecture/PRO_TARGET_ARCHITECTURE.md` §3.4.1（三路隔离硬约束 + 实现边界）
- `.cursor/skills/deskflow-pro-development/SKILL.md`、`.cursor/skills/deskflow-pro-tech-guard/SKILL.md`

【开工前先确认工作区】
`git status` 有 `translations/deskflow_*.ts` 未提交改动；先报告其归属与去留（由用户决定），**一律不混入本轮提交**；两份未跟踪提示词 `CURSOR_PROMPT_FINISH_AND_FIX_2026-12-24.md` / `CURSOR_PROMPT_PHASE2_INPUT_OWNERSHIP_2026-12-24.md` 与文档重梳改动单独提交，不与代码 commit 混在一起。不要提交 `*.dmg`、`.workbuddy-ai/`，不要覆盖 `/Applications/Deskflow-TIS.app`。

---

## P0 — 修复「异步端口名不副实」与生命周期风险（C-2）

事实：
- `src/lib/deskflow/clipboard/IClipboardFilePort.h:24-29` 契约是 `setFilePromise(names, std::shared_ptr<IFilePromiseProvider>)`，provider 为 `fetchAsync(itemIndex, done)`。
- `src/lib/deskflow/clipboard/FilePromiseSyncFetchAdapter.cpp:79-86`：当前 `dispatchClipboardDeferredFileFetch` 用 `std::thread([...]).detach()` 执行 `syncFetch(itemIndex)`，线程无 join/取消，回调 `queue->addEvent(...)` 时 `queue`/`target` 可能已失效。
- `src/lib/client/ServerProxy1_9.cpp:138-141`：provider lambda 捕获 `[this, id, seq]` 调用 `fetchFilePathsFor`；`:316-441` 的 `fetchFilePathsFor` 读 `m_hasOffer`/`m_offerId`/`m_offerSeq`/`m_offerDescriptor` 与 `getStream()`（无锁），并在 `:375-440` 用 `for(;;)` + `sleep_for(5ms)` / `getEvent(0.02)` 轮询接收完成。

要求：
1. 把文件拉取改成**真正事件驱动**：接收完成后由事件回调 `done(ok, paths)`，不得在 `fetchAsync` 内启动 detached 线程、不得 `for(;;)` 轮询、不得 `sleep_for`。
2. 解除后台线程对 `ServerProxy1_9` 的 `this` 捕获与跨线程成员访问；provider 生命周期与会话生命周期绑定，会话销毁时取消未完成请求并调用 `done(false, {})`，不得向已销毁的 `IEventQueue`/target 投递事件。
3. 删除 `FilePromiseSyncFetchAdapter` 的线程包装路径（或改造为纯事件调度器），使 `IClipboardFilePort.h` 契约与实现一致。
4. 单测 `AsyncFilePromiseTests`：覆盖「未完成时销毁 provider/会话不回调悬空对象」「多 itemIndex 并发请求按序独立回调」「取消后无后续回调」。

验收：`tools/ai/arch-lint.sh` 增 FAIL 规则，扫描 `src/lib/deskflow/clipboard/FilePromiseSyncFetchAdapter.cpp`、`src/lib/client/ServerProxy1_9.cpp` 中 `std::thread`/`detach()`/`for (;;)`/`sleep_for` 与 `fetchAsync` 内调用阻塞 fetch；`pro-test.sh` 纳入 `AsyncFilePromiseTests` 全绿；独立 commit。

---

## P1 — 消除文件名判别与 lane 双数据源（C-1 / C-3 / C-4）

事实：
- `src/lib/client/Client.cpp:418`：`isMeshOutboundSettingsFile(Settings::settingsFile()) && !Settings::value(Settings::Server::EnableClipboard).toBool()` 用 ini 文件名决定 `m_enableClipboard`。
- `src/lib/common/MeshOutboundInstanceLock.cpp:35-40`：按 `QFileInfo(fileName) == "mesh-outbound-client.ini"` 判别角色（且 .cpp/.h 缺文件尾换行）。
- `src/lib/gui/usecases/SymmetricMeshUseCase.cpp:190`：在 client 出站 ini 中写 `[server] enableClipboard=true`。
- `src/lib/deskflow/clipboard/ServerClipboardSlotStore.h:38,41,42` 声明 `m_textSeqNum`/`m_imageSeqNum`/`m_fileSeqNum`，`ClipboardLaneSlotUpdate.cpp:26,34` 与 `ServerClipboardHost.cpp:89` 递增，**生产代码零读取**。
- `src/lib/deskflow/clipboard/ClipboardOrchestratorGrab.cpp:56-60` 清空 `slot.clipboard`/`slot.clipboardData` 但未清空 lane 字段与 lane seq；`ClipboardLaneSlotUpdate.cpp:21-36` 仅当 lane 存在时更新，lane 消失不清空。
- `src/lib/server/Server.cpp:131` 从 `m_clipboard` 重算 lane；`:1585-1587` 镜像读 `m_clipboard`，`:1591-1592` push 读 lane 字段，同一槽位三处数据源。

要求：
1. 用显式角色/能力值替代文件名判别：出站会话创建时以配置对象或策略值注入 `clipboardEnabled` / role，经端口传给 `Client`，删除 `isMeshOutboundSettingsFile` 与 `QFileInfo(fileName)` 分支；不再在 client 出站 ini 里写 `[server]` 段键。
2. 三路 seq 参与实际同步判定：文本/图片/文件各自的同步入口使用本路 seq 做变更检测与去重；不再让 `m_clipboardSeqNum` 兼管三路。
3. 单一数据源：grab 清空、内容变更、lane 消失时同步清空对应 lane 字段与 lane seq；`Server::syncClipboards` 中镜像与 push 读同一份 lane 状态，消除 `m_clipboard` 与 lane 字段并存。
4. 扩展 `ClipboardLaneSlotUpdateTests` / `ClipboardThreeWayIsolationTests`：覆盖「grab 后 lane 清空」「文本→图片切换后旧文本 lane 不残留」「三路 seq 独立推进、一路变更不推进另两路」。

验收：`arch-lint.sh` 增 FAIL 规则禁止核心层 `isMeshOutboundSettingsFile` 与 `mesh-outbound-client.ini` 字面量；`pro-test.sh` 全绿；独立 commit。

---

## P2 — 编排层迁出 Settings 与静态策略注册表（C-6 / C-7）

事实：
- `src/lib/server/Server.cpp` 6 处 `Settings::value`（:114-116、:358、:933-934）、`:953` `static const deskflow::mesh::input::SwitchConditionRegistry kSwitchConditions`、12 处 `mesh D-01b`；`SwitchPolicy` / `SwitchDecision` / `InputOwnershipService` 均不存在。
- `src/lib/deskflow/mesh/input/MeshInputOwnership.cpp:74-79`：`activeIsPrimary && !localPhysical` 与 `!activeIsPrimary && !localPhysical` 均 `return false`，`activeIsPrimary` 未起区分作用。

要求（对应 `ARCH_RECTIFY_2026-12-22.md` Phase 2.1/2.2/3）：
1. 新建纯领域 `InputOwnershipService`（`src/lib/deskflow/input/`，无 Qt、无平台头、无 Settings），单一状态机替换 D-01b 时间窗/位移阈值补丁栈；表驱动单测覆盖 D01-1~7 场景序列。`MeshInputOwnership.cpp` 的冗余分支由该服务取代，不保留双路径。
2. `Server.cpp` 改为「采集 → 服务 → 执行」：`Settings::value` 全部经启动时注入的 options/policy 值对象获取；`SwitchConditionRegistry` 由 `SwitchPolicy` 注入，`SwitchDecision{allowed, reason}` 取代 blocked 原因二次判定；删除 D-01b 补丁栈与 `ipcMeshOutboundPeerConnectedForArbitration()` 对所有权规则的参与（只可作「本机是否有出站会话」的事实输入）。
3. 本轮**不编码 O-25 单进程双角色**（留 Phase 2.3 垂直切片），不引入 `feature/o25-single-core` 开关。

验收：`arch-lint.sh` 增 FAIL 规则禁止 `src/lib/server/Server.cpp` 出现 `Settings::value(` 与 `static const .*Registry`；新增 `InputOwnershipServiceTests` / `SwitchPolicyTests` 并纳入 `pro-test.sh`；独立 commit。

---

## P3 — 守门规则硬化与数据模型收口（C-5 / C-8）

事实：
- `tools/ai/arch-lint.sh:192` 仅字面匹配 `syncFetch(data->itemIndex)`（当前代码为 `syncFetch(itemIndex)`，规则已绕过）；`:197` 仅检查 `m_textSeqNum` 声明存在；`:132-136` 扫描范围不含 `ServerProxy1_9.cpp` 与 `FilePromiseSyncFetchAdapter.cpp`。
- `src/lib/deskflow/Clipboard.h:62-63` 仍 `m_added[T]`/`m_data[T]` 一槽装全格式；`ServerClipboardSlotView.h:22-37` 为共享引用视图；`ServerClipboardSlotStore.h:34-35` 保留 `m_clipboard`/`m_clipboardData` 与 lane 字段并存。

要求：
1. 把守门从「字面串匹配」改为语义检查：禁止 detached 线程/阻塞轮询出现在异步端口实现与其调用方；校验 per-lane seq 在生产代码中有读取点（非仅声明/递增）；扩展 `orch_wait` 扫描范围。
2. 按 `PRO_TARGET_ARCHITECTURE.md` §3.4.1「独立数据模型」收敛 `Clipboard` 格式槽与 `ServerClipboardSlot` 视图，使文本/图片/文件三路状态互不覆盖；若涉及协议格式调整，须同步更新 `docs/dev/protocol_reference.md`。
3. 更新 `docs/architecture/ARCH_STATUS.md` §6 与变更日志，逐项标注 C-1..C-8 的关闭状态；不达标的如实保留 `partial`，不得提前标 `as-built`。

验收：`arch-lint.sh` / `pro-test.sh` 全绿；`ARCH_STATUS.md` 与代码一致；独立 commit。

---

【交付要求】
- 每步独立 commit、独立跑 `tools/ai/arch-lint.sh` + `tools/ai/pro-test.sh`，并给出 commit SHA 与规则/单测结果；不要把多步混成一个 commit。
- 完成后回报 C-1..C-8 逐项状态（已关闭 / 未关闭 + 原因），未关闭项不得伪装已完成。
- 全程不得执行 `pkill`、`nohup` 或启动 Deskflow；只做代码与单测，部署与双机验收由用户另行确认。
