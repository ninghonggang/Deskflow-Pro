# Cursor 修复提示词 — Barrier hello 断流 / GUI 转圈 / Dock 图标不可见（2026-12-23 第二轮）

> 用途：直接整段贴给 Cursor（新会话），或让它读本文件。  
> 前情：上一轮 `cc1c1a5`（TLS 自旋修复）+ `710abc3`（GUI 日志限流）已部署，TLS 自旋确实消失，但**引入了新的回归**。本轮修这 3 个问题，仍属**止血回归修复，不做架构整改**（架构整改另按 `docs/architecture/ARCH_RECTIFY_2026-12-22.md`）。

---

你是 Deskflow-Pro（C++17 / Qt6，macOS + Windows）的工程师。上一轮修复后，双机链路仍不通，且出现两个新现象：① Deskflow-Pro 的 GUI 鼠标移过去一直转圈（beachball，像卡死）；② macOS 底部 Dock 栏看不到 Deskflow-Pro 图标。我已只读排查出线索，请按下面定位精确修复并部署验收。**先修链路 hello 断流（P0），再修 GUI 卡顿（P1），最后处理 Dock（P2）；不得调阈值或 sleep 绕过。**

## 0. 必读
1. `AGENTS.md`、`.cursor/skills/deskflow-pro-development/SKILL.md`
2. `docs/dev/AI_HANDOVER.md`（部署/日志/运维命令）
3. `src/lib/net/SecureSocket.cpp` / `.h`（`secureConnect`、`secureAccept`、`serviceConnect`、`serviceAccept`、`checkResult`、`newJob`、`doRead`、`doWrite`）
4. `src/lib/server/ClientProxyUnknown.cpp`（hello 握手与超时）
5. `src/lib/gui/core/CoreProcess.cpp`、`src/lib/gui/core/MeshOutboundProcess.cpp`、`src/lib/gui/widgets/LogWidget.cpp`、`src/lib/gui/MainWindow.cpp`、`src/lib/gui/OSXHelpers.mm`

## 1. 现场证据（已核实，别再重复猜）

当前 HEAD = `cc1c1a5`，Mac/Win 均已部署（Mac core IPC hello `1.27.0.9999+cc1c1a58`，15:52:49）。

**（A）Win 端陷入每 ~3 秒一次的无限重连，Barrier hello 层无响应**（`C:\Users\nhg\deskflow.log`）：
```
[15:59:44.954] INFO: new client is unresponsive
[15:59:45.247] INFO: saying hello as Barrier, protocol v1.9
[15:59:47.984] INFO: new client is unresponsive
...
[16:00:00.084] INFO: new client is unresponsive
[16:00:00.328] INFO: saying hello as Barrier, protocol v1.9
```
TLS 层已成功（`accepted secure socket`、`fingerprint matches trusted fingerprint`），但 server 发 hello 后约 2.7s 客户端未回 `kMsgHelloBack` → `ClientProxyUnknown::handleTimeout()` 判 unresponsive → 断开 → 立刻重连。**始终没有出现 `client "NhgMacBook" has connected`。**

**（B）决定性对比证据 —— 这是 `cc1c1a5` 引入的回归**：
- `cc1c1a5` 之前（e495c7c 时代），Win 端同一链路**曾成功完成 hello**：`15:32:02.415 INFO: accepted client connection` + `15:32:02.432 DEBUG: client "NhgMacBook" has connected`，以及 15:33:38、15:36:33、15:37:43 多次 `has connected`。
- `cc1c1a5`（15:52:49 部署）之后，变成只 `saying hello as Barrier` → `new client is unresponsive`，再无 `has connected`。
- 结论：**`cc1c1a5` 修好了 TLS accept 的 40ms 自旋，但破坏了 TLS 建立后的应用层数据流 / 握手后读写**。

**（C）Mac 端作为 server 接受 Win outbound 时握手超时**（`~/deskflow.log`）：
```
[15:53:40.456] DEBUG: opening new socket: DD84B5C0
[15:53:55.465] ERROR: tls accept handshake timed out
```
新的 15s `steady_clock` 超时取代了旧的 96 次上限，但 Win outbound → Mac server 方向始终等不到 ClientHello。

**（D）GUI 转圈 / Dock 不可见**：见 §3、§4。

## 2. P0 — 修 Barrier hello 断流（最高优先级）

**头号嫌疑：`cc1c1a5` 对 `SecureSocket` poll 标志的硬编码改动**。上一轮把：
- `secureConnect()`：`setJob(..., isReadable(), isWritable())` → `setJob(..., false, true)`
- `secureAccept()`：`setJob(..., isReadable(), isWritable())` → `setJob(..., true, false)`
- `serviceConnect()`：删掉了「`!isReadable() && !isWritable()` 时默认 `setWritable(true)`」的兜底

