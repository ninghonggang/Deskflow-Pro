# Deskflow-Pro 全局规划：ShareMouse 能力语义 × 产品架构

> **读者**：产品 / 架构 / 开发  
> **立场**：**采用 ShareMouse 已验证的「能力语义」与「用户可感知行为」**；**不采用**其线协议格式、端口、进程上帝对象、默认明文与无认证发现。  
> **真源链**：`USER_GOALS.md`（P0）→ 本文（全局）→ `MESH_PRODUCT_SPEC.md`（规格）→ `MESH_IMPLEMENTATION_TASKS.md`（任务）  
> **情报来源**：WorkBuddy `ShareMouse-Intel/FACTS.md`（事实 ID 如 `SM-CMD-014`）；**运行时零依赖**逆向产物。

---

## 1. 总原则：抄什么、不抄什么

| 维度 | ShareMouse（事实） | Deskflow-Pro |
|------|-------------------|--------------|
| **用户价值** | 虚拟大桌面、越界切换、组内平权键鼠（`SM-MON-003`、`SM-FEA-008`） | **G1/G2/G4** — 同一产品定义 |
| **控制通道** | CRLF 文本 40 命令（`SM-PRO-003`） | **Deskflow 二进制消息表** + 1.9 扩展（`protocol_reference.md`） |
| **传输** | TCP 6555 / UDP 1046（`SM-PRO-001/002`） | **控制 24800 + 数据 24802** / UDP **24801**（`USER_GOALS` §3） |
| **安全** | 默认明文（`SM-SEC-001`）、广播无认证（`SM-SEC-002`） | **TLS + 组密钥 + 指纹**（领先，保持） |
| **代码结构** | `AppController` 602 方法（`SM-PIT-007`） | **DDD：领域 / 用例 / 端口 / 适配器**（skill 强制） |
| **显示器** | 391 方法 MonMan 系（`SM-MON-001`） | **领域模型 + 少量适配器**，非 UI 上帝类 |
| **第二数据通道** | 剪贴板/文件单独 TCP（`SM-PRO-005`） | **采纳**：DCLP/FCHK 走 **24802 数据 TLS**；控制连接仅 CLCH/CLBF 等（`CLIPBOARD_AND_DATA_TRANSPORT.md`） |

**结论**：Deskflow-Pro 是 **「ShareMouse 体验 + Deskflow 协议与安全 + 更清晰架构」**，不是协议兼容层。

---

## 2. 全局产品架构（四层）

```mermaid
flowchart TB
  subgraph UX["体验层 · G3/G4/G6"]
    MW[主窗：拓扑/双路连接态/发现]
    SL[屏幕布局页：虚拟大桌面]
    PW[长密钥入组]
  end

  subgraph APP["应用层 · UseCase"]
    SMC[SymmetricMeshUseCase]
    LAY[LayoutSyncUseCase / TopologyEditUseCase]
    CONN[ConnectionDashboardUseCase]
    CLIP[ClipboardOrchestrator]
  end

  subgraph DOMAIN["领域层 · deskflow/mesh + clipboard + host"]
    ORCH[MeshOrchestrator]
    STR[IMeshConnectionStrategy]
    REG[INodeRegistry / ILayoutStore]
    ROUTE[IInputRouter + SwitchCondition]
    ID[IScreenIdentity]
    HOST[IHostStateProvider]
  end

  subgraph RUNTIME["运行时 · Core 进程"]
    SRV[Server 入站 24800]
    OUT[mesh-outbound client]
    PROXY[ClientProxy 1.9]
  end

  subgraph ADAPT["适配器 · platform / net / gui"]
    OSX[OSXScreenIdentity / Computer]
    WIN[MSScreenIdentity / Computer]
    NET[LayoutBroadcast / Discovery UDP]
    IPC[CoreIpcConnectionAdapter]
  end

  UX --> APP
  APP --> DOMAIN
  DOMAIN --> RUNTIME
  RUNTIME --> ADAPT
```

**ShareMouse 的「每台双角色」** 落在 **RUNTIME**：`Server` + `MeshOutboundProcess`（过渡双进程，路线图收敛单进程双角色）。  
**ShareMouse 的「Monitor Manager」** 落在 **DOMAIN + UX（屏幕布局页）**，不是 `MainWindow` 里堆逻辑。

---

## 3. ShareMouse 能力 → 本产品落点（全表）

图例：**✅ 已用语义/已实现** · **🔧 规格已定/开发中** · **📋 规划** · **⛔ 故意不做** · **— Deskflow 更优已有**

