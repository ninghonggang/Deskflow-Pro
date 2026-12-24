# Cursor 修复提示词 — TLS 握手自旋导致双机链路全断（2026-12-23）

> 用途：直接整段贴给 Cursor（新会话），或让它读本文件。**本次是止血回归修复，不是架构整改**；架构整改另按 `docs/architecture/ARCH_RECTIFY_2026-12-22.md` 执行，本次不要顺手做架构大改。

---

你是 Deskflow-Pro（C++17 / Qt6，macOS + Windows）的工程师。当前双机对称 mesh **全部功能不可用**（跨屏、键鼠注入、剪贴板都失效）。我已只读排查出根因，请你按下面定位精确修复并部署验收。**不要改架构，不要调大阈值绕过，先修根因。**

## 0. 必读
1. `AGENTS.md`、`.cursor/skills/deskflow-pro-development/SKILL.md`
2. `docs/dev/AI_HANDOVER.md`（部署/日志/运维命令）
3. `src/lib/net/SecureSocket.cpp`（重点 `checkResult`、`secureAccept`、`secureConnect`、`serviceAccept`、`serviceConnect`）

## 1. 现场证据（已核实，别再重复猜）

Mac 端 `~/deskflow.log`（2026-12-23）：
- `ERROR: tls accept exceeded retry limit (96), closing peer` —— **270 次**
- `INFO: accepted secure socket` —— **0 次**（整个日志从未成功接受过一次 TLS 握手）
- 首次 retry limit 报错 `14:38:00.236`，正好是提交 `a20c531`（14:37:37）部署后 23 秒
- 典型自旋：`15:32:05.175 DEBUG: opening new socket` → `15:32:05.215 ERROR: tls accept exceeded retry limit (96)` = **40ms 内打满 96 次**
- `WARNING: cannot disable Nagle algorithm: Invalid argument` 1153 次、`cannot enable keep-alive: Invalid argument` 1154 次
- `15:30:34.433 ERROR: openssl error: error:0A0000C7:SSL routines::peer did not return a certificate`
- Mac core IPC hello version `1.27.0.9999+a20c531b`（15:32:02.294）

Win 端 `C:\Users\nhg\deskflow.log`：
- Win server 偶能接受 Mac outbound（`accepted client connection`、`fingerprint matches trusted fingerprint`），但随即 `15:33:37 / 15:36:21 / 15:37:34 client "NhgMacBook" has disconnected`
- 大量成对 `opening new socket` → `tls connection closed` → `ERROR: failed to accept secure socket`
- Win core IPC hello version `1.27.0.9999+8fd1e68a`（15:20:36.646）

当前 HEAD `e495c7c`（15:32:45）——**两端运行的都不是最新版，且彼此版本不一致**。

## 2. 根因分析（P0，必须按此修）

提交 `a20c531` 在 `src/lib/net/SecureSocket.cpp` 引入了两处叠加缺陷：

1. `checkResult()` 的 `SSL_ERROR_WANT_ACCEPT` 分支同时 `setReadable(true); setWritable(true)`（当前约 :588-595）。`serviceAccept()` 每次进入先把 `setReadable(false); setWritable(false)` 清零，再按 `checkResult` 设置的标志构造新 job。**TCP socket 建好后几乎恒「可写」**，于是 job 立即再次就绪 → `SSL_accept()` 返回 `WANT_ACCEPT` → 又设 readable+writable → 紧密自旋，40ms 内把计数打满。
   - 注意 `a20c531` 的注释「Without poll hints the accept job re-runs as readable-only and spins」判断反了：**readable-only 不会自旋**（对端没发 ClientHello 时 socket 不可读，job 会正常等待）；真正制造自旋的是 `setWritable(true)`。
2. `secureAccept()` 用 `kMaxTlsHandshakeRetries = 96`（:37、:429-437）这种**与 CPU 速度/RTT 耦合的计数上限**判死。自旋一旦发生，96 次在几十毫秒内耗尽 → `disconnect()`，把还没完成握手的对端直接踢掉。此后 Mac server 再没成功 accept 过一次 TLS。

`e495c7c` 的 `if (m_tlsHandshakeRetry == 0) SSL_set_fd(...)`（:423-426、:488）是**正确的**（避免重复绑定重置 TLS 状态），保留。

**修复要求**：
- `SSL_ERROR_WANT_ACCEPT` 分支**只 `setReadable(true)`，删掉 `setWritable(true)`**，与 `SSL_ERROR_WANT_READ` 一致；`SSL_ERROR_WANT_WRITE` 保留 `ARCH->resetPollWriteOnSocket(...)` + `setWritable(true)`；顺手给 `SSL_ERROR_WANT_CONNECT` 补 `setWritable(true)`。
- 把「96 次计数判死」改为**基于单调时钟（`std::chrono::steady_clock`）的握手超时**（建议 `kTlsHandshakeTimeout = 15s`，LAN 握手应 <1s，15s 足够宽容且能拦住 stuck peer）：在 `SecureSocket.h` 增加 `std::chrono::steady_clock::time_point m_tlsHandshakeStartedAt{}`，在 `secureAccept`/`secureConnect` 首次进入（`m_tlsHandshakeRetry == 0`）记录起点，每次进入若超时则 `LOG_ERR` + `disconnect()` 返回 -1；删除 `kMaxTlsHandshakeRetries` 计数上限。`m_tlsHandshakeRetry` 仅保留用于 `LOG_VERBOSE` 的 attempt 计数。
- `serviceAccept()` 保持非阻塞：**不要**加长 `Arch::sleep` 去掩盖自旋；每 32 次 `Arch::sleep(s_retryDelay)` 的 yield 可保留但不得作为修复手段。确认 `serviceAccept`/`serviceConnect` 的 job 只按 `checkResult` 设置的 poll 标志构造，没有把所有标志清零后默认 `setReadable(true)` 的兜底自旋。
- 保留 `e495c7c` 的 `SSL_set_fd` 只绑一次、保留 fingerprint 失败 `LOG_ERR`。
- 补单测或本地 loopback 自签 TLS 回归测试：正常握手能在合理时间内完成且**不会**在 40ms 内被掐断；stuck peer（连上不发 ClientHello）在超时后被断开且期间不 100% CPU 自旋。