请重点核查：
1. TLS 1.3 下 `SSL_connect` / `SSL_accept` 在 `WANT_READ` / `WANT_WRITE` 之间切换时，`checkResult()` 设置的 poll 标志与 `serviceConnect()` / `serviceAccept()` 返回的 job 是否自洽；`secureConnect()` 固定 `readable=false` 是否导致客户端在需要读 ServerHello / 握手后应用数据时没有 poll readable；`secureAccept()` 固定 `writable=false` 是否导致服务端需要写 ServerHello / 握手后回 hello 时没有 poll writable。
2. `newJob()` 在 `m_secureReady == true` 后是否正确切回 `TCPSocket::newJob()`，以及 `doRead()` / `doWrite()` 调用 `secureRead()` / `secureWrite()` 时 `checkResult()` 的 WANT_READ/WANT_WRITE 标志是否能正确驱动后续 job。
3. `SSL_ERROR_WANT_READ` 分支目前只 `setReadable(true)`、`SSL_ERROR_WANT_WRITE` 只 `setWritable(true)`；注意 OpenSSL 非阻塞语义下「WANT_READ 也可能需要在下次调用时写、WANT_WRITE 也可能需要在下次调用时读」，必要时按 OpenSSL 文档同时 poll 两端或依据 `BIO_should_retry` 判定，避免单向 poll 造成数据流停滞。
4. 用 `git diff cc1c1a5^..cc1c1a5 -- src/lib/net/SecureSocket.cpp` 逐行复核哪些改动是必要的（保留 `WANT_ACCEPT` 不设 writable、保留 15s 超时、保留 `SSL_set_fd` 只绑一次），哪些破坏了握手后数据流，**只回退/修正有害部分**，不得整文件回退到自杀旋时代。

**取证要求**：先抓 Mac 出站 core（`deskflow-core client --new-instance -s .../mesh-outbound-client.ini`）在 hello 窗口内的 stdout 日志，确认它 TLS 完成后到底有没有发送 `kMsgHello` / 有没有收到 server 的 hello；若 GUI 捕获后看不到（见 §3 日志面板问题），让 `MeshOutboundProcess` 的日志落盘到独立文件（如 `~/mesh-outbound.log`）便于取证。定位到具体根因后再改，不要盲改。

**验收**：Win 端出现 `client "NhgMacBook" has connected` 且之后**不再**每 3 秒 `new client is unresponsive`；Mac 端不再 `tls accept handshake timed out`（或双向握手稳定完成）；双向越界切屏与文本剪贴板恢复。

## 3. P1 — 修 GUI 转圈卡顿（710abc3 引入）

**现象**：鼠标移到 Deskflow-Pro 窗口上一直转圈（beachball）。重连风暴下 core 持续刷日志，叠加 `710abc3` 的 GUI 日志改动拖住主线程。请修：
1. **消除每行日志读 QSettings**：`CoreProcess::handleLogLines()` 对每行调 `Settings::value(Settings::Gui::LogShowCoreDebug)`；`MeshOutboundProcess::handleLine()` 对每行同样调一次；`LogWidget::flushPendingLines()` 每次 flush 调 `Settings::value(Settings::Gui::LogMaxLines)`。改为在设置变更时缓存这些布尔/整数（连 `Settings::settingsChanged` 或在构造/设置对话框保存时刷新），热路径不得读 QSettings。
2. **降低 `LogWidget` 主线程开销**：`710abc3` 把 `setLineWrapMode` 从 `NoWrap` 改成 `WidgetWidth`，日志洪水下换行重排开销大；评估退回 `NoWrap` 或保留但确保 `flushPendingLines()` 单次 append 行数有硬上限且不在 UI 线程做高成本布局。
3. 核查 `Logger::handleMessage`（全局 Qt 消息处理器）`Q_EMIT newLine` 的跨线程排队是否会积压，必要时对 GUI 日志入口做速率上限（丢弃超出部分而非阻塞）。
4. 根除日志洪水的上游：P0 修好后重连风暴消失，本身就是最大缓解；仍须保证偶发断连时 GUI 不卡死。

**验收**：在故意制造断连/重连（重启一端 core）时，GUI 鼠标不出现 beachball、主窗口可正常点击响应；连续 30 秒日志刷屏下 GUI 保持响应。

## 4. P2 — Dock 图标不可见（产品行为修正）

**现象**：macOS 底部 Dock 栏看不到 Deskflow-Pro 图标。

