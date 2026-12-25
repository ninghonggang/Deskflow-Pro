任务：在已完成 Phase 1（剪贴板三路端口隔离，HEAD `936aec7` / 双机部署 `52fd22be`）的基础上，**补完没做完的、修好没修好的**。按下列 P0→P3 顺序执行，每步独立 commit、独立验收；不得跨阶段预留半成品，不得用调阈值/加 sleep/加重试规避。

【现场基线与已确认事实】
- 已落地（勿推倒重来）：`IClipboardImageSync` 独立虚接口、`IFilePromiseProvider::fetchAsync` + `promiseActive()` 纯虚、`ClipboardOwnership` 状态机、`IClipboardHost` 拆 7 角色端口、`ClipboardPrimaryTransfer`、arch-lint Phase 1 规则、`pro-test.sh` 全绿。双机同 SHA `1.27.0.9999+52fd22be`。
- 现场仍不好使（原始日志证据，2026-12-24 16:33–16:44）：
  1. **Win 端 `mesh D-01b: drop injected mouse down id=1 (active=DESKTOP-0J9OKKC)` / `drop injected key down id=61374` 累计 465 次**——D-01b 对 `!localPhysical` 注入回流事件的刻意丢弃（防回流，`MeshInputOwnership.cpp:67-81`），**属正常仲裁、非已确认的用户故障**；仅作为「D-01b 补丁栈仍存在」的 as-built 证据，不得当作 bug 或要求归零。
  2. **双机周期性重连**：Mac `has connected` 33 次、Win 41 次，16:33–16:35 每约 10 秒一轮 `accepted secure socket → has connected → has disconnected`，伴随 `mesh outbound peer connected/disconnected` 与 Win `QWindowsPipeWriter: write failed (管道已结束)`。
  3. **文件 offer 序号恒定 `seq=0`**：Mac 反复 `resolved copied file "/etc/hosts"`、`primary offered 1 file(s), 326 byte(s), seq=0`；Win `file offer: mesh-outbound relay adopted "NhgMacBook" id=0 seq=0`。
- tap timeout=0 / `new client is unresponsive`=0 / `path read failed`=0 / `failed to accept secure socket`=0，说明 TLS/hello 链路本身稳定，问题不在 TLS。
- 真源与证据：`docs/architecture/ARCH_RECTIFY_2026-12-22.md`（总纲，四条硬标准 + Phase 0–4 + G1–G8）、`docs/architecture/ARCH_REVIEW_2026-12-24.md`、`docs/architecture/PRO_TARGET_ARCHITECTURE.md` §3.4.1、`docs/dev/clipboard_lazy_transfer.md` §0.1、`docs/architecture/ARCH_STATUS.md`、`.cursor/skills/deskflow-pro-development/SKILL.md`、`.cursor/skills/deskflow-pro-tech-guard/SKILL.md`。

【开工前先确认工作区】
`git status` 有 `translations/deskflow_*.ts` 未提交改动；先报告其归属与去留（由用户决定），**一律不混入本轮提交**；不要提交 `*.dmg`、`.workbuddy-ai/`，不要覆盖 `/Applications/Deskflow-TIS.app`。

---

## P0 — 补完 Phase 1 三条尾巴（先做，风险最低）

1. **槽位实体与序号真分路**（`ARCH_STATUS.md` 自标「Phase 1 槽位分路待续」）：
   - `src/lib/deskflow/Clipboard.h:63` 仍 `m_data[static_cast<int>(Format::TotalFormats)]` 一槽装全格式；`ServerClipboardSlot` / `ServerClipboardSlotStore` 三路共用。
   - 目标：文本/图片/文件三路各自持有数据槽位与序号，一路的内容变更/清空/grab 不得推进或重置另两路的 seq；`onClipboardContentChanged` 不得再同时清空全格式与全部 `fileOffer*`；`Server::syncClipboards` 三路独立同步且序号各自递增（修复 `seq=0` 恒定）。
   - 契约见 `PRO_TARGET_ARCHITECTURE.md` §3.4.1 与 `clipboard_lazy_transfer.md` §0.1。