| ShareMouse | 事实 ID | 能力语义 | Deskflow 技术方案 | 代码/文档落点 | 状态 |
|------------|---------|----------|-------------------|---------------|------|
| 虚拟大桌面 | `SM-MON-003` | 多机显示器拼成一张桌面 | `ScreenLayout` + `ServerConfig` 编译；权威推送 | `MESH_PRODUCT_SPEC` W-02；`MeshLayoutUseCase`（bootstrap） | 🔧 |
| 稳定屏 ID | `SM-CMD-014` `SM-MON-004` | 拔插屏后身份不丢 | `IScreenIdentity` + `kMsgDScreenCatalog` | W-01；`MeshTypes` | 🔧 |
| 越界切换 | `SM-CMD-010` `SM-FEA-008` | 指针过边 → 控制权迁移 | Deskflow **Primary/Secondary** + `Server` switch | `Server.cpp`；`IInputRouter` | ✅ 部分 |
| 对称组网 | `SM-ARCH` 对等 | 每台可 listen + dial | `SymmetricListenAndDialStrategy` + 双 core | `SymmetricMeshUseCase`；`MeshOutboundProcess` | ✅ |
| 布局广播 | `SM-CMD-015`~`019` | 权威改布局 → 组内同步 | `kMsgDLayoutRevision` / `kMsgCLayoutPull` | W-02；`LayoutBroadcastService`（待建） | 🔧 |
| 布局命名 | `SM-CMD-016` | 用户可识别布局名 | `ScreenLayout.displayName` | W-02 | 📋 |
| 自动排布 | `SM-CMD-020` | 按物理位置 autopos | `LayoutAutoArrangeStrategy` | P2 | 📋 |
| 角落/全屏/最大化切换 | `SM-FEA-009`~`011` | 条件切换 | `SwitchCondition` 注册表 | `mesh/input/` | 📋 |
| 强制切换 | `SM-CMD-011` | 绕过条件 | `ForceCondition` | P2 | 📋 |
| Panic 键 | `SM-FEA-013` | 夺回本地控制 | `IPanicKeyHandler` | W-04 | 📋 |
| 主机状态同步 | `SM-FEA-014` | 睡眠/锁屏不注入 | `IHostStateProvider` | W-03 | 📋 |
| 暗色同步 | `SM-CMD-033` `SM-FEA-012` | 组内外观一致 | `kMsgDHostAppearance`（仅广播） | W-05；D-04 | 📋 |
| 键盘布局 | `SM-CMD-032` | 布局同步 | `kMsgDLanguageSynchronisation` | 既有协议 | ✅ |
| 剪贴板 | `SM-FEA-004` `SM-CMD-021/022` | 组内剪贴板 | notify+pull + **数据通道** + lazy file | `CLIPBOARD_AND_DATA_TRANSPORT.md`；Epic **CT** | 🔧 |
| 剪贴板热键 | `SM-FEA-005` | Cmd+V 抓取 | — | D-01 **⛔** | ⛔ |
| 发现 | `SM-FEA-003` UDP | 同网找机器 | UDP **24801** + 组密钥过滤 | `ServerDiscovery`；`IDiscoveryTransport`（规划） | ✅/🔧 |
| 组密码 | `SM-FEA-007` | 工位隔离 | 长密钥 `PairingGroupKey` | `PAIRING_AND_SECURITY.md` | ✅ 领先 |
| TLS | `SM-ENC-006` | 控制通道保密 | TLS 默认 | 既有 core | ✅ 领先 |
| 双 TCP 数据通道 | `SM-PRO-005` | 剪贴板/文件大块 | **24802** + COFR/CFET 信令在 24800 | `CLIPBOARD_AND_DATA_TRANSPORT.md` | 🔧 CT |
| 远控 rc_* | `SM-CMD-035`~`037` | 远程桌面子协议 | — | D-02 **⛔** | ⛔ |
| Ctrl+Alt+Del | `SM-FEA-023` | Win 特殊键 | — | macOS 无；**⛔** | ⛔ |
| 授权/序列号 | `SM-LIC-*` | 商业授权 | 自有组密钥模型 | 不复刻 SM 授权链 | ⛔ |
| peer 更新分发 | `SM-FEA-022` `SM-UPD-007` | 组内升级 | 版本矩阵 + 签名校验安装 | W-06 | 📋 |
| 上帝对象 | `SM-PIT-007` | — | MeshOrchestrator + UseCase | skill | — 不采用 |

---

## 4. 产品级优化支柱（不止修 Bug）

修复连接（Epic M0）只是 **支柱 A 的验收门槛**；整体优化分五柱：

### 支柱 A — 连接与角色（G2）

**ShareMouse 语义**：每台同时「可被连」和「主动连出去」。  
**本产品**：listen + mesh-outbound；UI **入站/出站** 双态。  
**优化方向**：连接代际顶替、版本一致部署、最终单进程双角色。  
**文档**：`MESH_PRODUCT_SPEC` §3.1；`MESH_IMPLEMENTATION_TASKS` M0。

### 支柱 B — 显示器与布局（G4 · ShareMouse 护城河）

**ShareMouse 语义**：`SM-MON-001` 投入最大；11 条布局命令。  
**本产品**：`ScreenLayout` 领域模型 + 权威推送 + 屏幕布局页编辑。  
**优化方向**：stableId → 虚拟 `QRect` → links 自动编译；新成员入组 pull；与 ShareMouse 的 `updatemonitor` **语义对齐**，wire **不对齐**。  
**文档**：W-01/W-02；`screen-layout-preview.html`。