**根因（设计行为，非崩溃）**：`Gui::CloseToTray` 默认 `true`；`MainWindow::maybeHideToTray()`（`MainWindow.cpp:1566-1585`）在关闭窗口时执行 `hide()` + `macOSNativeHide()`，后者把 `NSApplicationActivationPolicy` 设为 `NSApplicationActivationPolicyAccessory`（`OSXHelpers.mm:112-115`），从 Dock 隐藏，仅保留菜单栏图标。只有 `showAndActivate()` → `forceAppActive()` 才设回 `Regular`。

**按用户反馈修正**（用户期望在 Dock 中能看到 Deskflow-Pro）：
- 关闭窗口到托盘时**保持 `NSApplicationActivationPolicyRegular`**（即 `maybeHideToTray()` 不再调用 `macOSNativeHide()`，或 `macOSNativeHide()` 仅 `hide()` 窗口而不切换 activationPolicy），使 Dock 图标常驻；菜单栏图标保留不变。
- 确认 App 的 `Info.plist` 不含 `LSUIElement`（当前已确认无），启动时为 `Regular`。
- 窗口隐藏/恢复逻辑（`showAndActivate`、`m_actionRestore`、双击菜单栏图标）保持可用，不回归。

**验收**：启动后及「关闭窗口→从菜单栏恢复」后，macOS Dock 中始终可见 Deskflow-Pro 图标，且菜单栏图标同样可用。

## 5. 工作区与部署纪律

- `git status` 当前有 `docs/design/README.md` 改动（本轮提示词登记）与 `translations/*.ts` 改动。不要提交 `translations/*.ts`；文档改动与代码修复分 commit。
- 双机部署到**同一个 commit**，以两端 core IPC hello version 的 short sha 相等且等于 HEAD 为准（上一轮就是版本错位导致反复误判）。
- 不得修改 `translations/*.ts`；不得提交 `*.dmg`、`.workbuddy-ai/`；不得 `--amend`、不得 force push；每个问题独立 commit（conventional commit）。

## 6. 验收闸门（阻断项，须贴原始日志时间窗）

1. `tools/ai/arch-lint.sh` exit 0；`tools/ai/pro-test.sh` 全绿（含新增 `SecureSocketHandshakeTests`）。
2. 双机同 SHA 部署（Mac/Win core IPC hello short sha = HEAD）。
3. **链路**：Win 端出现 `client "NhgMacBook" has connected` 且 5 分钟内无 `new client is unresponsive` 循环；Mac 端无 `tls accept handshake timed out`；Mac↔Win 双向越界切屏、键鼠注入真实生效、文本剪贴板双向。
4. **GUI**：制造断连/重连时主窗口无 beachball、可正常点击；30 秒日志刷屏下 GUI 响应正常。
5. **Dock**：启动及关闭窗口→恢复后，Dock 中始终可见 Deskflow-Pro 图标，菜单栏图标可用。
6. 按 `docs/design/MESH_DEVELOPMENT_TRACKER.md` 贴 D01-1~7 原始日志时间窗；30 分钟混合操作无崩溃、无自抓、无振荡。

## 7. 禁令
- 不得调阈值（握手超时、hello timeout、日志行数上限等）或加 `sleep`/重试来绕过，必须修 poll 标志与主线程开销根因；
- 不得整文件回退 `SecureSocket.cpp` 到自杀旋版本，只回退/修正 `cc1c1a5` 中有害的 poll 改动；
- 不得借机做架构整改（按 `ARCH_RECTIFY_2026-12-22.md` 另案）；
- 不得声称未验证项完成；所有验收须附原始日志时间窗与同 SHA 证据。

## 8. 交付格式（汇报时逐项给出）

```
commit <sha>（P0/P1/P2 各自）
根因确认：<问题与文件:行号，含 cc1c1a5 前后对比>
改动：<文件:要点>
回退/删除：<符号/改动>
验证：arch-lint exit ? / pro-test ?/? 通过 / 测试名
双机版本：Mac hello sha = ? / Win hello sha = ? / HEAD = ?
真机证据：Win "has connected" 次数 = ? / "new client is unresponsive" 次数 = ? / Mac "tls accept handshake timed out" 次数 = ? / GUI 断连响应 / Dock 可见性 / D01-1~7 日志窗
残留与风险：<无则写「无」>
```

## 9. 开始方式
先按 §2 取证（抓 Mac 出站 core 日志）并输出你定位到的 `SecureSocket.cpp` 具体根因与改法，**确认后直接修 P0 并部署验收**，不必等我逐条回复；P0 绿灯后再做 P1、P2。