2. **消除半异步**：`src/lib/deskflow/clipboard/FilePromiseSyncFetchAdapter.cpp` 的 `dispatchClipboardDeferredFileFetch()` 仍在事件线程同步调用 `data->syncFetch(itemIndex)`。改为真正的异步 provider：`fetchAsync` 只投递请求 + 注册回调，完成/失败/超时由事件处理器调用回调；事件线程零同步文件读取、零 `wait_for`/`pumpOnce`/`sleep`/`condition_variable` 等待循环。
3. **清除旧启发式残留**：`scheduleSyncWhenMouseIdle()` 仍残留 4 处（`ClipboardOrchestratorGrab.cpp:108`、`ClipboardOrchestratorFileClipboard.cpp:418/466`、`IClipboardUiPort.h:23`、`NullClipboardHost.h:35`），按 `ARCH_RECTIFY` Phase 1.4 改为显式 `NeedsResolution` 状态 + 延迟渲染路径解析，删除定时重试。
4. arch-lint 增 FAIL 规则（槽位与序号不得共享、事件线程禁同步 `syncFetch`、禁 `scheduleSyncWhenMouseIdle`）；`pro-test.sh` 补 `ClipboardThreeWayIsolationTests` 用例覆盖「序号独立递增 / 一路失败另两路成功」。
5. **验收**：`arch-lint.sh` exit 0、`pro-test.sh` 全绿；双机同 SHA，文本/图片/文件三路双向 + 三路故障隔离专项（人为失败一路，另两路仍可用）；文件 offer `seq` 随复制递增（不再恒 0）。

---

## P0 — 修好周期重连（现场最影响体验，先定位根因再改）

现场 10 秒节律与 `MainWindow.cpp` 的 `meshOutboundMaintain->setInterval(10000)`（:691）、`meshTcpEstablishedProbe->setInterval(5000)`（:699）、`QTimer::singleShot(3000)` 重启（:684）、`SymmetricMeshUseCase.cpp:282` 的 `PeerReachabilityProbe::probeAsync` / ROAM 发现相关。要求：
1. 先用双机原始日志时间窗**定位根因**：是出站 core 被反复 SIGTERM 重启、TCP 探活误判、ROAM 发现触发重拨、还是 `QWindowsPipeWriter` IPC 管道提前结束导致 outbound 连接态抖动。给出明确的因果链与文件:行，不要猜。
2. 按根因修复，禁止把 `10000`/`5000`/`3000` 调大来掩盖，禁止加 `sleep`/重试次数。若根因是双 core + 出站维持机制本身，则记录为 Phase 2.3 O-25 单进程双角色的直接输入，并先做一个不调阈值的最小止血（如去重/幂等的连接态维护、避免同连接反复 adopted）。
3. **验收**：双机稳定运行 ≥15 分钟，`accepted secure socket` / `has connected` / `mesh outbound peer connected` 次数与连接数相符（无每 10 秒周期性抖动），`QWindowsPipeWriter: write failed` = 0，提供完整时间窗日志。

---

## P1 — Phase 2.1/2.2：输入所有权单一状态机（以单一状态机替换 D-01b 补丁栈）

按 `ARCH_RECTIFY_2026-12-22.md` §3.2.1 与 §4 Phase 2.1/2.2：
1. 新建纯领域 `InputOwnershipService`（`deskflow/input/`，无 Qt/无平台头）：输入事件 `LocalPointerMove/Button/Wheel/Key`、`RemotePointerMove/Button/Wheel/Key`、`PeerDisconnected`、`ExplicitSwitch(peer)`、`PanicKey`；输出命令 `InjectLocal`、`ForwardToRemote(peer)`、`Drop`、`SwitchActiveTo(peer)`、`SwitchActiveToLocal`。规则无时间窗、无位移阈值：本地物理输入永远拥有所有权并立即 reclaim；远端输入永不触发本机越界切屏；非 active 的远端输入丢弃；peer 断开所有权回本地；panic 强制回本地。
2. `Server.cpp` 的 `onKeyDown/Up`（:1677/:1717）、`onMouseDown/Up`（:1859/:1891）、`onMouseMove*`（:1920/:1937/:2098/:2101）、`onMouseWheel`（:2290）全部改为「采集事件 → 交给服务 → 执行命令」，禁止再出现 mesh 条件分支；删除 `m_meshSuppressedKeyButtons` / `m_meshSuppressedMouseButtons`、D-01b 阈值常量 `kMeshBorderSwitchGraceMs` / `kReclaimPrimaryAfterSwitchMs` / `kReclaimPrimaryMinMotion`、启发式函数 `nudgeCursorOffJumpZone` / `avoidJumpZone` / `shouldReclaimPrimaryFromMeshPointer` 与 `ipcMeshOutboundPeerConnectedForArbitration()` 参与规则（IPC 原子只可作为「本机是否有出站会话」的事实输入，不参与决策）。
3. 表驱动单测 `InputOwnershipServiceTests` 覆盖 D01-1~7 场景序列（含交叉态、连续 20 次来回、断开重连）。
4. **验收**：双机 D01-1~7 原始日志窗；D-01b 补丁栈已删除、输入决策由 `InputOwnershipService` 统一给出（防回流语义仍由状态机 `Drop` 命令正确实现，**不要求注入事件全部放行**）；`arch-lint.sh` exit 0、`pro-test.sh` 全绿。

---

## P1 — Phase 2.3：O-25 单进程双角色（**带闸门，先评估再动手**）

