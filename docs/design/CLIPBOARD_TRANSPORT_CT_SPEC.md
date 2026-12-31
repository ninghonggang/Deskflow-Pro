# 剪贴板传输 CT 实施规格（CT-2.5 → CT-5）

> **效力**：`CLIPBOARD_AND_DATA_TRANSPORT.md` 的实施展开；两者冲突以本文为准（本文含 2026-12-31 对现状代码的实查结论）。  
> **现状基线**：`main` @ `e1f11cc`（CT-1/CT-2 已落：CDPT/CDPN/CDPO、CLCH/CLBF、数据通道 DCLP、staged send、pending CLBF 重试）。  
> **外部依据**（只读）：`ShareMouse-Intel/FACTS.md` §3.4/§8、`ARCHITECTURE.md` §T7；语义对标 `clbchanged`/`clbget`/`skipClipboardChange`/`transfer in progress`。  
> **纪律**：领域对象放 `src/lib/deskflow/clipboard/`，平台/网络适配放 `src/lib/platform/`、`src/lib/net/`；禁止把逻辑堆回 `Server.cpp`/`Client.cpp`；禁止新增默认关闭的全局开关；线协议整数一律 `int32_t`/`uint32_t`。

---

## 0. 目标状态（一句话）

控制连接（24800）只做**信令**（CCLP/CLCH/CLBF/COFR/CFET + CDPT 能力宣告）；数据连接（24802，与 24800 同等 TLS）只做**正文**（DCLP/FCHK/FFIN/FCAN）；每 `(peer, lane)` 单航班；远端写入本机剪贴板**不产生回声**；任何一方断线都能自愈或按能力降级。

```
owner 侧本地复制
  → ClipboardOrchestrator/Client 捕获（echo 闸门：非回声）
  → CLCH(lane, seq)（200ms 同 seq 合并）
  → peer 回 CLBF(lane, seq)
  → owner: ClipboardTransferGate.requestSend(lane, seq, payload)
        ├─ 该 lane 空闲 → 立即经数据会话发 DCLP（chunked）
        └─ 该 lane 在飞 → 记 latestPending（覆盖旧值），完成后自动续发
  → peer 收齐 → 校验 seq 单调 → noteRemoteWrite → 写系统剪贴板（watcher 被抑制，不再上报）
```

---

## 1. 差距清单（实查 @ `e1f11cc`）

| # | 设计/事实要求 | 代码现状（文件:行） | 归属 |
|---|---|---|---|
| 1 | 远端写入不回报（`skipClipboardChange`） | 无任何实现；`OSXComputer.mm` `setClipboard` 无自身抑制；`Client.cpp:867/886` `handleClipboardGrabbed` 无条件 `m_ownClipboard[id]=true`；`ClipboardOrchestrator::onClipboardGrabbed` 无回声判定 | CT-2.5 |
| 2 | 单航班按 `(peer, lane)` | `ClipboardDataSession::transferInFlight()` 是 session 级；`ClientProxy1_6::recvClipboardFetch` 在飞时 `skip` 丢请求；`ServerProxy::recvClipboardFetch` 同样丢；`sendClipboardPayload` 在 `!m_ready` 直接 return | CT-2.5 |
| 3 | seq 单调且校验 | `ServerProxy::onClipboardDataReceived` 为 `Q_UNUSED(seq)`；`recvClipboardChanged` 不判单调；`ServerProxy::m_clipboardSeqNum`、`ClientProxy1_6::m_outboundClipSeq[id]` 各自 `++` | CT-2.5 |
| 4 | CLCH 200ms 合并 | 无 | CT-2.5 |
| 5 | 数据会话断开自愈 | `close()` 后不重拨；`Server::m_clipboardDataSessions` 留死会话；`m_pendingDataFetchSeq` 只有新 adopt 才重试 | CT-2.5 |
| 6 | 显式能力协商 | `clipboardDataChannelEnabled()` 为 `m_peerProtocolMinor >= 10`（`BaseClientProxy.cpp:56`、`ServerProxy.cpp:478`） | CT-2.6 |
| 7 | 数据通道与 24800 同等 TLS | `ClipboardDataSession::connectClient(..., useTls)` 独立开关可走 `PlainText` | CT-2.6 |
| 8 | 监听器生命周期 | `PacketStreamFilter(m_events, socket, false)` 不接管 socket（`ClipboardDataListener.cpp:101`）；`m_sessions` 无上限/无握手超时；`close()` 在自身 handler 内 `delete m_stream` | CT-2.6 |
| 9 | 文档/协议登记 | 设计文档 §3.1 表缺 CDPT/CDPN/CDPO；§2「发现报文携带 dataPort」与实现（控制连接 CDPT）矛盾；§3.4「仅 primary server core 建会话」与代码（mesh-outbound 也 dial）矛盾；`protocol_reference.md` 未登记 5 个新消息 | CT-2.6 |
| 10 | mesh 单路径 | `meshRelayPrimaryEagerClipboardFromJoiner` 仍被 `ClipboardOrchestratorContentChanged.cpp:156` 调用；`Client::relayEagerClipboardToAuthority`（`Client.cpp:858`）仍带 payload 走 IPC | CT-4 |
| 11 | FCHK/FFIN 走数据面 | 仍在控制连接（`ClientProxy1_6.cpp:244-263`、`ServerProxy1_9.cpp:193/228/428/473`、`FileClipboard.cpp:111/122`） | CT-3 |
| 12 | 旧 peer 降级语义 | 无设置项，降级与「强制数据通道」口径自相矛盾 | CT-5 |

