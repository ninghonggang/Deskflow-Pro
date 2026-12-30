# Deskflow-Pro 目标架构（实施真源 · 一次到位）

> **效力**：与 `docs/design/USER_GOALS.md` 并列；**无「冻结 / Phase 挡编码」**。  
> 本文描述 **To-Be** 边界与接口；遗留 `Server.cpp` / `ClientProxy*` 代码是 **待删待委托的适配层**，不是长期形态。  
> **As-built 对照**：`docs/architecture/ARCH_STATUS.md`（接口状态 + WP 豁免；改接口后同步更新）。  
> **验收**：G1–G8 真机通过 + 各域可单测注入 Stub。

---

## 1. 原则（DDD + 策略 + 静态插件）

| 原则 | 要求 |
|------|------|
| **唯一产品闸门** | `USER_GOALS.md` G1–G8；§4 Out of scope 以外 **不得**用矩阵/草案/「已冻结」停步 |
| **限界上下文** | **Connection**、**Layout**、**Input**、**Clipboard** 四域 **禁止**互相 include 平台头文件 / 直接读 wire 魔术字节 |
| **六边形** | 用例/Orchestrator → **端口接口** → 适配器；适配器 **不得** 回调 `MainWindow` / `Server` 私有状态 |
| **策略模式** | 连接计划、握手扩展、发现传输、文件传输、文图同步、平台剪贴板 — **运行时或编译期可替换** |
| **静态插件** | `registerXxxModule()` 注册表；**首期不 dlopen**（与 USER_GOALS §4 一致） |
| **防腐层** | `ClientProxy*` / `ServerProxy*` 逐步变为 **仅** `IWireCodec` 实现，业务不进 Proxy |

---

## 2. 限界上下文与接口目录（目标包结构）

```
src/lib/deskflow/
  connection/          # 连接 + TLS + Barrier 握手（与布局/剪贴板无关）
  discovery/           # 从 ServerDiscovery 迁入：IDiscoveryTransport
  layout/              # 从 mesh 布局迁入：ILayoutStore、ILayoutCompiler → ServerConfig
  input/               # 鼠键路由（mesh/input + IInputRouter 收敛到此）
  clipboard/
    text/              # INonFileClipboardSync（纯文本）
    image/             # IClipboardImageSync（位图/多格式，可与 text 同实现类不同策略）
    file/              # 现有 IClipboardFilePort、IFileClipTransport（不合并进 text）
  mesh/                # 组编排：INodeRegistry、IMeshConnectionStrategy、MeshPlanService（保留）
  pairing/             # 组密钥、IPairingValidator（core 侧）
```

GUI：`src/lib/gui/usecases/*` **只**调应用服务；`ports/*` 注入 core 适配器。

---

## 3. 接口清单（你必须的「独立接口 + 多实现」）

### 3.1 Connection（连接 + 握手）

| 端口 | 职责 | 实现（首期） | 实现（可扩展） |
|------|------|--------------|----------------|
| `IMeshConnectionStrategy` | listen + dial 计划 | `SymmetricListenAndDialStrategy` | `StarHubStrategy` |
| `ITlsPeerAuthenticator` | 指纹库校验、IPC 上报 | `SecureSocket` 抽出 | 测试 `AcceptAllTls` |
| `IPeerHandshake` | Hello/HelloBack 后 **Barrier 侧**会话建立（含 DSCA/LPUL 等 mesh 扩展） | `Barrier19PeerHandshake` | `Barrier18PeerHandshake` |
| `IConnectionSessionFactory` | 从 `IStream` 创建已握手 `IClientSession` / 交给 Server | `BarrierConnectionSessionFactory` | — |
| `IMeshOutboundLauncher` | 出站进程/实例策略（GUI 侧可保留 `MeshOutboundProcess` 为适配器） | 现有 | 单进程双角色 |

**禁止**：在 `ClientProxyUnknown::handleData` 内长期堆放 mesh 特例；**必须**委托 `IPeerHandshake`。

### 3.2 Layout（屏幕布局）

| 端口 | 职责 | 实现 |
|------|------|------|
| `ILayoutStore` | 权威布局 JSON、revision | `SettingsLayoutStore` |
| `ILayoutCompiler` | `ScreenLayout` → `ServerConfig` links/grid | `ServerConfigLayoutCompiler`（从 `LayoutSyncUseCase` 提纯） |
| `ITopologyPort` | GUI：ensure peer 在网格 | `ServerConfigTopologyPort` |
| `ILayoutBroadcast` | DLRV / LPUL 线消息 | `LayoutBroadcastService` |

### 3.3 Input（鼠标键盘）

