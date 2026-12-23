---
name: deskflow-pro-tech-guard
description: >-
  Deskflow-Pro C++/Qt6/平台层技术硬约束与踩坑速查：OpenSSL 非阻塞握手、Qt 线程亲和、macOS CGEventTap 非阻塞、
  GUI 日志热路径、macOS activationPolicy、CMake/构建与线协议定宽整数。改动 net/、platform/、gui/、Server.cpp 热路径、
  SecureSocket、剪贴板 promise 时必读。仅收录本仓库实证过的事故约束，非通用 C++/Qt 语法教程。
---

# Deskflow-Pro 技术硬约束（踩坑速查）

> 与 [deskflow-pro-development](../deskflow-pro-development/SKILL.md) 分工：那边管**架构**（DDD/策略/插件/无中间态），这边管**技术**（OS/Qt/OpenSSL 硬约束与实证事故）。
> **收录门槛**：只写本仓库真实出过 P0/P1 事故、违反即回归的约束；每条带证据。通用 C++/Qt 语法不收录。
> 整改总纲：`docs/architecture/ARCH_RECTIFY_2026-12-22.md`；止血结论：`docs/dev/CURSOR_PROMPT_TLS_FIX_2026-12-23.md`、`docs/dev/CURSOR_PROMPT_HELLO_GUI_DOCK_2026-12-23.md`。

---

## 1. OpenSSL 非阻塞握手与 poll 标志（`src/lib/net/SecureSocket.cpp`）

**硬约束**
- `SSL_ERROR_WANT_ACCEPT` 期间**只** `setReadable(true)`，**绝不** `setWritable(true)`：已连接的 TCP socket 恒可写，握手 job 会 writable-poll 密集自旋，几十毫秒耗尽重试。
- `SSL_ERROR_WANT_READ` / `WANT_WRITE` 的读写标志须区分**握手阶段**与**应用数据阶段**：握手阶段按 `SSL_get_error()` 精确设置；应用数据阶段（`m_secureReady`）才允许双向 poll（`SSL_read` 可能需要 `WANT_WRITE`，`SSL_write` 可能需要 `WANT_READ`）。
- `SSL_set_fd()` 每个 socket **只绑一次**，重复绑定会破坏 SSL 状态。
- 超时用 `std::chrono::steady_clock` 绝对截止（`kTlsHandshakeTimeout{15}`），**不用**握手重试次数上限（计数上限会把慢但正常的握手误杀）。

**实证事故**
| commit | 问题 | 现象 |
|--------|------|------|
| `a20c531` | `WANT_ACCEPT` 设 `setReadable(true); setWritable(true)` + `kMaxTlsHandshakeRetries=96` | Mac 日志 `tls accept exceeded retry limit (96)` ×270、`accepted secure socket` 0；握手自旋 |
| `cc1c1a5` | 修自旋但把 `secureConnect()` 固定 `(false,true)`、`secureAccept()` 固定 `(true,false)`，删掉 `serviceConnect()` 兜底 | 握手成功后应用数据无 poll，Barrier hello 断流，`saying hello as Barrier` → `new client is unresponsive` 每 3 秒重连 |
| `b717321` | 用 `m_secureReady` 分流握手/应用数据 poll 标志 | 恢复应用数据 poll（`SecureSocket.cpp:592-624`） |

**改这里必须**：`git diff` 逐行看 `a20c531` / `cc1c1a5` / `b717321`，双机同 SHA 验证 hello 有响应、无自旋、无 unresponsive 循环；禁止整文件回退到自杀旋版本。

---

## 2. Qt 线程亲和与事件泵（`-lpthread` / `QtPlatformEventPump`）

**硬约束**
- `QtPlatformEventPump::pumpOnce()` 内部新建 `QEventLoop::processEvents()`（`src/lib/platform/QtPlatformEventPump.cpp:15-18`），**只能在事件循环线程（主线程）调用**。
- 禁止在 GCD/后台线程调用同步 `fetch(i)` 或 `pumpOnce()`：既不能驱动主线程传输，又违反 Qt 线程亲和 → 文件粘贴挂起到 `kInactivityTimeoutSeconds`。
- macOS tap/hook 回调只做「投递请求 + 立即返回」，**零阻塞**；异步派发到主队列执行，完成回调在事件循环线程触发。
- 根治为 `IFilePromiseProvider::fetchAsync` 回调式端口（见架构 skill §3）；任何在调用点做 `cv.wait_for` / `pumpOnce` 的「异步包装」都是假异步。