---

## 2. 领域对象（CT-2.5 新增，全部纯逻辑可单测）

### 2.1 `IClipboardEchoPolicy` — `deskflow/clipboard/IClipboardEchoPolicy.h`

```cpp
namespace deskflow::clipboard {
class IClipboardEchoPolicy {
public:
  virtual ~IClipboardEchoPolicy() = default;
  /// 远端内容即将写入本机系统剪贴板（数据通道/控制通道收到正文，或 server core 镜像远端内容）
  virtual void noteRemoteWrite(ClipboardID id, uint32_t seq) = 0;
  /// watcher 上报 grab 时询问；true = 回声，必须丢弃（不得改 m_ownClipboard、不得发 CLCH/CCLP）
  [[nodiscard]] virtual bool shouldSuppressGrab(ClipboardID id) const = 0;
  /// 确认本地物理复制（非回声）后清除抑制窗口
  virtual void noteLocalGrab(ClipboardID id) = 0;
};
}
```

- 默认实现 `TimeWindowEchoPolicy`（领域，时钟 `std::function<int64_t()>` 可注入，窗口 500ms）。
- 平台补充：Windows 适配器额外 OR 上 `MSWindowsClipboard::isOwnedByDeskflow()`；macOS 无平台标志，仅窗口。
- 注入点：`Client`（client core）与 `ClipboardOrchestrator` 宿主（server core）各持一个实例。
- 调用点：
  - `Client::setClipboard(id, clipboard)`：写平台前 `noteRemoteWrite(id, seq)`（seq 由调用方传入）。
  - `Client::handleClipboardGrabbed`：入口 `if (policy->shouldSuppressGrab(id)) { LOG_DEBUG("clipboard echo suppressed id=%d"); return; }`；通过后 `noteLocalGrab(id)`。
  - `ClipboardOrchestrator::onClipboardGrabbed`：入口同样判定；`primaryMirrorClipboard` 前 `noteRemoteWrite`。
  - `ClientProxy1_6::applyReceivedClipboard` / `ServerProxy::onClipboardDataReceived`：应用前 `noteRemoteWrite`。

### 2.2 `ClipboardTransferGate` — `deskflow/clipboard/ClipboardTransferGate.h/.cpp`

```cpp
namespace deskflow::clipboard {
struct ClipboardTransferJob {
  ClipboardID lane = 0;
  uint32_t seq = 0;
  std::string payload;
};

class ClipboardTransferGate {
public:
  /// 请求发送：lane 空闲 → 记为 in-flight 返回 true（调用方立即发）；
  /// lane 在飞 → 记 latestPending（覆盖旧值）返回 false。
  bool requestSend(ClipboardID lane, uint32_t seq, std::string payload);
  /// 发送完成（成功或失败）后调用：有 latestPending 则取出并置为 in-flight 返回它。
  std::optional<ClipboardTransferJob> onSendFinished(ClipboardID lane);
  [[nodiscard]] bool inFlight(ClipboardID lane) const;
  [[nodiscard]] bool hasPending(ClipboardID lane) const;
  void reset();
};
}
```