| 端口 | 职责 | 实现 |
|------|------|------|
| `IInputRouter` | active primary、越界目标 | `LocalInputRouter` + `MeshRuntime` |
| `ISwitchCondition` | 越界条件策略 | `SwitchConditionRegistry` |
| `IPlatformInputSink` | 注入事件到 OS | `*Computer` 薄委托 |

**禁止**：`Server.cpp` 新增与 mesh 相关的长 `if` 链；走注册表。

### 3.4 Clipboard（文字 / 图片 / 文件 分路）

| 端口 | 职责 | 实现 |
|------|------|------|
| `INonFileClipboardSync` | 文本（+ 可选 RTF/HTML）eager | `BarrierClipboardTextSync`（从 `IClipboard` + Proxy 抽出） |
| `IClipboardImageSync` | 位图跨机 | `BarrierClipboardImageSync` |
| `IClipboardFilePort` | 文件 lazy/promise、OS 粘贴 | Mac/Win/`NullClipboardModule` |
| `IFileClipTransport` | COFR/CFET vs 1.8 eager | Lazy / Eager 策略 |
| `ICapabilityRegistry` | 按 peer 能力选策略 | 现有 |
| `ClipboardOrchestrator` | **唯一**剪贴板用例入口 | Server/Client **只调 Orchestrator** |

**禁止**：`Server.cpp` 内同时判断 lazy、1.9、平台宏；**禁止**文件逻辑进 `INonFileClipboardSync`。

#### 3.4.1 三路隔离硬约束（2026-12-24 补 · 根治「改一个坏一片」）

背景：`ARCH_REVIEW_2026-12-24.md` 实证，代码里文本/图片/文件共用同一个 `Clipboard` 槽位、同一个 `ServerClipboardSlot`、同一个 57 虚函数 `IClipboardHost` 与同步 `FilePromiseFetch`，导致连接/粘贴/文件/图片的修改沿共享状态级联传导。下列约束为**强制**，与 `docs/dev/clipboard_lazy_transfer.md` §0 决策 3 一致：

| 约束 | 要求 | 反例（禁止） |
|------|------|--------------|
| **独立数据模型** | 文本、图片、文件三路各自拥有 marshall/unmarshall 与槽位状态，互不覆盖 | `IClipboard.h` 一个 `Format` 枚举 + `Clipboard::m_data[TotalFormats]` 一槽装全格式；`ServerClipboardSlot` 三路共用 |
| **独立端口与实现** | `INonFileClipboardSync`（文本）、`IClipboardImageSync`（图片）、`IClipboardFilePort`（文件）三条独立端口，各有独立实现 | `using IClipboardImageSync = INonFileClipboardSync;`；`BarrierClipboardImageSync::pushToActive` 转发 `BarrierClipboardTextSync` |
| **独立序号与所有权** | 三路各自编号与所有权状态，一路的内容变更/清空/grab 不得推进或重置另两路的 seq | `clipboardSeqNum` 三路共用；一次 `onClipboardContentChanged` 同时清空全格式与全部 `fileOffer*` |
| **独立开关与故障域** | 三路各有启用开关与失败通知；一路失败/超限/被拒不影响另两路 | `Server::syncClipboards` 中 `syncClipboardFileOffer(id)` 命中即 `continue` 跳过 eager 文本/图片 |
| **独立同步入口** | `Server::syncClipboards` 拆为三路独立调用，任一路的同步决策不得跳过另两路 | 文件 offer 与 eager 同步在同一循环内互斥 | 

**端口契约**：文件拉取必须异步 `IFilePromiseProvider::fetchAsync`（零 `wait_for`/`pumpOnce`/`sleep`）；文本/图片 eager 同步不得阻塞事件循环。  
**宿主边界**：`IClipboardHost` 57 虚函数按角色拆为 `IClipboardSlotStore`、`IPrimaryTransferPort`、`IPeerClipboardTransport`、`IClipboardPolicyView`、`IClipboardUiPort`，禁止恢复单体肥宿主。  
**验收**：`ARCH_RECTIFY_2026-12-22.md` §5 G5 + 三路故障隔离专项（人为禁用/失败一路，另两路仍双向可用）；执行单 `docs/dev/CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md`。

**As-built 进度（勿与 To-Be 混淆）**：`CLIPBOARD_PHASE1_STATUS.md`（基线与 §3.4.1 met/partial 对照）。  
**OS 约束**：Windows/macOS 仅一块系统剪贴板；To-Be 要求 **逻辑三路 + 平台调用门禁**（file-promise 期不触发 image 延迟渲染、后台读 lane-scoped 等），**不要求**也不可能存在多块 OS 剪贴板。

#### 3.4.2 传输隔离（ShareMouse 数据通道语义 · 2026-12-30）

