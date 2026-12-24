# Deskflow-Pro 对称 Mesh 产品规格（ShareMouse 能力对齐）

> **状态**：**实施规格**（2026-12-17，复核后冻结段落）  
> **效力**：在 **G1/G2** 实现细节上补充 `USER_GOALS.md`；与 `USER_GOALS.md` 冲突时以 USER_GOALS 为准。  
> **外部情报**：WorkBuddy `ShareMouse-Intel/`（`FACTS.md`、`GAP-ANALYSIS.md`、`PROTOCOL.md`）仅作能力语义参考；**线协议仍用 Deskflow 24800 + 消息表**，不复刻 ShareMouse CRLF 文本命令。  
> **禁止**：反编译 ShareMouse 安装包写入运行时；闭源逆向不作为产品真源（见 `research/SHAREMOUSE_PUBLIC_MODEL.md`）。

---

## 1. 复核结论（As-Built · 2026-12-17）

### 1.1 已达成的能力

| 项 | 证据 | 对应 G |
|----|------|--------|
| 对称 listen + outbound GUI | `SymmetricMeshUseCase`、`MeshOutboundProcess`（`--new-instance`） | G2 |
| Mesh 计划层 | `MeshOrchestrator`、`MeshOrchestratorTests` | G2 |
| **策略注册表** | `MeshConnectionStrategyRegistry`；`MeshPlanService` | G2 / 治理 |
| **拓扑端口** | `ITopologyPort` / `ServerConfigTopologyPort` | G4 bootstrap |
| Active primary 钩子 | `IInputRouter` / `LocalInputRouter`；`ServerApp` → `notifyActiveScreenFromCore` | G1（部分） |
| 配对与密钥 | `PairingGroupKey`、`symmetricMeshEnabled`、`lastPeerHost` | G5 |
| 主窗双路连接态（Pro） | `ConnectionDashboardUseCase` 入站/出站徽章；`MeshOutboundProcess::peerConnectionChanged` | G3 |
| 入站同名顶替 | `Server::adoptClient` 替换 stale 同屏名连接 | G2 |
| TLS | 现有 Deskflow 握手 | 领先 ShareMouse 明文默认（`SM-SEC-001`） |

任务状态见 **[`MESH_DEVELOPMENT_TRACKER.md`](./MESH_DEVELOPMENT_TRACKER.md)**。

### 1.2 阻断 G1 真机验收的缺口（必须先闭环）

| # | 现象 | 根因（代码/运维） | 严重度 |
|---|------|-------------------|--------|
| B-01 | 两端底栏「等待客户端」、无法跨屏 | **入站**未出现稳定 barrier client（`client "…" has connected`） | P0 |
| B-02 | `a client with name "…" is already connected` 抖动 | 双 core 同名 client；**代码已 screenName 顶替**（M0-4），待 R1 verified；长期靠 M1 stableId | P0→缓解 |
| B-03 | `new client is unresponsive` | TLS 已建立，Hello/HelloBack 或 DINF 链路未完成（握手超时 `ClientProxyUnknown`） | P0 |
| B-04 | mesh-outbound 未启或半瘫 | Mac **GUI/Core 版本不一致** → IPC mismatch；Win **未 deploy** 最新 GUI | P0 |
| B-05 | Win 24800 间歇无 Listen | 运维杀 core、`startCoreWithGui` 缺失、或 GUI stop 主 core | P0 |
| B-06 | 布局不一致仍试图切换 | W-02 `DLRV` + GUI reload 已接；R1 待 verified | P0（跨屏） |

### 1.3 架构债务（须在 R2 前偿还）

| 项 | 状态 | 跟踪 |
|----|------|------|
| `layoutAuthorityScreenName` 未消费 | `done` | M2-4 |
| 拓扑仅 bootstrap（`ITopologyPort`→`ServerConfig`） | `partial` | M2 替换为 `ILayoutStore` |
| 无屏幕 stableId / `kMsgDScreenCatalog` | `todo` | M1 |
| 顶替仅 screenName，非 stableId | `partial` | M1-5 |
| 全局 `LocalInputRouter` 未绑多屏几何 | `todo` | M3-2 |
| GUI 硬编码策略 | **已清** | MA-6（`MeshPlanService`） |

