# 主界面与连接域 — 插件化架构

版本：**1.1** · 2026-12-18  
真源：**`USER_GOALS.md` + `docs/architecture/PRO_TARGET_ARCHITECTURE.md`**（本文为实现对照，非编码闸门）

---

## 1. 原则

| 原则 | 在本项目的含义 |
|------|----------------|
| **DDD** | GUI 只做**表现与用例编排**；配对、发现、拓扑、连接状态属于 **Connection / Topology 限界上下文**，经**端口**访问 core |
| **策略模式** | 配对方式、发现传输、hub 选举（对称 mesh）用 **接口 + 运行时策略**；未到期前可 Stub |
| **插件化（Phase 1–3 静态）** | `registerXxx()` 注册 **模块工厂**；新增实现 = **新类 + 一行注册**，**不改** MainWindow 业务 if/else |
| **禁止** | 在 `MainWindow.cpp` 写死 IP、密钥算法、UDP 端口逻辑；在 UI 层 `#ifdef` 平台配对 |

与剪贴板域对齐：`.cursor/skills/deskflow-pro-development/SKILL.md` §3–4。

---

## 2. 限界上下文与分层

```mermaid
flowchart TB
  subgraph presentation["表现层 Qt"]
    MW["MainWindow\n连接态仪表盘"]
    SL["ScreenLayoutDialog\nComputerSetupView 升级版"]
    PW["PairingWizardDialog\n长密钥"]
  end
  subgraph application["应用层 GUI"]
    UC_CONN["ConnectionDashboardUseCase"]
    UC_LAYOUT["TopologyEditUseCase"]
    UC_PAIR["PairingUseCase"]
  end
  subgraph ports["端口"]
    IConn["IConnectionStatusPort"]
    ITopo["ITopologyPort"]
    IPair["IPairingPort"]
    IDisc["IDiscoveryTransport"]
    ITheme["IUiThemePort"]
  end
  subgraph adapters["适配器"]
    CoreIpc["CoreIpcConnectionAdapter"]
    SrvCfg["ServerConfigTopologyAdapter"]
    PairMwB["LongKeyPairingAdapter"]
    DiscUdp["Udp24801DiscoveryAdapter"]
    ThemePro["ProBrandThemeAdapter"]
  end
  MW --> UC_CONN
  SL --> UC_LAYOUT
  PW --> UC_PAIR
  UC_CONN --> IConn
  UC_LAYOUT --> ITopo
  UC_PAIR --> IPair
  UC_CONN --> IDisc
  MW --> ITheme
  IConn --> CoreIpc
  ITopo --> SrvCfg
  IPair --> PairMwB
  IDisc --> DiscUdp
  ITheme --> ThemePro
```

---

## 3. 策略与可替换实现

### 3.1 配对 `IPairingStrategy`

| 实现 | 说明 | 状态 |
|------|------|------|
| `LongKeyPairingStrategy` | 生成/校验长密钥 + 主机名（**冻结默认**） | **UI-2 已实现（GUI；core 校验 Phase 3a）** |
| `StubPairingStrategy` | 仅手动地址，开发/降级 | 已有行为等价 |

注册：`PairingModuleRegistry::registerModule(...)`（与 `PlatformClipboardModuleRegistry` 同模式）。

### 3.2 发现 `IDiscoveryTransport`

| 实现 | 说明 |
|------|------|
| `Udp24801DiscoveryTransport` | 沿用 `deskflow::discovery` |
| `MdnsDiscoveryTransport` | 可选后续插件 |
| `NullDiscoveryTransport` | 仅配置地址 |

### 3.3 拓扑 `ITopologyStore`

| 实现 | 说明 |
|------|------|
| `ServerConfigTopologyStore` | 读写现有 server config / `ComputerSetupView` |
| 未来 `LayoutProfileStore` | 多套布局（ShareMouse profiles） |

### 3.4 主题 `IUiThemePort`

