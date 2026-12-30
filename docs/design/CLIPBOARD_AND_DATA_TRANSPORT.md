# 剪贴板与数据通道架构（ShareMouse 语义 × Deskflow 线协议）

> **效力**：与 `USER_GOALS.md` G7、`PRO_TARGET_ARCHITECTURE.md` §3.4 并列；**取代**各文档中「首期单 24800 传剪贴板正文」「DCLP 与键鼠同流」的旧约定。  
> **情报**：ShareMouse `clbchanged` / `clbget` + 独立数据 TCP（`ShareMouse-Intel/PROTOCOL.md` §3.3、§4）；**不复刻** CRLF 命令表与 6555 端口。  
> **As-built**：正文仍在 24800 混排 + `meshRelayPrimaryEagerClipboard` 双路径 → **待 Epic CT（Clipboard Transport）迁移**。

---

## 1. 为什么要改（问题陈述）

对称 mesh + 在 **控制连接（24800）** 上 eager 推送 `CCLP`/`DCLP`，与键鼠、握手、文件块共用解析状态机，导致：

- 用户 **一次复制** → 多轮 grab/data/sync（含写系统剪贴板回声）；
- 高峰时出现 **`invalid message` → 断线 → 输入被 forceLeave**（鼠标跳回）；
- **mesh-outbound** 与 **KVM client** 两条路径可各传一遍 eager 剪贴板，放大环路。

ShareMouse 已验证的可照搬语义（**不是抄代码结构**）：

| ShareMouse 事实 | Deskflow-Pro 采纳 |
|-----------------|-------------------|
| 控制通道只通知「剪贴板变了」 | 控制连接 **不发** 大块 `DCLP` |
| `clbget` 后 **另开数据 TCP** 拉正文 | **第二条 TLS 会话**（数据通道） |
| `transfer in progress` 丢弃重入 | **单航班** 剪贴板传输 |
| `skipClipboardChange` 写盘不回报 | 平台 + Orchestrator **硬跳过** watcher |
| 每台单进程内的剪贴板故事线 | **每对 peer 仅一条剪贴板数据路径**（禁止 joiner eager relay 叠 KVM） |

---

## 2. 传输拓扑（目标）

```mermaid
flowchart LR
  subgraph A["节点 A"]
    A_ctrl["控制 :24800\n键鼠 · 握手 · 轻量剪贴板信令"]
    A_data["数据 :24802\nDCLP · FCHK 大块"]
  end
  subgraph B["节点 B"]
    B_ctrl["控制 :24800"]
    B_data["数据 :24802"]
  end
  A_ctrl <-->|TLS 指纹| B_ctrl
  A_data <-->|TLS 指纹| B_data
```

| 通道 | 默认端口 | 承载内容 | 不承载 |
|------|----------|----------|--------|
| **控制** | TCP **24800**（现有 listen） | Hello/握手、鼠键、屏幕切换、mesh 布局/主机状态、**剪贴板信令**（所有权/变更通知/拉取请求）、**COFR**（仅元数据，体积小） | **DCLP 正文**、**FCHK/FFIN** 文件块 |
| **数据** | TCP **24802**（每机第二 listen；可配置/可协商） | **DCLP**（文本/图片 eager 正文）、**FCHK/FFIN**（文件 lazy 数据面）、未来拖放大块 | 鼠键、频繁小包 |
| **发现** | UDP **24801** | 同 `USER_GOALS`；Hello/发现报文携带 **dataPort**（`SM-PIT-004`：对端实际端口） | — |

**安全**：数据通道与 24800 **同等 TLS + 指纹**；组密钥/配对模型不变。  
**兼容性**：握手扩展 **Barrier 1.10+（或 1.9 子版本位）** 宣告 `supportsClipboardDataChannel`；对旧 peer **降级**：仍可在 24800 收 DCLP（标记 deprecated，有开关可关）。

---

## 3. 事务模型（对标 ShareMouse，Deskflow 消息）

### 3.1 信令（仅控制连接）

| 阶段 | 方向 | 消息（名称待 `protocol_reference.md` 登记） | 语义 |
|------|------|---------------------------------------------|------|
| 所有权 | 双向 | **CCLP**（保留） | 某 `ClipboardID` 的 owner + seq；**无** 紧跟大 `DCLP` |
| 变更通知 | owner → peers | **CLCH**（*Clipboard CHanged*，新）或组播等价 | 仅「id/seq/格式摘要」；对标 `clbchanged` |
| 拉取请求 | peer → owner | **CLBF**（*Clipboard Fetch*，新） | 对标 `clbget`；携带 id/seq |
| 文件 offer | owner → peer | **COFR**（保留，仍在控制） | 描述符 only；与 lazy 设计一致 |
| 粘贴触发 | peer → owner | **CFET**（保留，仍在控制） | 粘贴时才拉文件块 |