---

## 2. 产品目标（闭环定义）

**G1/G2 产品级可用** = 在 **Mac + Windows 各装同版本 Deskflow-Pro**、**同组密钥**、**布局一致** 前提下：

1. **入站**：每台 Server 日志出现对端屏名 **`has connected`**，且 **长时间不抖落**（无 B-02/B-03 循环）。
2. **出站**：每台 mesh-outbound 日志 **`connected to server`**，UI **「出站已连接」**。
3. **越界**：在 **任意一侧** 桌前，鼠标越过布局邻接边，日志 `switch` / `activeComputer` 变化，对端有输入注入。
4. **剪贴板**：越界成功后 **文本 / 图片 / 文件** 三路双向粘贴不退化（回归 `clipboard_lazy_transfer.md` 子集），且三路故障隔离（改一路不影响另两路，见 `PRO_TARGET_ARCHITECTURE.md` §3.4.1 / `ARCH_REVIEW_2026-12-24.md`）。
5. **可运维**：`pro-mac-start.sh`、`win-deploy.sh`、`logs.sh --errors` 可复现诊断。

首期 **不要求** ShareMouse 全 40 命令；**要求** 上列 5 条在双机稳定复现。

---

## 3. 能力优化清单（相对现状 · 已写入实施范围）

### 3.1 P0 — 连接与运维（Epic M0）

| ID | 优化项 | 设计要点 | 主要落点 |
|----|--------|----------|----------|
| O-01 | **同版本双端部署纪律** | Mac `build-pro` 安装包与 Win `win-deploy` 同源提交；禁止混跑不同 git 前缀 core/gui | `AI_HANDOVER.md`、`pro-deploy.sh` |
| O-02 | **Client 身份与顶替** | screenName 顶替 **done**；stableId 顶替 **M1-5** | `Server.cpp` |
| O-03 | **握手可观测 + 超时诊断** | mesh-out 独立日志级别、GUI 展示「入站/出站」与 StatusBar 一致 | `MeshOutboundProcess`、`StatusBar.cpp`、`ConnectionDashboardUseCase` |
| O-04 | **Win 自启 Core** | `gui/startCoreWithGui=true`；禁用 orphan `deskflowcore` 计划任务（已脚本化） | `deploy-final.ps1` |
| O-05 | **布局一致（过渡）** | 权威机导出 `deskflow-server.conf` links → `sync-mesh-layout.sh` **文档化为验收步骤**，直至 W-02 上线 | `tools/ai/sync-mesh-layout.sh` |

### 3.2 P0 — 协议纪律（Epic M7 · W-07）

| ID | 优化项 | 设计要点 |
|----|--------|----------|
| O-10 | 线协议定宽整数 | 新消息仅用 `qint32`/`quint32`/`quint16`；禁止 wire 层 `long`/`int`/`size_t`（对齐 `SM-PIT-001`） |
| O-11 | 先登记后编码 | `docs/dev/protocol_reference.md` 先于 `ProtocolTypes.*` 变更 |

### 3.3 P1 — 架构与体验

| ID | 优化项 | 设计要点 |
|----|--------|----------|
| O-20 | **消费 layoutAuthority** | 权威节点推送布局（W-02），替代纯本地启发式 |
| O-21 | **SwitchCondition 策略** | 角落/全屏/最大化（ShareMouse `SM-FEA-010/011` 语义） |
| O-22 | **主机状态门闸** | 睡眠/锁屏时 `acceptsRemoteInput() == false`（W-03） |
| O-23 | **Panic 键** | Esc / 可配置，夺回本地 primary（W-04） |
| O-24 | **深色模式广播** | 只广播不代改 Win 系统主题（**D-04 默认 a**） |
| O-25 | 单进程双角色收敛 | 保留 `--new-instance` 过渡，路线图收敛降低 TCC/IPC 成本 |

### 3.4 保持领先（勿退步）

- 组密钥 + TLS + 指纹（`PAIRING_AND_SECURITY.md`）
- `ICapabilityRegistry` 与剪贴板懒传
- DDD：业务不进 `Server.cpp` 深嵌套；新增用 **端口 + Strategy + UseCase**