- 粒度：每数据会话（= 每 peer）一个 gate；lane = `ClipboardID`（0/1）；文件传输（CT-3）用独立逻辑 lane，不占剪贴板 gate。
- `ClipboardSender` 增加完成回调 `setOnFinished(std::function<void(ClipboardID, uint32_t)>)`，在 `sendNextChunk()` 置 `m_sending=false` 处触发。
- `ClipboardDataSession::sendClipboardPayload`：`!m_ready` 时不再 return，改为存入 `m_deferred[lane]`（覆盖旧值）；`handleInputReady` 置 `m_ready=true` 后 flush 全部 deferred；发送路径统一走 gate。
- `ClientProxy1_6::recvClipboardFetch` / `ServerProxy::recvClipboardFetch`：去掉「in-flight → skip」「!ready → return」，一律 `session->enqueueClipboardPayload(lane, seq, payload)`（先 `m_stagedSend` 命中校验，再入 gate/deferred；`staged` 在真正发送成功前不清）。

### 2.3 `ClipboardSequence` — `deskflow/clipboard/ClipboardSequence.h/.cpp`

```cpp
class ClipboardSequenceSource {   // 每 peer 会话一个（发送侧）
public:
  uint32_t next(ClipboardID lane);              // 从 1 单调递增
  uint32_t current(ClipboardID lane) const;
  void adopt(ClipboardID lane, uint32_t seq);   // 本地 seq = max(local, seq)
};
class ClipboardSequenceValidator { // 接收侧
public:
  bool accept(ClipboardID lane, uint32_t seq);  // (int32_t)(seq - last) > 0 才接受并更新 last
  void reset();
};
```

- 统一 `ServerProxy`（client core）与 `ClientProxy1_6`（server core）的 CLCH/CLBF/CCLP/CCLP-relay 的 seq 来源；删除 `++m_clipboardSeqNum` / `++m_outboundClipSeq[id]` 散落自增。
- 接收侧校验：`ServerProxy::recvClipboardChanged`、`onClipboardDataReceived`、`ClientProxy1_6::recvClipboardChanged`、`applyReceivedClipboard`；旧/重复 seq → 丢弃并 `LOG_DEBUG`。
- CLBF 的 seq 必须等于 `m_stagedSend[lane]->seq`，不等丢弃。

### 2.4 `ClipboardChangeNotifier` — `deskflow/clipboard/ClipboardChangeNotifier.h/.cpp`

```cpp
class ClipboardChangeNotifier {
public:
  explicit ClipboardChangeNotifier(uint32_t windowMs = 200, Clock clock = steadyClock);
  bool shouldNotify(ClipboardID lane, uint32_t seq); // 同 (lane, seq) 窗内第二次 → false
  void reset();
};
```
- 挂在 `ServerProxy::onClipboardChanged/relayClipboardMarshalled` 与 `ClientProxy1_6::setClipboard` 写 CLCH 之前。

---

## 3. 协议与握手变更（CT-2.6）

| 变更 | 规则 |
|---|---|
| **CDPT 双向能力宣告** | 服务端：握手完成后（peer minor ≥ 10 且本机数据监听已开）发 `CDPT <dataPort>`（现状保留）。客户端：helloBack 后（server minor ≥ 10）发 `CDPT 0`（支持但无监听）或自身端口。服务端在 `ClientProxy1_6::parseMessage` 新增 `CDPT` 分支记录 `m_peerAdvertisedDataPort` 并置 `m_peerSupportsDataChannel=true` |
| **启用判定** | `clipboardDataChannelEnabled() = m_peerSupportsDataChannel && localDataChannelEnabled()`；**删除** `m_peerProtocolMinor >= 10` 判定（minor 仅用于决定「能不能发 CDPT」这条线格式） |
| **数据通道安全** | 数据会话安全级别 = 所属控制连接安全级别（TLS 则 `PeerAuth`），删除独立 `useTls` 开关；控制是明文时才允许明文 |
| **数据通道帧**（CT-3） | 会话 ready 后 4 字节 code 多路复用：`DCLP` → 剪贴板装配；`FCHK`/`FFIN`/`FCAN` → 文件块；其余 → 断开并记日志 |
| **旧 peer** | 未收到 CDPT → `clipboardDataChannelEnabled()==false` → 走既有控制连接 DCLP 路径（legacy） |

---

## 4. 工作包

### CT-2.5 回声闸门 · 单航班 · 序号 · 合并 · 会话重建（P0）

**改动文件**：新增 §2 四个领域对象 + 单测；`Client.{h,cpp}`、`ServerProxy.{h,cpp}`、`ClientProxy1_6.{h,cpp}`、`ClipboardDataSession.{h,cpp}`、`ClipboardSender.{h,cpp}`、`ClipboardDataListener.cpp`、`Server.cpp`、`ClipboardOrchestratorGrab.cpp`、`ClipboardOrchestratorContentChanged.cpp`、`IClipboardHost.h`（暴露 echo policy）、`OSXComputer.mm`/`MSWindowsClipboard.cpp`（如需平台标志）。