### 支柱 C — 输入与安全感（G1）

**ShareMouse 语义**：switch + 条件 + panic + PC 状态。  
**本产品**：`IInputRouter` + `SwitchCondition` + `IHostStateProvider` + `IPanicKeyHandler`。  
**优化方向**：锁屏/睡眠时硬门闸；用户一键夺回键鼠（默认 Esc）。  
**文档**：Epic M3/M4。

### 支柱 D — 剪贴板与文件（G7）

**ShareMouse 语义**：`clbchanged` / `clbget` + **独立数据 TCP** + 单航班 + 写盘 skip。  
**本产品（2026-12-30 起）**：**照抄上述语义**；线格式仍 Deskflow 二进制；**废止**「DCLP 与键鼠同 24800」及 mesh eager relay 第二路径。  
**优化方向**：Epic **CT**（`CLIPBOARD_AND_DATA_TRANSPORT.md`）→ 再跑 A1–A15 / M5。  
**文档**：`CLIPBOARD_AND_DATA_TRANSPORT.md` + `clipboard_lazy_transfer.md`。

### 支柱 E — 安全与运维（G5/G8）

**ShareMouse 教训**：明文、无认证发现、可重放授权（`SM-SEC-001`~`003`）。  
**本产品**：组密钥、TLS、指纹；发现必须 **同组** 才展示。  
**优化方向**：TLS 产品级不可关；故障树 `AI_HANDOVER` §5.4；跨平台同版本 CI。  
**文档**：`PAIRING_AND_SECURITY.md`；`deskflow-cursor-ops` skill。

---

## 5. 阶段路线图（产品视角）

| 阶段 | 用户可感知结果 | ShareMouse 对齐度 | 主要 Epic |
|------|----------------|-------------------|-----------|
| **R1 可用** | 双机任意侧键鼠越界、剪贴板文本可用 | 核心 switch + 对称连接 | M0 + M5 子集 |
| **R2 像 ShareMouse 排屏** | 改一台布局、全员同步；拔插屏不乱 | `updatemonitor` 语义 | M1 + M2 |
| **R3 成熟 KVM** | 锁屏不误注入、Panic、条件切换 | `SM-FEA-009`~`014` | M3 + M4 |
| **R4 运维增强** | 组内版本可见、可选 peer 分发更新 | `SM-UPD-008` | M6/M7 + W-06 |

**当前焦点**：**MA 架构对齐已完成**（见 `MESH_DEVELOPMENT_TRACKER` §Epic MA）→ **M0 R1 verified** → **M1 → M2**。进度只更新 **TRACKER**。

---

## 6. 与 UI 插件架构的对齐

| UI_PLUGIN 端口 | ShareMouse 对应 UI | 现状 |
|----------------|-------------------|------|
| `IConnectionStatusPort` | 连接/客户端列表 | `CoreProcess` + `ConnectionDashboardUseCase` |
| `ITopologyPort` | Monitor Manager 拓扑 | `ServerConfig` + 预览 HTML；待 **ILayoutStore** |
| `IMeshConnectionStrategy` | 隐含「双角色」 | `MeshConnectionStrategyRegistry` + `SymmetricListenAndDialStrategy` ✅ |
| `ITopologyPort` | Monitor Manager 编辑落库 | `ServerConfigTopologyPort` ✅（bootstrap；W-02 `ILayoutStore`） |
| `IPairingPort` | 组密码 | `LongKeyPairingStrategy` ✅ |
| `IDiscoveryTransport` | UDP 广播 | 24801；组密钥过滤 🔧 |

**禁止**：在 `MainWindow` 实现 `updatemonitor` 解析或显示器 ID 读取（须走 UseCase + 端口）。

---

## 7. 决策固化（避免反复）

| 项 | 选择 |
|----|------|
| 协议 | 扩展 Deskflow 1.9，**不**实现 ShareMouse 40 命令文本表 |
| 布局权威 | 单权威，`stableId` 字典序最小（D-03a） |
| 剪贴板热键 | 不做（D-01） |
| 远控 rc | 不做（D-02） |
| Win 深色 | 只广播（D-04） |
| W-01 握手 | 独立 `kMsgDScreenCatalog`（方案 A） |

---

## 8. 文档索引

```text
MESH_GLOBAL_PLAN.md     ← 本文（全局）
MESH_PRODUCT_SPEC.md    ← 规格与 W-01/W-02
MESH_IMPLEMENTATION_TASKS.md ← 任务与 M0 关门
SHAREMOUSE_PUBLIC_MODEL.md ← 公开行为对照（非逆向）
ShareMouse-Intel/       ← 外部情报（开发机路径，不入库）
```

---

| 日期 | 变更 |
|------|------|
| 2026-12-30 | 采纳 ShareMouse 双 TCP 语义：24800 控制 + 24802 数据；支柱 D / 剪贴板行改为 Epic CT |
| 2026-12-17 | 初版：ShareMouse 能力落点全表 + 五支柱 + R1–R4 |