---

## 4. 功能补充清单（ShareMouse → Deskflow-Pro）

图例：✅已有 · 🔧本期要做 · 📋后续 · ⛔首期不做

| GAP | ShareMouse 参考 | 首期 | 说明 |
|-----|-----------------|------|------|
| G-01 | `SM-CMD-010`~`020` 布局 | 🔧 **W-02** | 最大护城河；用 1.9 消息而非文本行 |
| G-02 | `SM-CMD-014` stableId | 🔧 **W-01** | W-02 前置 |
| G-03 | `SyncPCState_*` | 📋 W-03 | P1 |
| G-04 | `synckbd` | ✅ | 已有 `kMsgDLanguageSynchronisation` |
| G-05 | `godark` | 📋 W-05 | 广播为主 |
| G-06 | `rc_*` | ⛔ **D-02 out of scope** | |
| G-07 | Panic | 📋 W-04 | |
| G-10 | ClbHotkey | ⛔ **D-01 首期不做** | 避免 Cmd+V 冲突 |
| G-13 | 切换条件 | 📋 | `SwitchCondition` |
| G-14~16 | manualswitch / monitorhk / autopos | 📋 | 布局成熟后 |
| G-19~20 | 组密码 / TLS | ✅ | 领先 |

---

## 5. 核心设计（W-01 / W-02 冻结草案）

### 5.1 W-01 屏幕稳定 ID

**端口** — `src/lib/deskflow/mesh/IScreenIdentity.h`：

- `localScreenStableIds()`：本机每块物理屏的稳定 ID 列表。
- `screenNameForStableId(id)`：当前会话映射（拔屏返回空）。
- `virtualGeometryForStableId(id)`：虚拟桌面 `QRect`（逻辑像素）。

**适配器**（仅 platform，禁止泄漏进 `Server.cpp` 业务分支）：

- macOS：`OSXScreenIdentity` — `CGDisplayCreateUUIDFromDisplayID`（规范化 UUID 字符串）。
- Windows：`MSScreenIdentity` — `EnumDisplayDevices` → `DeviceID`（文档化规范化规则）。

**模型扩展**：

- `MeshPeerEndpoint` 增加 `QString stableId`（主机级，可空直到握手）。
- `MeshTypes.h` 后续增加 `ScreenPlacement`（W-02）。

**线协议（推荐 · 待编码前登记）** — **方案 A**（独立消息，不污染 `DINF` 兼容性）：

| 消息 | 方向 | 载荷（定宽 + 长度前缀 UTF-8） |
|------|------|--------------------------------|
| `kMsgDScreenCatalog` | Client → Server（HelloBack 后） | `quint16 n` + n×(`stableId`, `qint32 x,y,w,h`, `quint8 flags`) |
| `kMsgCScreenCatalogAck` | Server → Client | `quint8 accepted` |

- **计算机名**（`computerName`）仍用于 barrier 兼容与 UI；**去重主键**逐步改为 `stableId` + 顶替策略。
- **顶替**：同一 `stableId` 新连接 → 关闭旧 socket，而非 `kMsgEBusy`（修复 B-02）。

**权威选举（对齐 USER_GOALS D-03a）**：

- `layoutAuthorityStableId` = 组内 **stableId 字典序最小** 的节点（迁移期可同时保留 `layoutAuthorityScreenName`）。

### 5.2 W-02 显示器布局数据与同步

**领域模型** — `src/lib/deskflow/mesh/ScreenLayout.h`：

```text
ScreenPlacement { stableId, screenName, QRect virtualRect, primaryAxis, isLocal, kind, hostComputerName }
  - **kind=MeshComputer**: one barrier client per installed Deskflow peer (scales to N computers).
  - **kind=DisplayTile**: physical monitor attached to one host; `hostComputerName` = owning MeshComputer (附属硬件，非 mesh 节点).
ScreenLayout    { layoutId, displayName, QVector<ScreenPlacement>, authorityStableId }
ILayoutStore    { layouts(), upsert(), remove(), applyAuthorityLayout() }
```

#### 5.2.1 DisplayTile 不变量（冻结 · 2026-12-18）