**行为规格**
1. 回声：见 §2.1。验收日志：接收侧出现 `clipboard echo suppressed`，且 0.5s 内无反向 CLCH/CCLP。
2. 单航班：见 §2.2。in-flight 期间新 CLBF 不丢，完成后续发最新一条。
3. 序号：见 §2.3。
4. 合并：见 §2.4。
5. 会话重建：`ClipboardDataSession` 增加 `setOnClosed(std::function<void()>)`（`close()` 只触发一次）；`close()` 不再在 handler 内 `delete m_stream`，改为 `m_stream->close()` + 置空、由析构 `delete`；owner 在 `onClosed` 回调里通过事件队列异步删会话：
   - Server：`Server::dropClipboardDataSession(peerName, session*)` 仅当指针匹配才 erase；pending CLBF 保留，下次 adopt 由 `retryPendingClipboardDataFetch` 续发。
   - Client：`resetClipboardDataSession()` + 退避重拨 `500/1000/2000ms`（最多 3 次，ready 后清零）；`ensureClipboardDataSession()` 在 CLCH 到达且会话空/未 ready 时触发。
6. `ClipboardDataSession` 的 `m_maxReceiveBytes` 改用 `Server::getMaximumClipboardSizeBytes()` 同源配置，删除硬编码 32MB。

**单测**：`ClipboardTransferGateTests`（在飞覆盖/续发/清空）、`ClipboardSequenceTests`（单调/回绕/旧包丢弃）、`ClipboardChangeNotifierTests`（200ms 窗）、`TimeWindowEchoPolicyTests`（窗内抑制/窗后放行/本地 grab 清除）。

**commit**：`fix(clipboard): CT-2.5 echo gate, per-lane transfer gate, seq and session rebuild`

---

### CT-2.6 能力位 · 数据通道强制 TLS · 监听器硬化 · 文档登记（P1）

**改动文件**：`ProtocolTypes.{h,cpp}`（如需注释/新常量）、`ClientProxyUnknown.cpp`、`ClientProxy1_6.{h,cpp}`、`BaseClientProxy.{h,cpp}`、`ServerProxy.{h,cpp}`、`Client.{h,cpp}`、`ClipboardDataSession.cpp`、`ClipboardDataListener.{h,cpp}`、`ServerApp.cpp`、`docs/design/CLIPBOARD_AND_DATA_TRANSPORT.md`、`docs/dev/protocol_reference.md`、`docs/design/MESH_DEVELOPMENT_TRACKER.md`。

**行为规格**
1. CDPT 双向 + `clipboardDataChannelEnabled()` 新判定（§3）；客户端 helloBack 后发 CDPT 的条件：server minor ≥ 10 且本机支持 CT。
2. `ClipboardDataSession::connectClient` 去掉独立 `useTls`：入参改为控制连接安全级别（或 `bool controlIsTls` 由控制连接派生），日志打印实际安全级别；控制为 TLS 时数据通道必须 `PeerAuth`。
3. `ClipboardDataListener`：`PacketStreamFilter(m_events, socket, true)` 接管 socket，删除 `m_clientSockets`；accept→CDPN 超时 5s 未就绪自动关；`m_sessions` 上限 8（超限拒绝并日志）；`stop()` 与 `close()` 走事件队列异步删，禁止在 handler 栈内析构。
4. 文档：`CLIPBOARD_AND_DATA_TRANSPORT.md` §3.1 表补 CDPT/CDPN/CDPO；§2 改「控制连接 CDPT 宣告 dataPort」；§3.4 统一为「数据会话由 client core dial 对端 dataPort、server core accept；mesh-outbound 同样可 dial」；`protocol_reference.md` 登记 CDPT/CLCH/CLBF/CDPN/CDPO（含方向、格式、版本）；Tracker 更新 CT 行。

**commit**：`feat(clipboard): CT-2.6 explicit CDPT capability, mandatory TLS and listener hardening`

---

### CT-4 mesh 单路径（P1）