**不再使用**：在控制连接上为 eager 文本/图片发送 **DCLP**（新能力协商成立时）。

### 3.2 数据（仅数据连接）

| 内容 | 消息 | 说明 |
|------|------|------|
| 文本/图片正文 | **DCLP** | 仅在 **CLBF** 之后、单航班内发送；可分块（现有 chunk 机制可保留） |
| 文件块 | **FCHK / FFIN** | **CFET** 仍在控制触发；块走数据通道 |

### 3.3 单航班与回声（必须）

1. **`ClipboardTransferGate`**（领域）：同一 `(peer, lane)` 同时最多一个 in-flight 数据会话；新 **CLBF** 若已有传输 → 忽略（日志对标 `Get clipboard skipped -> transfer in progress`）。
2. **`skipRemoteClipboardEcho`**：对端写入系统剪贴板期间，平台 watcher **不上报** CLCH/CCLP（对标 `skipClipboardChange`）。
3. **idle 同步**：禁止「每条 DCLP 完成」就排队一次全量 `syncClipboards`；改为 **CLCH 合并**（同 owner 同 seq 200ms 内只通知一次）。

### 3.4 对称 mesh 与进程

| 规则 | 说明 |
|------|------|
| **剪贴板权威路径** | 仅 **primary 所在机的 server core（24800 入站侧）** 与对端建立 **剪贴板数据会话**；`mesh-outbound` **不得**再 `meshRelayEagerClipboard` 复制一条 eager 路径 |
| **出站 core** | 维持 `EnableClipboard=false` on outbound client；数据通道由 **server core 统一 accept/dial**（或 GUI UseCase 为每 peer 管理 `IClipboardDataSessionFactory`） |
| **连接方向** | 与 ShareMouse 类似：收到 **CLCH** 的一侧 **主动 dial 对端 dataPort**（或复用已 keep-alive 的数据连接） |

---

## 4. 代码落点（To-Be，禁止堆回 Server.cpp）

| 端口 | 职责 | 目录 |
|------|------|------|
| `IControlWirePort` | 鼠键 + CLCH/CLBF/CCLP/COFR/CFET | 现有 Proxy 逐步瘦身 |
| `IClipboardDataSession` | 第二条 TLS：connect/accept、单航班、DCLP/FCHK 编解码 | `deskflow/clipboard/transport/`（新建） |
| `IClipboardDataSessionFactory` | 按 peer endpoint + dataPort 建会话 | `connection/` 或 `clipboard/transport/` |
| `ClipboardOrchestrator` | 唯一编排：通知/拉取/门闸/三路 lane | 现有；**删除** mesh eager relay 业务入口 |
| `IClipboardEchoPolicy` | skip 窗口、owned-by-deskflow | 平台 `*Computer` 注入 |

**防腐**：`ClientProxy*` / `ServerProxy*` 不得再直接 `sendClipboard` 大块；委托 `IClipboardDataSession`。

---

## 5. 实施阶段（Epic CT）

| 阶段 | 交付 | 验收 |
|------|------|------|
| **CT-1** | 24802 listen + Hello 宣告 `dataPort`；`IClipboardDataSession` 空载 ping | 双机 TLS 数据连接建立，键鼠仍仅 24800 |
| **CT-2** | 文本/图片：**CLCH + CLBF + 数据通道 DCLP**；控制连接停发 eager DCLP（对新 peer） | Mac↔Win 一次复制一次数据事务；日志无 0.1s 内多轮 DCLP on 24800 |
| **CT-3** | 文件：**CFET 在控制，FCHK 走数据**；进度 UI 不变 | A1–A15 子集回归 |
| **CT-4** | 移除 `meshRelayPrimaryEagerClipboardFromJoiner`；arch-lint 禁止控制连接 `kMsgDClipboard` 大块 | 对称 mesh 下仅单路径；无半通剪贴板 relay |
| **CT-5** | 旧 peer 降级 + 设置项「强制数据通道」默认开 | 与 TIS 线混部可配置 |

**与 Phase 1b / MB-CL**：平台三路门禁 **并行**；Epic CT 解决 **传输层**，不等 MB-CL 封口再开 CT-1。

---

## 6. 文档与真源关系

| 文档 | 变更要点 |
|------|----------|
| `USER_GOALS.md` §3 | 双通道：24800 控制 + **24802 数据** |
| `clipboard_lazy_transfer.md` §4.3 | 主方案改为数据通道；单连接降为降级 |
| `MESH_GLOBAL_PLAN.md` §1 / 支柱 D | 采纳 `SM-PRO-005` 语义 |
| `protocol_reference.md` | 登记 CLCH/CLBF、Hello 扩展（实施 CT-1 时改） |

---

## 7. 变更记录

| 日期 | 说明 |
|------|------|
| 2026-12-30 | 用户废止「首期单端口」限制；本文成为剪贴板传输 To-Be 真源 |