扩展屏 / 物理显示器 **仅作展示与虚拟几何**，**不参与**组内 listen+dial、TLS 会话、barrier `links` 网格、DLRV 投影里的「对等机行」。

| 规则 | 说明 | 落点 |
|------|------|------|
| **D-T-01** | 参与 TCP 传输的屏名集合 = 组内 `MeshComputer`（本机 + 已配对 peer） | `MeshPlanService`、`SymmetricMeshUseCase`、`applyLayoutToConfig` |
| **D-T-02** | `DisplayTile` 只出现在权威 `ScreenLayout` JSON / 布局页预览；`kind=DisplayTile` 不得进入 `meshRow` | `LayoutSyncUseCase`、`LayoutJsonCodec` |
| **D-T-03** | 本机扩展屏登记为 **本机 server 的 alias**；禁止独立 `[computer_<屏名>]` 进入 `Settings::knownComputers()` | `ServerConfig::absorbLocalExtendedScreensIntoServer`、`Settings::removeComputerProfile` |
| **D-T-04** | 主窗拓扑、连接列表只展示 **组内电脑**；扩展屏挂在设备卡片/别名说明，不进「添加设备」 | `authorityMeshComputerNames`、`ScreenLayoutPresentation` |
| **D-T-05** | 对端副屏：仅 catalog + alias（双击电脑 → 别名），不 `addClient` 为新 barrier 客户端 | `PeerMonitorCatalogStore`、`ServerConfigTopologyPort` |

**运行时分工**：键鼠跨机仍走 **每台电脑一个 barrier client**；同机多屏由 **server 别名 + OS 虚拟桌面** 完成，无需为扩展屏再开 mesh-outbound。

#### 5.2.2 布局同步与冲突（冻结 · 2026-12-18）

`ScreenLayout` 携带 **`revision`**、**`modifiedAtUtcMs`**、**`editSource`**（`Default` | `Manual`）。组网连接后通过 **DLRV**（服务器→客户端）与 **LOFR**（客户端回推更优记录）使两端在合并后持有**相同**修订号与时间戳。

| 场景 | 赢家 |
|------|------|
| 一端 `Manual`、一端 `Default` | **Manual** |
| 两端均 `Manual` | **`modifiedAtUtcMs` 更大**（同则 `revision` 更大） |
| 两端均 `Default` | **`revision` 更大**（同则 `modifiedAtUtcMs` 更大） |

**实现**：`MeshLayoutSyncPolicy`、`MeshLayoutSyncApply`；连接时 `publishLayoutRevisionToPeer` 交换本地缓存；用户「应用」布局记为 `Manual` 并 bump revision。

**实现分层**：

| 层 | 职责 |
|----|------|
| `ILayoutStore` | 持久化（首版：`QLayoutStore` → JSON 或复用 `ServerConfig` 投影） |
| `LayoutSyncUseCase`（gui） | 读 IPC/设置，调 `ILayoutStore`，触发 core reload |
| `LayoutBroadcastService`（net 适配） | 收发下列消息，**不含 OS 分支** |

**线协议（1.9 · 登记后实现）**：

| 消息 | 方向 | 语义 |
|------|------|------|
| `kMsgDLayoutRevision` | Authority → all | 全量 `ScreenLayout` + `quint64 revision` |
| `kMsgCLayoutPull` | Joiner → Authority | 请求当前 revision |
| `kMsgCInputSwitchHint` | any → group | 显式切换意图（对应 `SM-CMD-010` 语义，可选首期简化） |

**与 legacy `deskflow-server.conf`**：

- 权威机 **生成** links/grid；非权威机 **应用** 同一拓扑（防腐：layout → `ServerConfig` 编译器，单次入口）。
- `MeshLayoutUseCase::ensurePeerInGrid` 降级为 **无布局缓存时的 bootstrap**，W-02 完成后仅用于首配对。

**切换判定（P1）**：

- `src/lib/deskflow/mesh/input/SwitchCondition.h` + 注册表（`CornerCondition`、`FullScreenCondition`…），`IInputRouter` 询问策略，禁止 `Server` 内 `if` 链。

### 5.2.2 同机双 core 输入仲裁（D-01 · 对称 mesh 过渡态）