**前置确认**（先做，写入 commit message 或日志证据）：对称 mesh 下同一对 peer 是否存在双向控制连接（两端各有 ClientProxy + ServerProxy）。用日志 `client "X" has connected` / `created proxy for client` 判定。
- **存在双向** → 删除 `ClipboardOrchestratorContentChanged.cpp:156` 的 `meshRelayPrimaryEagerClipboardFromJoiner` 调用、`MeshOutboundClipboardRelay.{h,cpp}` 中该函数及 IPC handler、`Client::relayEagerClipboardToAuthority`、`ClientApp.cpp:298` 调用、`ServerProxy::relayClipboardMarshalled`/`relayGrabClipboard`（如无其它调用者）。
- **只有单向** → 保留 relay 但**去载荷化**：IPC 只传 `(id, seq)` 通知；authority 收到后经 CLCH/CLBF 从 joiner server core 暂存拉取（数据通道）。

**arch-lint**：新增规则——`ClientProxy1_6.cpp`/`ServerProxy.cpp` 中 `sendClipboard(`/`kMsgDClipboard` 写控制流只允许出现在 `clipboardDataChannelEnabled()==false` 的 legacy 分支；`ClipboardOrchestrator*` 与 `ipc/` 禁止出现 `kMsgDClipboard`。allowlist 只放既有 legacy 行。

**commit**：`refactor(clipboard): CT-4 single authoritative clipboard path; lint forbids control-channel DCLP`

---

### CT-3 文件块迁数据面（P1）

**改动**：`ClipboardDataSession` 帧多路复用（§3）；`sendFileChunk/sendFileFinish/sendFileCancel` 新方法；`ClientProxy1_6.cpp:244-263`、`ServerProxy1_9.cpp:193/228/428/473` 的发送路由改为 `enabled ? session->sendFile* : getStream()`；接收侧 `ClientProxy1_6::parseMessage` 的 FCHK/FFIN/FCAN 分支与 `ServerProxy1_9.cpp:103-110` 同样按 enabled 分流（数据会话解析后回调到既有 `onFileClipboardChunk/Finish/Cancel`）；控制连接保留 legacy 分支。
- COFR/CFET 仍在控制连接（不变）。
- 帧原子性：`ProtocolUtil::writef` 整帧写入，文件块与 DCLP 可交错；但同 lane 剪贴板单航班仍由 gate 保证。
- 验收：A1–A15 文件子集回归；日志文件块出现在数据会话（`clipboard data: FCHK`），控制连接无 FCHK。

**commit**：`feat(clipboard): CT-3 file chunks over data channel (FCHK/FFIN/FCAN), control keeps COFR/CFET`

---

### CT-5 旧 peer 降级与设置项（P2）

**设置**（`Settings.cpp`）：
- `clipboard/legacyControlFallback`（bool，默认 true）：未宣告 CDPT 的 peer 仍走控制连接 DCLP（deprecated，日志 `clipboard legacy control DCLP`）。
- `clipboard/requireDataChannel`（bool，默认 false）：为 true 时不向未宣告 CDPT 的 peer 同步剪贴板（日志 `clipboard skipped: peer lacks data channel`）。
- 两者互斥校验：`requireDataChannel=true` 时忽略 fallback。
- 验收：模拟 minor 9 peer（单测/本地旧版）→ fallback 默认生效；requireDataChannel 打开后无剪贴板流量。

**commit**：`feat(clipboard): CT-5 legacy peer fallback settings and require-data-channel gate`

---

## 5. 兼容矩阵

| peer | 本机 | 行为 |
|---|---|---|
| 新（宣告 CDPT） | 新 | CLCH/CLBF + 数据通道 DCLP/FCHK |
| 旧（无 CDPT） | 新 | 控制连接 DCLP/FCHK（legacy，受 CT-5 设置控制） |
| 新 | 旧 | 旧端不发 CDPT → 本机按 legacy 走控制连接（旧端能解析） |

## 6. 总验收（真机 + 单测）

1. `bash tools/ai/arch-lint.sh && bash tools/ai/pro-test.sh` 全绿（每包）。
2. Mac↔Win 各复制文本/图片一次：各 1 条 CLCH、1 次 CLBF、1 条数据会话 DCLP，无回声 grab、无控制连接 DCLP。
3. 复制风暴：连续快速复制 10 次（间隔 100ms）→ 数据会话在飞时 latestPending 生效，最终一致；无 `invalid message`、无断线。
4. 断线自愈：kill 24802 监听 → 3s 内重拨/降级，恢复后一次复制成功。
5. 文件：复制文件/拖拽 → FCHK/FFIN 走数据通道，进度/校验通过，控制连接无 FCHK。
6. 旧 peer：控制连接 DCLP 路径仍通（fallback 开）；`requireDataChannel` 开时明确日志跳过。