**实证事故**：工作区止血补丁把 `OSXClipboardFileAdapter.mm` 的同步 `fetch` 放入 `dispatch_get_global_queue`（P0-1），`quartz event tap was disabled by timeout` ×5，文件粘贴 3–6s 超时。

---

## 3. macOS CGEventTap 必须非阻塞

**硬约束**
- tap 回调内**禁止** `dispatch_sync(dispatch_get_main_queue(), ...)` 等同步等待；系统会因超时直接禁用 tap（`quartz event tap was disabled by timeout`）。
- `arch-lint.sh` 规则 4：`OSXComputer.mm` tap 回调函数体内禁止 `dispatch_sync` 到 `dispatch_get_main_queue`。
- 需要主线程工作时用 `dispatch_async`，回调侧立即返回。

---

## 4. GUI 日志热路径（`CoreProcess` / `MeshOutboundProcess` / `LogWidget`）

**硬约束**
- **禁止**逐行日志处理里同步读 `Settings::value` / `QSettings`：重连风暴下每行一次 QSettings 读会拖住 GUI 线程 → beachball。设置值须在构造/设置变更时缓存，变更后更新缓存（`CoreProcess.cpp:128/136`、`MeshOutboundProcess.cpp` 同法）。
- `LogWidget` 的 `QPlainTextEdit::WidgetWidth` 换行重排 + 大批量 append 是主线程热点；flush 须限流（`m_flushTimer` 80ms、批量超限丢弃洪水，`LogWidget.cpp:41-43/70-93`），不得一次 flush 数百行。
- 每事件路径日志用 `LOG_VERBOSE` / `LOG_DEBUG`，**禁止 `LOG_INFO`**（`Server.cpp:onMouseMovePrimary/Secondary`、`isSwitchOkay`、`onKeyDown/Up`、`onMouseWheel`；`arch-lint.sh` 规则 5）。

**实证事故**：`710abc3` 引入逐行 `Settings::value` + `WidgetWidth` + 80ms 批量 append；重连风暴下 GUI 转圈。`88fffc2` 缓存日志偏好并限制 flush 批次。

---

## 5. macOS `NSApplicationActivationPolicy` 与 Dock

**硬约束**
- 隐藏主窗到托盘时**保持 `NSApplicationActivationPolicyRegular`**，Dock 图标常驻；**不要**切到 `NSApplicationActivationPolicyAccessory`（会隐藏 Dock 图标）。
- `OSXHelpers.mm:106-115` 的 `forceAppActive()` 设 `Regular`，`macOSNativeHide()` 设 `Accessory`；`19798be` 在 `MainWindow.cpp` 移除了隐藏时调用 `macOSNativeHide()`，保留菜单栏图标与 Dock 常驻。
- 改托盘/隐藏逻辑须真机确认：Dock 图标可见、菜单栏图标可用、关闭窗口不退出进程。

---

## 6. Mesh 线协议与构建

**硬约束**
- 新消息走 `docs/dev/mesh_protocol_checklist.md`；`ProtocolUtil::readf/writef` 用定宽整数（`uint8_t`/`uint16_t`/`uint32_t`），与 `ScreenCatalogCodec` / `LayoutBroadcastService` 一致，禁止依赖平台 `int`/`long` 宽度。
- 控制通道文本行用 CRLF 结尾；wire 格式不得反向暴露给 OS 层。
- 构建目录仅 `build-pro/`；`pro-deploy.sh` 构建后一次性 `codesign-dev`，不在每次启动重签；勿覆盖 `/Applications/Deskflow-TIS.app`。
- 启动日志版本串须含 commit SHA；Mac↔Win 必须同 SHA 部署，日志取证用 `tools/ai/logs.sh`。

---

## 7. 自检清单（动相关代码前）

- [ ] 改 `SecureSocket.cpp`：确认 `WANT_ACCEPT` 无 writable、握手/应用数据分流、`steady_clock` 超时、`SSL_set_fd` 只绑一次；双机同 SHA 验 hello。
- [ ] 改剪贴板 promise：tap/hook 回调零阻塞；`fetch`/`pumpOnce` 只在事件循环线程；无 `wait_for`/`sleep` 轮询。
- [ ] 改 GUI/日志：热路径零 `Settings::value`；`LOG_INFO` 不在每事件路径；flush 限流。
- [ ] 改 macOS 托盘/窗口：不切 `Accessory`；Dock 图标常驻；真机确认。
- [ ] 改 mesh 协议：定宽整数 + checklist；线协议不动 OS 层。
- [ ] 收口：`bash tools/ai/arch-lint.sh` exit 0、`bash tools/ai/pro-test.sh` 全绿、双机同 SHA 原始日志证据。