每台对等机同时运行 **primary `deskflow-core server`**（`:24800` listen）与 **`mesh-outbound client`**（`--new-instance`，拨号对端 server）。在收敛到单进程双角色之前，必须避免 **本机 outbound 注入** 被 **本机 server** 的本地输入路径当作物理操作（`shouldReclaimPrimaryFromLocalInput` / event tap），以及与 **边界越界** 叠加的 switch↔reclaim 振荡。

| 规则 | 实现要点 |
|------|----------|
| **A·入站 reclaim** | 本机 mesh-outbound 已连接时，GUI 经 IPC（`meshOutboundPeer=1`）置 atomic；**D-01b（§5.2.3）**：mesh 下 **本地物理** 在 `active==remote` **不 reclaim**（转发）；**注入** 在 `active==remote` **须 reclaim**。非 mesh 沿用 legacy 物理 reclaim。 |
| **A·Win 注入** | `LLMHF_INJECTED` 经 hook 传入 `MotionInfo.m_fromInjected`，与 mesh 标志双保险。 |
| **A·注入辨识** | reclaim 仅响应 **本地物理** 事件：macOS `CGEventSourceUnixProcessID`≠本进程；Windows 侧同机注入在过渡期由 outbound 连接态与 hook 纪律兜底。 |
| **边界稳定** | 切换后短窗（`kMeshBorderSwitchGraceMs`）内抑制对端边界立即回跳；reclaim 回本机时 **nudge** 光标离开 jump zone，避免落点贴在右缘（如 3711）触发下一帧越界。 |
| **剪贴板（同源）** | 仅 server core 抓取/广播；outbound `EnableClipboard=false` + `Client::sendClipboard`/`grab` 早退；策略在 `SymmetricMeshUseCase::writeOutboundClientSettings`。**注意**：`5535297` 在 `Client::setOptions` 用本地 `EnableClipboard` 覆盖 server hello 是 D-01 过渡约束，不替代文本/图片/文件三路隔离（`PRO_TARGET_ARCHITECTURE.md` §3.4.1）。 |
| **验收** | 见 `MESH_DEVELOPMENT_TRACKER.md` § **G1 签收标准（D-01）**。 |

#### 5.2.3 输入所有权（D-01b · 交叉态）

D-01 抑制 reclaim 振荡后仍可能出现 **双 server 同时 active 在对方**（对本机隐藏光标、对端注入光标再触发本机越界）。在 `meshOutboundPeer=1` 时，用 **active 是否为 primary** 与 **`localPhysical`（非 `m_fromInjected`）** 组合：

| active | motion / button | 行为 |
|--------|-----------------|------|
| primary | 注入（指针/滚轮/键/按钮） | 指针只更新 `m_x/m_y`，**不**越界 switch；键鼠滚轮 **不** relay 到 `m_active`（修 Win 16:40:47 注入撞边 switch 路径）。 |
| remote | 注入 | **reclaim** 回 primary（nudge 离 jump zone），显示本机光标，让出控制权。 |
| remote | 本地物理 | 维持：**转发**到 remote client（`ForwardToRemote`），**不** reclaim（mesh 下 `onMouseMoveSecondary` 须 fall-through）。 |
| primary | 本地物理 | 维持：本地越界 / switch 逻辑。 |

- **实现**：`deskflow/mesh/input/MeshInputOwnership.{h,cpp}` 纯规则 + `Server.cpp` 接线；`MotionInfo` / `ButtonInfo.m_fromInjected`（macOS `CGEventSourceUnixProcessID`、Win `LLMHF_INJECTED`）。
- **键盘（已接线）**：与按钮/滚轮同一 `shouldRelayKeyToActive`；macOS 用 `CGEventSourceUnixProcessID`≠`getpid()` 标注入；Windows 用 `LLKHF_INJECTED` + `PostThreadMessage` 打包位（Win64：注入标志在 `LPARAM` bit32，低 32 位零扩展 int32，避免与负坐标/负水平滚轮冲突）；`Server.cpp` 键 down/up/repeat 与广播键列表均已门控；mesh 下注入键不 relay。
- **已知限制（macOS）**：`sourcePid != getpid()` 会把**任意**非本进程来源的事件标为注入（含第三方辅助功能/自动化工具注入）。mesh-outbound 已连接且 `active==remote` 时，这类事件会走「远端注入」分支（不 relay / 可能 reclaim），**不会**当作本机物理输入转发；依赖对端 Deskflow 注入 PID 与本机区分时，第三方工具输入在交叉态可能被丢弃。
- **边界 grace**：`kMeshBorderSwitchGraceMs`（200ms）仅抑制 **物理** 撞边后的连环 switch；**不**替代 D-01b 对注入撞边的「仅更新坐标」。`outboundPeerConnected` 不再整体禁用注入 reclaim（D-01a），改为按上表分流。

