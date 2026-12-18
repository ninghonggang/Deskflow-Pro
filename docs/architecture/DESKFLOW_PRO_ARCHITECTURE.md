# Deskflow-Pro 架构草案

状态：**草案**（2026-12-16）  
目的：在**不破坏** Deskflow-TIS 稳定使用线（[ninghonggang/deskflow](https://github.com/ninghonggang/deskflow) `feature/clipboard-images` + 本机 `/Applications/Deskflow-TIS.app`）的前提下，为可扩展剪贴板/多平台能力定义目标架构与演进路径。

---

## 1. 两条产品线关系

```mermaid
flowchart LR
  subgraph stable["稳定线 ninghonggang/deskflow"]
    TIS["Deskflow-TIS.app\nMac Server ↔ Win Client\n文件懒传已验收"]
    BR["分支 feature/clipboard-images\n构建 build-clipboard/"]
    TIS --> BR
  end

  subgraph pro["实验/演进线 Deskflow-Pro"]
    PRO["Deskflow-Pro 源码树\n独立 .git / 独立构建目录"]
    ARCH["端口 + 能力注册\n插件化演进"]
    PRO --> ARCH
  end

  stable -.->|"基线快照"| pro
  stable -."x 不在此仓库改 TIS 部署".- TIS
```

| 维度 | 稳定线 fork | Deskflow-Pro |
|------|----------------|--------------|
| 远程 | `github.com/ninghonggang/deskflow` | `github.com/ninghonggang/Deskflow-Pro` |
| 用途 | 日常 Mac↔Win 文件/文本/图片 | 架构重构、Linux 文件、多机、插件化 |
| 构建 | `build-clipboard/` | 建议 `build-pro/` |
| 安装包 | `Deskflow-TIS.app` | 未来 `Deskflow-Pro.app`（独立 Bundle ID） |

---

## 2. 现状架构（As-Is）

```mermaid
flowchart TB
  subgraph app["应用进程 GUI + Core"]
    ServerApp["ServerApp / ClientApp"]
    ServerApp --> createComputer["createComputer()\n#if WIN32 / __APPLE__ / X11 / Ei"]
  end

  subgraph orchestration["编排层"]
    Server["Server.cpp"]
    Client["Client.cpp"]
    Proxy["ClientProxy1_6 / 1_9"]
  end

  subgraph domain["领域 / 协议"]
    FileClip["deskflow::fileclip\nCOFR / CFET / lazyFileClipboard()"]
    IClipboard["IClipboard / ClipboardChunk"]
  end

  subgraph platform["平台 Bridge"]
    Computer["Computer → IPlatformComputer"]
    OSX["OSXComputer.mm"]
    Win["MSWindowsComputer"]
    X11["XWindowsComputer / EiComputer\n文件端口默认 false"]
  end

  app --> orchestration
  orchestration --> domain
  orchestration --> Computer
  Computer --> OSX
  Computer --> Win
  Computer --> X11
```

### 2.1 结构性限制（Pro 要解决的）

1. `ClientProxy1_9::fileClipboardSupported()` 只表示协议 ≥1.9，不表示 OS 已实现文件端口。
2. 全局 `lazyFileClipboard()` 与平台能力未解耦。
3. `createComputer()` 编译期 `#if`，非能力注册表。
4. 文件 lazy 分支分散在 Server / Client / 各 OS / `IClipboard`。
5. Server 偏两机拓扑，client↔client 文件中继未建模。

---

## 3. 目标架构（To-Be）

```mermaid
flowchart TB
  subgraph usecases["用例层"]
    SyncClipboard["SyncClipboard（文本/图片 eager）"]
    OfferFileClipboard["OfferFileClipboard"]
    FulfillFileOnPaste["FulfillFileOnPaste"]
  end

  subgraph ports["端口"]
    IFilePort["IClipboardFilePort"]
    ITransport["IFileClipTransport"]
    ICapability["ICapabilityRegistry"]
    IProgress["IFileTransferUI"]
  end

  subgraph domain_pro["领域 Pro"]
    FileSession["FileClipSession"]
    Policy["TransferPolicy"]
  end

  subgraph adapters["适配器"]
    OSXAdp["OSXClipboardFileAdapter"]
    WinAdp["WinClipboardFileAdapter"]
    LinuxAdp["LinuxClipboardFileAdapter"]
    Net19["NetworkClipboard1_9Adapter"]
  end

  usecases --> ports
  ports --> domain_pro
  adapters -.->|implements| ports
  orchestration_pro["ClipboardOrchestrator"] --> usecases
```

macOS `LazyClipboardPhase`（`Normal` / `AwaitingRemotePaste` / `IgnoringOwnPasteboardWrite`）应收拢到 **OSX Adapter**，不泄漏到 `Server.cpp`。

### 3.2 扩展与故障隔离 **[partial]**

**现状（as-built）**：注册表 + `SafeClipboardFilePort` + `Computer::m_fileClipPort` 骨架已接线；模块工厂仍可能桥回 `IPlatformComputer`（见 `ARCH_STATUS.md`）。

**WP-2 完成后应成立**：

- **`PlatformClipboardModuleRegistry`**：Mac / Win / Null 静态模块；工厂返回**真平台适配器**，`Computer` 不再对 `m_computer` 回退文件路径。
- **`SafeClipboardFilePort`**：异常边界完整（WP-3）；失败只记日志，**不拖垮** Server/Client 主路径。
- **`Computer::m_fileClipPort`**：文件剪贴板**唯一**入口；核心只认 `IClipboardFilePort` + 能力位。
- **加新平台**：新增 `IPlatformClipboardModule` + `registerXxxClipboardModule()`，**不改** Orchestrator 用例代码。

接口与豁免清单：**`docs/architecture/ARCH_STATUS.md`**。  
Pro 独立单测：`bash tools/ai/pro-test.sh`；架构守门：`bash tools/ai/arch-lint.sh`（WP-1 起）。

---

## 4. 演进路线图

| Phase | 交付 | 成功标准 |
|-------|------|----------|
| **0** | 独立 GitHub 仓、`build-pro` 约定、本文档 | 稳定线可并行使用 |
| **1** | `IClipboardFilePort` + Orchestrator + CapabilityRegistry | Mac/Win 回归 A1–A15 |
| **2** | Linux 文件 Adapter | 至少一种桌面环境粘贴文件成功 |
| **3** | 多机 mesh：发现、对称角色、输入路由（见 §6） | G1/G2 与 Phase 1/2 **并行**；规格见 `MESH_PRODUCT_SPEC.md` |
| **4** | 可选动态插件 | ABI 评审后再编码 |

---

## 5. 构建与部署隔离

- Pro：**仅** `build-pro/`。
- 稳定线：`build-clipboard/` → `Deskflow-TIS.app`。
- Pro 独立 `CFBundleIdentifier`：`org.deskflow.pro`；显示名 **Deskflow Pro**；数据目录 `~/Library/Deskflow Pro/`（自 TIS 首次启动可迁移）。

---

## 6. 多机拓扑与发现（Pro 设计补充 · 草案）

**产品目标**：2～N 台机器（Mac / Win / 未来 Linux）组成同一 **Deskflow 组**；任意边屏幕布局；**哪台机器的物理键鼠都能控制组内其它屏幕**（与当前「固定一台 Primary + 一台 Server」解耦）。剪贴板/文件 lazy 策略仍服从 `TransferPolicy` + `ICapabilityRegistry`，不因拓扑改变而回退 eager。

### 6.1 现状（Deskflow / Deskflow-Pro As-Is）

| 维度 | 行为 |
|------|------|
| 连接模型 | **星型**：`deskflow-core server` 监听 **TCP 24800**；客户端 outbound 连接 server |
| Primary | 配置里的 **screen 布局 + primary** 决定键鼠**从哪台发出**；不等于「哪台进程是 server」 |
| 发现 | **单向 UDP**：server 在 **24801** 应答；client `findServer()` / mDNS 提示（`ClientApp.cpp`、`ServerDiscovery.h`） |
| 多 server | 上游已支持 **RemoteHost 逗号列表** 轮询（[#3665](https://github.com/deskflow/deskflow/issues/3665) / PR #9355）；**非** mesh，仍是 client→server |
| 双 client 连两 server | 仅 CLI `--new-instance` + 独立配置（[#9643](https://github.com/deskflow/deskflow/issues/9643)），无统一 UI |
| 双向发现诉求 | [#9627](https://github.com/deskflow/deskflow/issues/9627) 讨论 DHCP/多网卡；维护者结论：历代 Synergy 系均为 **server-client**，无真正 bidirectional 模式 |

Pro Phase 3 在 **不破坏 24800 线协议** 的前提下，用 **新编排层** 实现「体验像 MWB / Barrier 全网可用」，底层可仍是一条 logical control plane。

### 6.2 参考：Microsoft Mouse Without Borders（MWB）

来源：[PowerToys MWB](https://learn.microsoft.com/en-us/windows/powertoys/mouse-without-borders)、[社区协议分析](https://github.com/fcelsa/mwbmac/blob/main/docs/analisi.md)。

| 概念 | MWB 做法 | Pro 可借鉴 |
|------|-----------|------------|
| 角色 | **每台同时 listen + connect**（P2P），非单一 server | `DeskflowNode` 恒为 *listener(24800)* + *outbound mesh links* |
| 发现 | **无广播**；用户填 **主机名 + 共享密钥**，布局矩阵拖拽 | **配对码 / QR + 可选 mDNS**（`hostname.local`）补 DHCP；密钥进 Keychain / Credential Manager |
| 通道 | 15100 剪贴板/文件、15101 输入（独立 TCP） | 短期 **复用 24800 多路 client**；长期可拆 **输入优先通道**（类似 MWB 低延迟队列） |
| 布局 | 2D **device layout**（上下左右）；支持 wrap | 延续现有 **server config screens**；增加 **动态成员** 与 **冲突合并** |
| 切换 | 越界 → `MachineSwitched` / `NextMachine` 双向交还 | 扩展 `Server` 边界事件为 **peer 无关** 路由表 |
| 安全 | AES-256-CBC + PBKDF2(security key) | TLS + 现有 fingerprint；组密钥用于 **发现/配对** 层 |

MWB **不要求**「一台永远是 server」：每台都暴露服务并主动拨号 peers。Deskflow-Pro 应用层可对等，**wire 协议可暂保留一个 logical hub**（见 6.4）。

### 6.3 参考：Deskflow 上游与社区

- **多地址 / 漫游**：客户端 `RemoteHost = ip1, ip2, name.local`（已实现）；Pro 应 **默认启用** 并和 `resolve-win-host` 运维脚本对齐。
- **自动发现增强**：在现有 UDP 24801 + Bonjour 上增加 **server 主动 announce**（DHCP 变更后 client 不必重启 — [#9627](https://github.com/deskflow/deskflow/issues/9627) 痛点）。
- **Barrier / Input-Leap**：历史多平台 KVM；无标准 mesh，但 **screen 名 + 相对位置** 模型与 Deskflow 兼容。

### 6.4 目标模型（To-Be · Deskflow-Pro）

```mermaid
flowchart LR
  subgraph group["Deskflow 组（配对后）"]
    A["Node A\nlistener + outbound"]
    B["Node B\nlistener + outbound"]
    C["Node C\nlistener + outbound"]
  end
  A <--> B
  B <--> C
  A <--> C
```

| 组件 | 职责 |
|------|------|
| **`INodeRegistry`** | 组成员、screen 名、能力位、最后一次见到的 **(ip, port, tls fingerprint)** |
| **`IDiscoveryTransport`** | UDP 24801 / mDNS `_deskflow._tcp` / 可选 LAN broadcast（可关） |
| **`IPairingService`** | 一次性 **6 位码** 或密钥交换（对标 MWB New Key + Connect） |
| **`IInputRouter`** | 当前 **active primary**、越界目标、交还本地（对标 `NextMachine`） |
| **`MeshOrchestrator`** | 决定某节点是否本地起 `server`、向谁建 client、与 `ClipboardOrchestrator` 并列 |

**键鼠「哪边都能用」**：任意节点在本地捕获输入时，若光标在 **本机 screen** 则本地注入；越界则按布局把事件送到 **对端 Computer**。**active primary** 随光标所在节点迁移（对标 MWB machine pool），而不是安装时固定 `NhgMacBook` 唯一 primary。

**实现分期**（Phase 3 子阶段）：

1. **3a 发现/配对**：组密钥、mDNS、server 列表双向刷新；仍单 logical server（一台 elected hub）。
2. **3b 对称进程**：每台 `deskflow-core` 同时 server+client；hub 选举（静态配置 → 最低 **stableId** / 手动 pin）；**产品级闭环**见 `docs/design/MESH_PRODUCT_SPEC.md`。
3. **3c 全 mesh 剪贴板中继**：`FileClipSession` 支持 **非 primary 的 client↔client** 路径（架构 §2.1 第 5 点）。

**与 Phase 1 关系**（2026-12-17 修订）：`USER_GOALS.md` G1/G2 **优先**；A1–A15 与 mesh 开发 **并行回归**，不得以 A1–A15 未完成而停止对等键鼠实现。3a 发现/组密钥可增强入组，**不阻塞** G1。

**施工任务清单**：`docs/design/MESH_IMPLEMENTATION_TASKS.md`（Epic M0 连接闭环 → M1 stableId → M2 布局同步）。

### 6.5 非目标（首版 mesh）

- 不完全复刻 MWB 双端口二进制协议（与 Deskflow 24800 生态不兼容）。
- 不默认跨公网裸连（Tailscale / VPN 另论）。
- 不在 Phase 3 前改 GUI 为四机拖拽（可先配置 + 日志验证）。

---

## 7. 参考（稳定线已落地）

- `docs/dev/clipboard_lazy_transfer.md`
- `docs/dev/AI_HANDOVER.md`
- `OSXComputer.mm`、`MSWindowsComputer.cpp`、`Server.cpp`、`FileClipboard.*`

| 日期 | 说明 |
|------|------|
| 2026-12-16 | 初稿 |
| 2026-12-16 | 增加开发规范 skill：`.cursor/skills/deskflow-pro-development/` |
| 2026-12-17 | §6 多机发现 / MWB 参考 / mesh 分期 |
| 2026-12-18 | 章节重排（§5 构建 → §6 mesh）；§3.2 标 partial；链接 `ARCH_STATUS.md` |

---

## 8. 开发规范（Agent / 人工）

- **仓库边界**：见 `AGENTS.md` — 默认只改 Deskflow-Pro，不改稳定线 `ninghonggang/deskflow`。
- **DDD + 策略 + 静态插件**：`.cursor/skills/deskflow-pro-development/SKILL.md`；模式详解见同目录 `reference.md`。
- **Phase 1 实施顺序**：见 `reference.md` §5。