按 `ARCH_RECTIFY_2026-12-22.md` §2 闸门与 §4 Phase 2.3：
1. **先产出 ≤80 行评估** `docs/architecture/O25_SINGLE_PROCESS_ASSESSMENT.md`：触点文件、事件循环合并方式、风险、回滚方案；经用户确认后再编码。
2. 编码范围：一台机器一个 `deskflow-core` 进程同时持有 `Server` 与出站 `ClientSession`（同一事件循环、同一 `InputOwnershipService`）；远端注入标记 `Origin::Remote` 且不回流入本地业务事件；GUI 每机只启动一个 core。
3. 删除：`SymmetricMeshUseCase` 第二进程启动、`mesh-outbound-client.ini` 及路径逻辑、`meshOutboundPeer` IPC 原子、`MeshOutboundProcess` / `MeshOutboundInstanceLock`、`MeshOutboundIpc*` / `MeshOutboundFileRelay` / `MeshOutboundClipboardRelay`、Win outbound 脚本、`--new-instance` 出站用法、D-01/D-01b 整栈补丁。
4. **验收**：G1/G2/G3/G4/G7 全绿；不再有双 core 与周期重连；单测 + 双机 30 分钟混合稳定性（G7）。

---

## P2 — Phase 3：策略注入与端口完整性

按 `ARCH_RECTIFY_2026-12-22.md` §3.3/§3.4 与 §4 Phase 3：
1. `SwitchPolicy` 值对象 + 配置边界构建 + 注入 `Server`；`SwitchConditionRegistry::fromPolicy(policy)`；`SwitchDecision{allowed, reason}`；条件构造函数收编开关。删除 `Server.cpp:931-932` 的 `Settings::value`（`SwitchBlockFullscreen/Maximized`）、:951 的 `static const SwitchConditionRegistry`、blocked 原因二次判定；`SwitchEvaluationContext` 不再塞开关位。其余 `Settings::value`（:113-115 panic、:356 port）按同模式迁到配置边界。
2. 端口纯虚化与启动自检：`IPlatformComputer::fileClipboardPromiseActive()` 去默认实现；`PlatformClipboardModuleRegistry` 非 fallback 失败 `LOG_ERR` + 启动自检失败；`SafeClipboardFilePort` 记 `LOG_ERR` 一次。
3. arch-lint 增 `server/Server.cpp` 禁 `Settings::value(`、禁 `static const .*Registry`、禁 `fileClipboardPromiseActive()` 默认实现等 FAIL 规则；`pro-test.sh` 纳入 `SwitchPolicyTests` / `PlatformPortContractTests`。
4. **验收**：G6；`isSwitchOkay` 单测可注入 fake registry 验证 fullscreen/maximized/corner/lock 四类 reason。

---

## P3 — Phase 4：清理与产品级验收

按 `ARCH_RECTIFY_2026-12-22.md` §4 Phase 4 与 §5 G1–G8：`ARCH_STATUS.md` 全量刷新至无 `partial`/`dead`；同步 `PRO_TARGET_ARCHITECTURE.md`、`MESH_DEVELOPMENT_TRACKER.md`、`AI_HANDOVER.md`；跑完整 G1–G8（含 30 分钟混合稳定性、tap timeout=0、非全屏 blocked=0、剪贴板三路双向 + 故障隔离、双机同 SHA），产出证据目录。

---

## 输出格式（每阶段一份）
1. commit 列表（SHA + 一句话 + 触达文件数）
2. 根因/改动对照表（现场故障 → 代码根因 → 修法 → 文件:行）
3. arch-lint 规则清单与 pro-test 新增单测清单（含实际输出）
4. 双机原始日志时间窗（G5 / D01-1~7 / 周期重连前后对比 / G7 稳定性）
5. `ARCH_STATUS.md` 更新结果（确认无 `partial`）
6. 一句话结论：本阶段是否达成、是否具备进入下一阶段的条件

## 禁止
- 不调阈值（`kMeshBorderSwitchGraceMs` / `kReclaim*` / `kOfferEchoIgnoreWindow` / `10000` / `5000` / `3000` 等）、不加 `sleep`/`pumpOnce`/重试/时间窗守卫掩盖问题。
- 不在双 core + IPC 仲裁补丁栈上继续叠 if 分支；O-25 评估未确认前不得直接编码 Phase 2.3。
- 不改 `translations/deskflow_*.ts`；不提交 `*.dmg` 与 `.workbuddy-ai/`；不覆盖 `/Applications/Deskflow-TIS.app`；不动稳定线 `ninghonggang/deskflow`。
- 引用必须带文件路径与行号；不要口头描述代替证据；不得跳过 `arch-lint.sh` / `pro-test.sh` 直接部署。