方案 B（单机单输入源 / 非权威 server 不 grab）保留为收敛单进程前的备选，不在首期替换拓扑。

#### 5.2.4 已实现补强（2026-12-20 · 无新 wire）

| 主题 | 行为 |
|------|------|
| **INSW** | `kMsgCInputSwitchHint`：client `MeshWireHooks` 发送；server `handleClientInputSwitchHint`；本地无目标时 `meshRelayInputSwitchHint` → GUI → mesh-outbound IPC → outbound client。 |
| **Panic** | `Settings::Pairing::MeshPanicKeyId/PressCount/WindowMs`；Esc×N 断 outbound（见 `ConfigurablePanicKeyHandler`）。 |
| **主机状态** | `kMsgDHostState` + 屏保门闸；Mac/Win/X11 前台全屏/最大化探测用于 border switch。 |
| **文件剪贴板** | 落盘前 staging 卷可用空间 ≥ manifest + 64MiB（`fileclip::Sink::open`）。 |

### 5.3 决策记录（GAP §5）

| ID | 决策 | 本产品默认 | 备注 |
|----|------|------------|------|
| D-01 | 剪贴板热键 | **不做** | 与粘贴语义冲突；**同机双 core 仲裁**见 §5.2.2 |
| D-02 | `rc_*` 远控 | **out of scope** | |
| D-03 | 布局权威 | **(a) 单权威** | stableId 字典序最小；见 USER_GOALS §3 |
| D-04 | Win 深色代改 | **(a) 只广播** | |

---

## 6. UI / 可观测性（产品级）

| 表面 | 规则 |
|------|------|
| Pro 连接徽章 | 对称 mesh：**入站状态 · 出站状态**；仅当入站 Connected/Listening **且** 出站已连接时，头部显示「组内对等 · 已连接」 |
| StatusBar | 与徽章一致；Listening 时禁止显示「已连接」类文案 |
| 屏幕布局页 | 权威机可编辑；非权威只读 +「向权威同步」状态（W-02 后） |
| 诊断 | 导出：core 版本、入站 client 列表、出站 `connected to server` 时间戳 |

---

## 7. 验收与回归

| 级别 | 内容 |
|------|------|
| 自动 | `bash tools/ai/pro-test.sh`（含 `MeshOrchestratorTests` + 新增 layout/identity 单测） |
| 双机 M0 | `MESH_IMPLEMENTATION_TASKS.md` → **M0 关门清单** |
| 剪贴板 | 跨屏成功后 Mac↔Win 文本 / 图片 / 文件三路双向；文件 lazy 抽测 + 三路故障隔离专项（`ARCH_RECTIFY_2026-12-22.md` §5 G5） |
| 部署 | `pro-deploy.sh` 或 Mac 本地 + `win-deploy.sh` |

---

## 8. 文档关系

```text
USER_GOALS.md (G1–G8 真源)
    ↓
MESH_GLOBAL_PLAN.md (全局：ShareMouse 语义落点、五支柱、R1–R4)
    ↓
MESH_PRODUCT_SPEC.md (本文 · mesh 闭环与 ShareMouse 对齐)
    ↓
MESH_DEVELOPMENT_TRACKER.md (任务状态真源)
    ↓
MESH_IMPLEMENTATION_TASKS.md (验收口径)
    ↓
docs/dev/protocol_reference.md (新消息登记)
```

---

| 日期 | 变更 |
|------|------|
| 2026-12-17 | 初版：复核 as-built、优化/补充清单、W-01/W-02 冻结草案 |