| 约束 | 要求 | 反例（禁止） |
|------|------|--------------|
| **双 TLS 会话** | 控制 **24800** 与数据 **24802**（可配置）；数据会话同等 TLS+指纹 | 在 24800 上发送大 `DCLP`/`FCHK` 与鼠键混排 |
| **notify + pull** | 控制连接 **CLCH**；对端 **CLBF** 后再开/复用数据会话拉正文 | eager 每次复制在 24800 推全量 DCLP |
| **单航班** | 每 peer 每 lane 同时至多一个数据传输入 | 0.1s 内多轮 grab/sync 风暴 |
| **单路径（mesh）** | 剪贴板数据会话仅经 **server core** 与对端建立 | `meshRelayPrimaryEagerClipboard` 叠 KVM 路径 |

规格与阶段：**`docs/design/CLIPBOARD_AND_DATA_TRANSPORT.md`**（Epic **CT**）。端口：`IClipboardDataSession` / `IClipboardDataSessionFactory` 放 `deskflow/clipboard/transport/`。

### 3.5 Discovery & Pairing

| 端口 | 职责 | 实现 |
|------|------|------|
| `IDiscoveryTransport` | UDP 24801 / mDNS | `UdpDiscoveryClientTransport` / `UdpDiscoveryServerResponder` |
| `IPairingStrategy` (GUI) | 长密钥向导 | `LongKeyPairingStrategy` |
| `IPeerEndpointStore` / `PeerEndpointService` | 对端 host/屏名持久化、ROAM apply | `SettingsPeerEndpointStore` |
| `IMeshGroupConfigSource` | 组网快照 → registry | `SettingsMeshGroupConfigSource` |
| `IMeshRuntimeQuery` | runtime plan / registry（GUI） | `meshRuntimeQuery()` |
| `IMeshOutboundLauncher` (GUI) | 对称 mesh 出站 core 进程 | `MeshOutboundProcessPort` |
| `IGroupMembershipValidator` (core) | `pairing/groupKey` | 待抽至 `pairing/` |

---

## 4. 依赖规则（强制）

```mermaid
flowchart TB
  subgraph app["应用 / GUI UseCase"]
    UC[SymmetricMeshUseCase / LayoutSync / ClipboardOrchestrator]
  end
  subgraph domain["领域端口"]
    P1[connection/*]
    P2[layout/*]
    P3[input/*]
    P4[clipboard/*]
  end
  subgraph adapters["适配器"]
    A1[Barrier* / SecureSocket]
    A2[ServerConfig / Settings]
    A3[*Computer]
    A4[ClientProxy* 线协议]
  end
  UC --> P1 & P2 & P3 & P4
  P1 & P2 & P3 & P4 --> A1 & A2 & A3 & A4
```

---

## 5. 遗留代码处置（不保守）

| 遗留 | 处置 |
|------|------|
| `Server.cpp` / `Client.cpp` 大函数 | 按用例迁到 Orchestrator + 端口；迁完删分支 |
| `ClientProxyUnknown` | 保留为 **传输适配**；握手语义 → `IPeerHandshake` |
| `OSXComputer` / `MSWindowsComputer` 文件剪贴板 | **已**部分模块；剩余 lazy phase **全部**进 `IClipboardFilePort` |
| 双 `deskflow-core` | G2 允许；中期 `IConnectionSessionFactory` 支持单进程双会话 |

---

## 6. 实施顺序（Epic MB，与 G1/G2 并行，不互相阻塞）

1. **MB-C**：`connection/` — `IPeerHandshake` + `Barrier19PeerHandshake` + 单测；`ClientProxyUnknown` 委托。
2. **MB-D**：`discovery/` — `IDiscoveryTransport`；`MeshPeerRediscoveryUseCase` 只依赖端口。
3. **MB-L**：`layout/` — `ILayoutCompiler` 提纯；GUI 不变。
4. **MB-I**：`input/` 包合并 `mesh/input` + `IInputRouter` 公开 API。
5. **MB-CL**：`clipboard/text|image|file` — Orchestrator 三分支；Server/Client 删重复逻辑。
6. **M0/R1**：真机闭环（在 MB-C 握手稳定后优先 verified）。

跟踪：`docs/design/MESH_DEVELOPMENT_TRACKER.md` §Epic MB。

---

## 7. 与旧「冻结」表述的关系

- `UI_PLUGIN_ARCHITECTURE.md`「冻结」= **历史 UI 线框参考**，**不是**编码闸门。
- `README.md` 冻结表 = **索引**；与 USER_GOALS 冲突时 **以 USER_GOALS 为准**。
- Agent：**不得**再对用户说「规范已冻结所以只迁一部分」；应报 **Epic MB-x 未完成** 与 **G1/G2 差什么**。