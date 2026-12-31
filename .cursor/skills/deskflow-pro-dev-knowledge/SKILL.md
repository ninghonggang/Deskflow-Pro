---
name: deskflow-pro-dev-knowledge
description: >-
  Deskflow-Pro 开发知识地图与实证红线：Qt6（QLocalSocket/IPC、信号槽线程亲和、多进程 core 模型）、
  Windows 剪贴板 delayed rendering + WM_RENDERFORMAT、CMake/build-pro 构建与测试门禁、
  OpenSSL/TLS（SecureSocket/IStream/ProtocolUtil/*Proxy1_9* 线协议）、产品语义（USER_GOALS G1–G8、
  clipboard_lazy_transfer 四步与三路隔离）。改剪贴板、文件传输、输入所有权、IPC、TLS/协议、构建时必读。
  只收录本仓已实证的规则与落点，不写通用教程。
---

# Deskflow-Pro 开发知识地图（实证版）

> 分工：`deskflow-pro-development` 管**架构**（DDD/策略/插件/无中间态）；`deskflow-pro-tech-guard` 管**技术硬约束速查**（OpenSSL poll 标志、Qt 线程亲和、CGEventTap、日志热路径）；本 skill 管**知识地图**：每类知识「真源在哪 → 本仓落点 → API 语义红线 → 踩过的坑」。
> 冲突裁决：产品语义 > 设计文档 > 本 skill > 代码现状。代码与文档冲突时改代码向文档靠；要改文档先征得用户同意。

---

## 0. 任何改动前先读这 5 份真源

| 文档 | 作用 |
|---|---|
| `docs/design/USER_GOALS.md` | 产品唯一闸门 G1–G8（G7：剪贴板懒传保持、三路隔离、端口异步不阻塞） |
| `docs/dev/clipboard_lazy_transfer.md` | 文件「粘贴才传输」四步流程 + §0.1 三路隔离契约 + §1.2 三条架构结论 |
| `docs/architecture/PRO_TARGET_ARCHITECTURE.md` §3.4.1 | 三路隔离实现边界（禁止 detached 线程包装 fetchAsync、禁止 ini 文件名判别、禁止双数据源） |
| `docs/architecture/ARCH_STATUS.md` | as-built 账本；未完成不得标「已关闭」 |
| `.cursor/skills/deskflow-cursor-ops/SKILL.md` + `docs/dev/AI_HANDOVER.md` | 双机部署、日志、进程操作纪律（pkill/nohup 前必读） |

**`clipboard_lazy_transfer` §1.2 三条结论（不可违背）**
1. 「粘贴才传输」**只能**借用操作系统自己的惰性供给回调（macOS pasteboard provider / Windows delayed rendering）；**禁止用轮询、键盘钩子 Ctrl+V、拦截鼠标点击来猜粘贴**——菜单/右键/拖放/剪贴板管理器都会漏，且必然引入线程与时序竞态。
2. 文件数据不整包进内存：按 offset/length 分块流式，落盘临时目录、校验后再交付。
3. 传输复用现有 TLS 连接，不引入 SSH/SCP 等独立通道。

---

## 1. Qt 6

### 1.1 QLocalSocket / QLocalServer（GUI ↔ core IPC）
- 落点：`src/lib/deskflow/ipc/{IpcServer,CoreIpcServer,MeshOutboundIpcServer,DaemonIpcServer,CoreIpc,MeshOutboundIpc}.{h,cpp}`；客户端 `src/lib/gui/ipc/{IpcClient,CoreIpcClient,MeshOutboundIpcClient,DaemonIpcClient}.{h,cpp}`。
- QLocalSocket 是异步状态机（`Unconnected → Connecting → Connected → Disconnecting`），由 `connected` / `errorOccurred` / `disconnected` / `readyRead` 信号驱动；**禁止** `waitForConnected` / `waitForReadyRead` 阻塞 GUI 线程。
- 本仓实证：`QLocalSocket: Remote closed` / `connectToServer: Connection refused` 是 core 未就绪或退出时的重试噪音；判断 core 死活看 `checking existing core` → `failed to connect after 10 attempts` → `no existing core found`。
- 消息是行文本 `command,args`（`sendMessage` / `processCommand`），握手带 version，不符走 `versionMismatch` 信号；新增命令必须兼容同 SHA 的 GUI/core 组合。
- IPC 回调只投递事件，**禁止**在回调里做剪贴板/网络/文件等阻塞 I/O。

### 1.2 信号槽与线程亲和
- QObject 属于创建它的线程；跨线程只能排队连接（Auto 跨线程即 Queued）；**禁止**工作线程直接调 GUI 对象槽或读其状态。
- 本仓两套事件循环并存：Qt 主线程 `QCoreApplication::exec()`（GUI/IPC）；Server 线程 `ServerApp::mainLoop()` → `EventQueue::loop()`。**禁止**在 Qt 线程或平台回调里同步等待另一套队列（`QtPlatformEventPump::pumpOnce` 只能在主线程，见 tech-guard §2）。
- 平台回调（CGEventTap / Win 钩子 / `WM_*` 窗口过程）只做「投递 + 立即返回」：不得 `dispatch_sync`、不得 sleep、不得 `join()`。
- 定时器与事件 handler 必须在拥有事件循环的线程创建/移除；析构前先 `removeHandler`。

### 1.3 进程模型
- 三进程：GUI `Deskflow`（Qt Widgets）→ `deskflow-core server`（主 server，日志 `~/deskflow.log`）；GUI 另起 `deskflow-core client --new-instance -s mesh-outbound-client.ini`（mesh outbound，日志 `~/mesh-outbound.log`）。Windows 端为 `deskflow.exe` + `deskflow-core.exe`（日志 `C:\Users\<user>\deskflow.log`）。
- 退出码 15 = SIGTERM（被正常结束）；`exit code 15` 后紧跟 `starting ...` 是 GUI 重启 core，不是崩溃。
- **禁止** pkill / nohup / 手动起停 Deskflow 进程；部署与日志走 `tools/ai/{pro-deploy,win-deploy,logs}.sh`。
- 双机必须同 SHA：GUI 日志 `Deskflow Pro v1.27.0.9999 (<sha>)` 或 `tools/ai/build-fingerprint.sh`。

---

## 2. Windows 剪贴板 delayed rendering + WM_RENDERFORMAT

### 2.1 Win32 契约（MSDN）
- 注册延迟格式：`OpenClipboard(hwnd)` → `EmptyClipboard()` → `SetClipboardData(fmt, NULL)` → `CloseClipboard()`；NULL 表示延迟渲染，此时 `IsClipboardFormatAvailable(fmt)` 为真。
- 渲染：读取方打开剪贴板时，系统向 **owner 窗口**发 `WM_RENDERFORMAT(wParam=fmt)`；此时系统**已为该 owner 打开剪贴板**，owner 直接 `SetClipboardData(fmt, realHandle)` 交付，**不得再 OpenClipboard、不得 EmptyClipboard**。
- 离开 `WM_RENDERFORMAT` 后再设置延迟格式不被接受；owner 退出时系统发 `WM_RENDERALLFORMATS`，必须渲染全部延迟格式，否则数据丢失。
- **任何程序读剪贴板都会触发渲染**（资源管理器、Win+V 剪贴板历史、截图/剪贴板管理器、预览窗格）。`WM_RENDERFORMAT` 到达 ≠ 用户粘贴。
- `CF_HDROP` 交付物必须是本机真实可读路径的 `DROPFILES` 块（`makeComputerDropFiles`）；网络路径/占位路径 Explorer 粘贴会失败。

### 2.2 本仓落点与红线
- 落点：`src/lib/platform/MSWindowsComputer.cpp`（`fileClipSetPromise` / `onRenderFormat` / `commitDelayedHdropFromStagedPaths` / `fileClipClearPromise`）、`WinFileRenderPolicy.h`、`MSWindowsClipboardFileAdapter.{h,cpp}`。
- 红线：
  1. `WM_RENDERFORMAT` 内**禁止** `getEvent` / `dispatchEvent` / 等网络 / 等线程 / `join` / `sleep`；未就绪只能立即返回（Windows 保留延迟格式，下次粘贴会再问）。
  2. 非 `WM_RENDERFORMAT` 上下文**禁止**裸 `SetClipboardData(CF_HDROP, ...)`；必须持有 `OpenClipboard` 且仅 owner 可设，失败要 `LOG_WARN` 带 `GetLastError`。
  3. **禁止**用 `GetAsyncKeyState` 轮询线程 / `WH_MOUSE_LL` / 键盘钩子判断「用户是否在粘贴」——违反 `clipboard_lazy_transfer` §1.2 结论 1；实证会引入全局静态线程、`join` 阻塞、跨屏瞬间误判、菜单/右键粘贴漏判。
  4. 文件 lane 状态（`m_filePromiseActive` 等）**不得**作为 text/image lane 读取的前置 return（三路隔离 §0.1）。
  5. 同一能力只允许一条路径：要么延迟渲染按需取，要么 staging 直出；不得「预取 + 延迟」并存，不得再用 armed 布尔做第二套开关。
  6. 文件 promise 生命周期必须是一个显式状态机（Normal → OfferInstalled → Fetching → Staged → Rendered / Failed / Cancelled），不得用 5+ 个布尔 + 文件级全局静态变量拼。

### 2.3 实证事故（不要重犯）
| 提交 | 做法 | 后果 |
|---|---|---|
| `191ae68` | `WM_RENDERFORMAT` 内 while 等 fetch + `dispatchEvent` | 阻塞消息线程 30s，丢 System 事件，心跳断 |
| `999cb56` | 等待循环里跳过 System 事件 | 仍阻塞；截图/剪贴板通知被永久丢弃 |
| `a2da6ff` | offer 安装即预取 staging | 未粘贴也传输，违反 lazy 语义（G5 B-2 FAIL） |
| `495dfb2` / `c8b8cb5` | 改回延迟渲染 + `GetAsyncKeyState` 轮询手势 + armed | 全局静态线程/join、手势漏判、跨屏瞬间误判 |
| `8991439` | prefetch 失败 abort 时 `OpenClipboard/EmptyClipboard` | 与外部程序抢剪贴板，扩大阻塞面 |
| `ecee611` | `notifyInputMayPaste` 取消 idle timer 后同步 `syncClipboards()` | 把剪贴板传输重新塞回输入热路径 |

---

## 3. CMake / 构建 / 测试门禁
- 构建目录只用 `build-pro/`（稳定线 `build-clipboard/`）；macOS app 为 `/Applications/Deskflow-Pro.app`，**禁止**覆盖 `Deskflow-TIS.app`。
- 顶层 `CMakeLists.txt`：版本 `1.27.0.9999`（TWEAK 9999 由 git 描述覆盖）；子目录 `src/`、`translations/`、`deploy/`、`docs/`。
- 新增 `.cpp/.h` 必须加入对应 target 的 `CMakeLists`（`src/lib/**/CMakeLists.txt`）；遗漏会「本机能编、另一平台链接失败」。
- 单测在 `src/unittests/...`，新单测必须加入 `tools/ai/pro-test.sh` 清单才会被执行。
- 门禁：`bash tools/ai/arch-lint.sh`（exit 0）+ `bash tools/ai/pro-test.sh`。**注意**：arch-lint 是字面量 grep 规则，改名/搬函数即可绕过；pro-test 若只测纯谓词常量真，不能证明真机时序正确。
- MSVC：`Windows.h` 的 `max/min` 宏污染 `std::numeric_limits<T>::max` / `std::max` → 用 `(std::numeric_limits<T>::max)()` 或 `NOMINMAX`，不要到处泄漏平台宏。
- 不提交 `translations/*.ts`（除非用户要求）；不提交 build 产物、`.workbuddy-ai/`。

---

## 4. OpenSSL / TLS 与线协议

### 4.1 分层与落点
- `IStream`（`src/lib/io/IStream.h`）：`read/write/flush/shutdownInput/shutdownOutput/getEventTarget/isReady`；协议读写只依赖 `IStream`，不直接碰 socket。
- `SecureSocket : TCPSocket`（`src/lib/net/SecureSocket.{h,cpp}`）：在 TCP socket 上包 OpenSSL，由 `SocketMultiplexer` job 驱动非阻塞 SSL。
- 线协议：`ProtocolUtil::writef/readf`（`%1i %2i %4i %s %S`，NBO 定宽）→ `src/lib/deskflow/ProtocolUtil.{h,cpp}`。
- 代理继承链：`*Proxy1_0 → 1_3 → 1_4 → 1_5 → 1_6 → 1_8 → 1_9`（`src/lib/server/ClientProxy1_9.*`、`src/lib/client/ServerProxy1_9.*`）；新消息加在最高版本并保留旧版本回退。
- 文件剪贴板消息（COFR / CFET / FCHK / FFIN / CANCEL 等）在 `src/lib/deskflow/FileClipboard.*` 与 `*Proxy1_9*`；数据流复用同一条 TLS `IStream`。

### 4.2 红线（实证）
- 非阻塞握手 poll 标志见 tech-guard §1：`WANT_ACCEPT` 只 `setReadable(true)`；`WANT_READ/WANT_WRITE` 区分握手/应用数据阶段；`SSL_set_fd` 只绑一次；`steady_clock` 绝对超时。
- 大文件发送不得 `while` 忙等排空：`Sender` 每块后等 `StreamOutputFlushed` 再泵下一块（`ecee611`），并监听 `StreamOutputError` / `StreamOutputShutdown` 立即 fail（`8991439`）。
- 任何写路径都要处理输出错误/关闭，不能只处理 flush。
- 协议改动必须同步：两端 `*Proxy1_9*` 能力协商（如 `peerSupportsLazyFile`）、旧对端回退路径、hello 版本（v1.9）。
- 证书/组密钥：mesh 信任 peer 证书（`mesh group key: trusting peer tls certificate`）；指纹不符/握手失败必须显式报错，禁止静默重试掩盖。

---

## 5. 产品语义（动手前先对齐）
- `USER_GOALS`：G1 对等键鼠（任一侧桌前可控制对端）；G2 对称连接（每台 listen 24800 + dial）；G7 剪贴板（懒传保持；三路隔离；端口异步不阻塞）；G8 只用 `build-pro/`。
- `clipboard_lazy_transfer` 四步：① 复制：零字节，只登记 owner/seq + 本地描述符；② 跨屏：只发 COFR 描述符，对端装 Clipboard Promise 占位；③ 粘贴：OS 回调（provider / `WM_RENDERFORMAT`）→ CFET → FCHK 分块；④ 完成：落盘校验 → 发布真实本地路径 → Done 5s 关闭弹窗。
- 文件 vs 非文件：含 `FileList` 整条走文件路径（含伴生文本）；纯文本/图片/HTML 走原有 eager 同步，不弹窗。
- 三路隔离（§0.1）：数据（各自 marshall/槽位）、控制（各自 seq/所有权/触发入口）、故障（一路失败不阻断另两路）。
- 弹窗时机、取消语义、混合内容均以该文档为准；**不得改文档迁就代码**。

---

## 6. 改动纪律（2026-12-22~29 反复回归的教训，必须遵守）
1. **先证据后代码**：改前写清「现象 → 双端日志时间窗 → 代码位置 → 假设 → 可证伪的验证方法」。没有日志证据不改。
2. **单变量 + 可回退**：一次只改一个行为点；改坏了优先 `git revert` 回已知好点，禁止在补丁上叠补丁（Snipaste 裁切 5 连回滚、lazy 渲染 6 连补丁是反例）。
3. **契约优先于启发式**：OS 有回调就用回调；不得用时间窗/阈值/轮询/手势检测/armed 布尔兜底正确性。需要新状态就写显式状态机 + 转移表 + 单测。
4. **单一生产路径**：新路径上线即删旧路径；禁止默认关闭开关与双路径并存。
5. **热路径零阻塞零耦合**：输入路径（`onMouseDown`/`onKeyDown`/`onMouseMove`）不得同步 flush 剪贴板；文件 lane 状态不得门禁 text/image；`WM_RENDERFORMAT` 不得 pump。
6. **提交前工作区必须可构建**：禁止留「头文件已声明、cpp 未实现」的半成品（曾因此链接失败）；`git status` 干净、arch-lint + pro-test 全绿。
7. **测试必须覆盖真实时序**：跨屏 + offer + 粘贴 + 断连；纯谓词/常量真/grep 字符串的「绿」不算验收。
8. **双机同 SHA 实测**：改完 Mac 构建 + Win 部署同一 SHA，贴日志时间窗（现象 → 期望 → 实际），真机操作确认后才算完成。
9. **一次只动一个域**：  剪贴板/输入/连接/布局互不「顺便改」；跨域改动单独 commit 并说明影响面。
10. **连通任务未闭环不得收尾**：没有双端日志证据时，禁止对用户说「已恢复 / 请试跨屏」；没有后台任务时也不得假装「还在跑」——要么继续 SSH/`logs.sh` 修到验收标准，要么明确写清阻塞点与下一步。

---

## 7. 连通 / Mesh（独立域 · 2026-12-29 起强制）

> **产品语义**：G2 对称 mesh = 每台 **listen 24800** + **dial 对端 24800** + **组内双向 TLS 与布局一致**。  
> **架构意图**（`deskflow-pro-development` §3）：领域包 `connection/`、`mesh/`、`pairing/` 管会话与对称拓扑；**输入/剪贴板/跨屏 C++ 不得顺带改连通配置或部署脚本**。  
> **实证**：2026-12-22~29 多次「修一个功能 → 双机断连」主要来自 **运维脚本与配置覆盖**，不是单次 `Server.cpp` 边沿逻辑本身。

### 7.1 连通与功能代码的边界

| 属连通域（改前必读本节 + ops skill） | 属功能域（不得顺便动连通） |
|---|---|
| `src/lib/deskflow/connection/`、`mesh/`、`pairing/` | `InputOwnershipService`、`Server.cpp` 边沿/切换（在 **已双向连通** 前提下修） |
| `SymmetricMeshUseCase`、`MeshOutboundProcess`、GUI 连接徽章 | 剪贴板 lazy / `MSWindowsComputer` / Proxy 消息 |
| `tools/ai/windows/*mesh*`、`*deploy*`、`restore-win-mesh-outbound.ps1` | 单元测试、arch-lint 文案 |
| TLS 指纹库路径、`Settings::tlsDir()`、mesh-outbound-client.ini | 文档草案 |

**禁止**：在同一轮任务里既改跨屏/剪贴板 `src/`，又跑「全量」`fix-pro-desktop-mode.ps1` / 无 `-LayoutOnly` 的 `fix-mesh-two-computer-layout.ps1`，除非用户明确要求且单独 commit 为 `ops:`。

### 7.2 UI / 日志验收标准（Agent 自取，勿让用户试半成品）

| 状态 | GUI 徽章 | 可否验收 G1 跨屏 |
|---|---|---|
| **未就绪** | 黄色「入站监听中 · 出站已连接」 | **否** — 仅 Mac→Win（或仅 Win→Mac）半通 |
| **就绪** | 绿色「入站已连接 … · 出站已连接 · TLS」且副标题「组内对等 · 已连接」 | Agent 可自行短验跨屏，再汇报 |

Mac 日志**双侧**指纹（时间窗内都要有）：

- Mac **入站**：`client "DESKTOP-0J9OKKC" has connected`
- Mac **出站**：`mesh outbound peer connected`
- Win **入站**（Mac 作为 client）：`client "NhgMacBook" has connected`（常伴 `mesh ROAM`）

仅出现 `mesh-outbound … connected to server`（GUI 本地日志）或仅一侧 `has connected` **不算**组网完成。

### 7.3 2026-12-29 连通回归：Agent 是怎么改坏的（反例实录）

根因链：**部署/恢复脚本在「已写对的 mesh outbound」之后再次覆盖配置**，Win 侧长期只剩 `deskflow-core server`、缺少 **Win→Mac mesh-outbound 进程**，界面呈黄条半通。

| # | Agent 行为 | 直接后果 |
|---|---|---|
| 1 | `win-deploy` / 恢复连通时**末尾链式**执行旧版 `fix-mesh-two-computer-layout.ps1`（无 `-LayoutOnly`） | 用模板**整文件覆盖** `%USERPROFILE%/mesh-outbound-client.ini`：`remoteHost=192.168.0.53`、缺 `meshOutboundSession` / `lastPeerHost` 等 → Win 拨错地址或 GUI 不起 outbound |
| 2 | 同一脚本曾把 TLS 写到 **`%USERPROFILE%/tls/tls/`**（多一层 `tls`），而 `-s ~/mesh-outbound-client.ini` 的 `Settings::tlsDir()` 是 **`%USERPROFILE%/tls`** | Win mesh 客户端读错/空信任库 → `failed to connect secure socket` / Mac 侧 `tls accept handshake timed out` |
| 3 | 把 **`tools/ai/windows/mesh-outbound-client.ini.template` 里写死的 .53** 当作真源拷贝到真机 | 与 DHCP 下 Mac `.123` 不一致（模板仅作示例，不得未经 `MacPeerHost` 覆盖就部署） |
| 4 | Mac **只** `ninja deskflow-core` 后 **ditto 单个二进制** 到 `/Applications/Deskflow-Pro.app`，**未** `codesign-dev` | bundle 签名失效 → **LAN 入站 :24800 假死**（`tls accept handshake timed out`、`cannot disable Nagle: Invalid argument`）；**loopback 仍可能通**（2026-12-31 实证） |
| 4b | Mac 只替换 core、或多开 GUI，未 `pro-mac-start --restart` | 版本指纹混乱、IPC 与 mesh 子进程不一致 |
| 5 | 看到 Mac **出站**日志 `connected to server` 或黄条里「出站已连接」就让用户试跨屏 | **入站未 `has connected`** 时 G1 不成立；误导用户 |
| 6 | 口述「在修」但**未**持续 SSH + `logs.sh` 拉到 `DESKTOP has connected` 就结束回合 | 用户看不到后台任务，却以为已修好 |

**未证实为用户本轮断连主因的**（勿再甩锅）：让用户查防火墙；把跨屏 C++ 两版 commit 说成「改坏 TLS」（半通时 TLS 失败更符合 **Win 未起 outbound / ini·信任库错误**）。

### 7.4 部署脚本纪律（GUI 拥有 mesh，脚本不得写 pairing/outbound）

1. **`SymmetricMeshUseCase::writeOutboundClientSettings`** 是唯一应生成 `mesh-outbound-client.ini` + 邻接 `tls/`（含证书副本）的路径。
2. **`fix-pro-desktop-mode.ps1`**：仅 `processMode=1` / `startCoreWithGui=true`；**禁止**写 mesh ini。
3. **`fix-mesh-two-computer-layout.ps1`**：仅双机 **screen links** 布局；**禁止**写 IP、TLS、pairing。
4. **入站 ROAM**（`meshPeerEndpoint`）必须落库 **`lastPeerScreenName`**；否则 `outboundLinks` 为空（`MeshGroupRegistryBuilder`）。产品侧已在 `Server` 入站连接与 `MeshPeerRediscoveryUseCase::applyPeerEndpoint` 持久化。
5. **部署后必跑**：`logs.sh --grep 'has connected|outbound peer'` + `win-diag-processes.ps1`（两只 `deskflow-core`）。
6. **改 `src/` 连通** 与功能 **分开 commit**。

### 7.6 Mac 已签 bundle 闸门（2026-12-31 · 强制）

**根因（实证）**：未签名或重链后未重签的 `deskflow-core server` 在 **LAN** 上 accept 的 socket 不可用（`SO_ERROR=9`、`recv ENOTCONN`、setsockopt EINVAL）；TLS 层表现为 100% `tls accept handshake timed out`，**与 SecureSocket 逻辑无关**。loopback 入站仍可握手。

| 禁止 | 必须 |
|---|---|
| `ninja deskflow-core` 后只 `ditto` 单个 `deskflow-core` 进 `/Applications` | **`bash tools/ai/pro-deploy.sh`**（或 `ninja codesign-dev` + `mac_codesign_assert_valid` 后再装 bundle） |
| 只看 `codesign-dev.stamp` 时间、不跑 `codesign -dv` / `--verify` | 部署/启动前：`codesign -dv` 含 **Authority=Deskflow Local Dev**、**无** `not signed at all`；`codesign --verify --deep --strict` rc=0 |
| 半通时改 TLS/重试/限流当主修复 | 先排除 **§7.6 签名** 与 **§7.3 ini/进程**；再查 `SecureSocket` |

**脚本闸门（真源）**：`tools/ai/mac-codesign-gate.sh` ← `pro-deploy.sh`（ditto 前/后）、`mac-start.sh`（Deskflow-Pro 启动前，失败则拒绝起 core）。

**诊断顺序（LAN 挂 + loopback 好）**：① `codesign -dv --verbose=2 /Applications/Deskflow-Pro.app` ② 对比 `deskflow-core` 与 `CMakeFiles/codesign-dev.stamp` mtime ③ 再看 TLS 日志。

### 7.5 任务检查清单（连通专用）

| 步骤 | 命令 / 动作 |
|---|---|
| 解析 Win SSH | `eval "$(bash tools/ai/resolve-win-host.sh)"` |
| Mac 合规安装 | `bash tools/ai/pro-deploy.sh`（或 verify 通过的已签 bundle） |
| Mac 干净起 | `bash tools/ai/pro-mac-start.sh --restart`（未签会直接报错退出） |
| Win 仅半通 | 重启 GUI（`fix-pro-desktop-mode.ps1`）；查 `lastPeerScreenName` 与 24801 ROAM，**勿**手写 mesh ini |
| 验收 | 上表 UI + 双侧 `has connected`；仍失败则查 mesh ini `remoteHost`、`~/tls/trusted-servers`（Mac fp `057dd339…`），勿动防火墙话术 |

---

## 8. 任务检查清单

| 改动 | 必读 | 必跑 | 必验 |
|---|---|---|---|
| Win 剪贴板 / 文件 offer | §2、§5、`clipboard_lazy_transfer` §3 | pro-test、arch-lint | Win 真机：复制→跨屏→粘贴；日志 `file promise:`；无 1418 / 无阻塞 |
| 文件传输 / Proxy1_9 | §4、§5 | pro-test | 大文件、取消、断连恢复；两端同 SHA |
| 输入所有权 / 跨屏 | §5 G1/G2、tech-guard §3 | pro-test（`InputOwnershipServiceTests`） | 双机各方向切屏 + 点击 + 打字；无 drop/reclaim 误判 |
| IPC / 进程模型 | §1 | pro-test | GUI 重连、core 重启、版本不匹配提示 |
| **连通 / mesh / 部署脚本** | **§7** | **logs.sh、Win SSH 诊断** | **双侧 has connected + 绿徽章；禁止仅出站 OK 就验收 G1** |
| 构建 / 单测 | §3 | arch-lint、pro-test | 双平台可构建 |

---

## 9. 真源索引
- 产品：`docs/design/USER_GOALS.md`、`docs/dev/clipboard_lazy_transfer.md`
- 架构：`docs/architecture/PRO_TARGET_ARCHITECTURE.md` §3.4.1、`ARCH_STATUS.md`、`ARCH_RECTIFY_2026-12-22.md`
- 输入：`src/lib/deskflow/input/InputOwnershipService.{h,cpp}`、`src/lib/server/Server.cpp`
- 剪贴板：`src/lib/deskflow/clipboard/`（编排）、`src/lib/platform/MSWindowsComputer.cpp`（Win 适配）、`src/lib/platform/OSXClipboard.*` / `OSXComputer.mm`（Mac 适配）
- 协议 / TLS：`src/lib/deskflow/ProtocolUtil.*`、`src/lib/server/ClientProxy1_9.*`、`src/lib/client/ServerProxy1_9.*`、`src/lib/net/SecureSocket.*`、`src/lib/io/IStream.h`、`src/lib/deskflow/FileClipboard.*`
- 连通：`src/lib/deskflow/{connection,mesh,pairing}/`、`src/lib/gui/usecases/SymmetricMeshUseCase.cpp`、`ConnectionDashboardUseCase.cpp`
- 运维：`.cursor/skills/deskflow-cursor-ops/SKILL.md`、`tools/ai/{pro-deploy,win-deploy,logs,pro-test,arch-lint}.sh`、`tools/ai/windows/{deploy-final,fix-pro-desktop-mode,fix-mesh-two-computer-layout,win-diag-processes}.ps1`