## 3. P1 — 证书与部署版本对齐

- `15:30:34 peer did not return a certificate`：确认 Win outbound 的 `certificate=` 与 trusted-servers / trusted-clients 一致，且指向 `deskflow-pro.pem` 而非旧 `deskflow.pem`。`SymmetricMeshUseCase.cpp:172-180` 和 `tools/ai/windows/fix-mesh-cert-pro.ps1` 已有迁移逻辑，核对实际生成的 `mesh-outbound-client.ini` 与 `C:/ProgramData/Deskflow Pro/tls/` 下的证书文件，不要留旧 `deskflow.pem` 引用。
- **双机必须部署到同一个 commit**（当前 Mac `a20c531b`、Win `8fd1e68a`、HEAD `e495c7c` 三者不一致）。用 `tools/ai/pro-deploy.sh` + `tools/ai/win-deploy.sh` 部署，并以两端 core IPC hello version 中的 short sha 相等且等于 HEAD 为准。
- `cannot disable Nagle algorithm: Invalid argument` / `cannot enable keep-alive: Invalid argument` 每次新 socket 都报（1153/1154 次）：排查 `TCPSocket::open` 设置 `TCP_NODELAY`/`SO_KEEPALIVE` 的时机与 socket 状态；若确属无害误报，降级为 `LOG_DEBUG` 并说明原因，不要刷 WARNING。

## 4. P2 — 探活探针污染 accept 队列（次要，别扩大改动）

`src/lib/common/adapters/PeerReachabilityProbe.cpp:39-45` 的 `tcpConnect` 连上 24800 立刻断开，会在对端产生 `opening new socket` + `tls connection closed` + `failed to accept secure socket`（Win 端大量成对出现）。修 P0 后若这些变成仅 `SSL_ERROR_ZERO_RETURN` 的正常短连接，把 `failed to accept secure socket` 在 ZERO_RETURN 场景降为 `LOG_DEBUG`（`checkResult` 已标 fatal 且打印 `tls connection closed`），避免误报 ERROR。**不要**因此禁用探活、改端口或改回退避时间。

## 5. 工作区未提交改动（注意隔离）

`git status` 显示 `src/lib/common/Settings.cpp/.h` 新增 `gui/logMaxLines` 与 `src/lib/gui/widgets/LogWidget.*` 的日志限流/缓冲改动，与本次 TLS 故障无关。请先单独 commit 或暂存，**不要混进 TLS 修复 commit**；不要提交 `translations/*.ts`。

## 6. 验收闸门（阻断项，必须贴原始日志时间窗）

1. `tools/ai/arch-lint.sh` exit 0；`tools/ai/pro-test.sh` 全绿（含新增 TLS 回归测试）。
2. 双机同 SHA 部署，Mac/Win core IPC hello version 的 short sha 相等且等于 HEAD。
3. Mac 日志：`accepted secure socket` ≥ 1；`tls accept exceeded retry limit` = 0；`peer did not return a certificate` = 0。
4. 双向 mesh 链路连续稳定 ≥ 5 分钟：Mac outbound→Win server 与 Win outbound→Mac server 同时在线，无 `disconnect` 风暴、无 `failed to accept secure socket` ERROR 刷屏。
5. 功能恢复：Mac↔Win 双向越界切屏、键鼠注入真实生效、文本剪贴板双向；按 `docs/design/MESH_DEVELOPMENT_TRACKER.md` 贴 D01-1~7 原始日志时间窗。
6. 30 分钟混合操作（跨屏/复制/粘贴/全屏切换/断开重连）无崩溃、无自抓、无振荡。

## 7. 禁令

- 不得通过**调大 `kMaxTlsHandshakeRetries`**、加长 `Arch::sleep` 或加 `sleep`/重试来绕过，必须按 §2 修 poll 标志与超时机制；
- 不得借机做架构整改（DDD/策略/单进程双角色/O-25 等按 `ARCH_RECTIFY_2026-12-22.md` 另案），本次只修回归；
- 不得修改 `translations/*.ts`；不得提交 `*.dmg`、`.workbuddy-ai/`；
- 不得 `git commit --amend`、不得 force push；工作区隔离后独立 commit（conventional commit）；
- 不得声称未验证项完成；所有验收项须附原始日志时间窗。

## 8. 交付格式（汇报时逐项给出）

```
commit <sha>
根因确认：<你核实的问题与行号>
改动：<文件:要点>
删除：<符号/常量/阈值>
验证：arch-lint exit ? / pro-test ?/? 通过 / TLS 回归测试名
双机版本：Mac hello sha = ? / Win hello sha = ? / HEAD = ?
真机证据：Mac accepted secure socket 次数 = ? / retry limit 次数 = ? / peer did not return cert = ? / D01-1~7 日志窗
残留与风险：<无则写「无」>
```

## 9. 开始方式

先核对 §1 证据与 §2 根因，输出你打算改的 `SecureSocket.cpp` 具体行号与改法，**确认后直接修 P0 并部署验收**，不必等我逐条回复；P0 验收通过后再做 P1/P2。