| 实现 | 说明 |
|------|------|
| `ProBrandTheme` | **冻结**：`#2563EB`、`#F8FAFC`、圆角 8px（`docs/design/prototypes/visual-compare.html` 右栏） |
| `SystemNativeTheme` | 保留类，非默认 |

应用点：`MainWindow`、`ScreenLayoutDialog`、配对向导 — 统一 `applyTheme(QWidget*)`，**不散落 QSS 字符串**。

### 3.5 对称连接 `IMeshConnectionStrategy`（Phase 3b）

| 实现 | strategyId | 说明 |
|------|------------|------|
| `SymmetricListenAndDialStrategy` | `symmetric-listen-dial` | 每台 24800 listen + 对组内 peer outbound（默认） |
| `StarHubStrategy`（经 Registry 包装） | `star-hub` | 单 hub listen + 非 hub outbound（降级） |

注册：`MeshConnectionStrategyRegistry`（与 `PairingModuleRegistry` 同型）；计划由 `MeshPlanService` 组装；GUI **`SymmetricMeshUseCase` 不 new 具体策略**。

### 3.6 拓扑 `ITopologyPort`

| 实现 | 说明 |
|------|------|
| `ServerConfigTopologyPort` | `ensurePeerInServerGrid` → `ServerConfig` links（bootstrap，W-02 后接 `ILayoutStore`） |

---

## 4. 界面交付物与 Qt 映射（施工清单）

| 界面 | 效果图 | Qt 目标 | Phase |
|------|--------|---------|-------|
| 主窗连接仪表盘 | `prototypes/main-window-preview.html` | 扩 `MainWindow.ui` + UseCase | **UI-1** |
| 屏幕布局 | `prototypes/screen-layout-preview.html` | `ServerConfigDialog` + `ScreenLayoutPresentation` / `ScreenLayoutUseCase` | **UI-1c** |
| 长密钥配对 | 待补 HTML v1 | 新 `PairingWizardDialog` + `IPairingPort` | **UI-2**（可与 3a 对齐） |
| 品牌 QSS | `visual-compare.html` B | `ProBrandTheme` | **UI-1** |

**UI-1 不得破坏**：现有 Server/Client 配置入口、Core 启停、Phase 1 剪贴板回归。

---

## 5. 业务流程（配对 · 长密钥）

```mermaid
sequenceDiagram
  participant HA as 主机 A GUI
  participant PA as IPairingPort A
  participant HB as 主机 B GUI
  participant PB as IPairingPort B
  HA->>PA: generateGroupKey()
  PA-->>HA: 显示密钥+主机名（可复制）
  HB->>PB: connect(peerHost, pastedKey)
  PB->>PB: verify + derive session trust
  Note over PA,PB: 复用 TLS fingerprint；密钥不进日志
  PB-->>HB: 连接态 → MainWindow
```

---

## 6. 开发顺序（Agent 默认执行，见 `USER_GOALS.md` §6）

1. **UI-1**：`ProBrandTheme` + 主窗布局 +「屏幕布局…」入口（逻辑仍 `ComputerSetupView`）
2. **Phase 1**：`pro-test` / A1–A15（与 UI-1 并行时 UI 不改 wire）
3. **UI-2 / 3a**：`LongKeyPairingStrategy` + 向导 + `IDiscoveryTransport` 增强
4. **3b（as-built）**：`SymmetricListenAndDialStrategy` 规划在 `deskflow/mesh/`；**运行时**由 `SymmetricMeshUseCase` + `MeshOutboundProcess` 执行 listen+dial；`MeshOrchestrator` 迁入 core 为后续收敛项。

---

## 7. 验收

- [ ] 无新增「写死」配对/发现逻辑于 `MainWindow.cpp`（仅信号槽到 UseCase）
- [ ] 单元测试可注入 `StubPairingStrategy` / `NullDiscoveryTransport`
- [ ] 主题切换仅换 `IUiThemePort` 实现
- [ ] 效果图与冻结 token 一致（目视对照 HTML B）