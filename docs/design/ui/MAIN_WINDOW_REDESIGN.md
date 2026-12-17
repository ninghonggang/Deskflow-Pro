# 主窗口重设计（MainWindow）

版本：**v1 已冻结** · 2026-12-17  
效果图：`../prototypes/main-window-preview.html`  
实现文件：`src/lib/gui/MainWindow.ui`、`MainWindow.cpp`、`CoreProcess`

---

## 0. 参考来源（按你的要求）

| 参考 | 说明 |
|------|------|
| **Windows 现有配置** | `ServerConfigDialog.ui`（724×609）：`Computers` 页 + `ComputerSetupView` 拖拽网格 + 拖入新电脑/垃圾桶删除 — **屏幕布局的真实现** |
| **ShareMouse** | [Monitor Manager](https://www.sharemouse.com/doc/manage/)：托盘进主页；**拖显示器图标**对齐桌面；[Layout Profiles](https://www.sharemouse.com/doc/manage/profiles/) 多套布局 |
| **效果图** | `docs/design/prototypes/index.html` → 主窗口 + **屏幕布局** 分两页 HTML |

**信息架构建议（待你确认）**：

- **主窗口**：连接状态、本机名、启停 Core、入口按钮「**屏幕布局…**」（打开下行页面，不塞在一个扁条里）。
- **屏幕布局页**：复用/升级 `ComputerSetupView` 交互，视觉向 ShareMouse Monitor Manager 靠拢。

---

## 1. 现状摘要

| 属性 | 现值 |
|------|------|
| 默认尺寸 | 约 **971 × 197**（扁条） |
| 结构 | 本机名 + IP；`groupBox` 内 Server/Client 模式按钮；启停 core |
| 发现 | 状态栏文案 + `ClientApp` 自动发现（core 侧） |
| 痛点 | 多机/拓扑不可视；Server/Client 模式对 Pro「对称组」不友好；信息密度低但 **不理解当前角色** |

### 1.1 保留控件（首期建议保留逻辑，可改布局）

| objectName | 用途 |
|------------|------|
| `lineEditName` / `btnEditName` | Screen 名 |
| `lblIpAddresses` | 本机 IP 列表 |
| `btnConfigureServer` / `btnSaveServerConfig` | Server 配置 |
| `btnConfigureClient` | Client 配置 |
| `btnToggleCore` / `btnRestartCore` | Core 生命周期 |
| `lblNoMode` | 未选模式提示 |

---

## 2. 已冻结方案

**采用**：**主窗连接仪表盘** + **独立「屏幕布局」页**（非扁条塞全部）。  
主窗参考 `prototypes/main-window-preview.html`；布局页参考 `screen-layout-preview.html`。  
配对长密钥见 `PAIRING_AND_SECURITY.md` + `UI_PLUGIN_ARCHITECTURE.md`。

---

## 3. 线框 v0（方案 B — 仅作评审草案）

```text
┌─ Deskflow-Pro ──────────────────────────────── 本机: NhgMacBook  ─┐
│  [● 已连接 2 台]  Primary: 本机   Server: 24800   TLS ✓            │
├──────────────────────────┬────────────────────────────────────────┤
│  屏幕布局 (示意)          │  连接                                   │
│  ┌──────┐                │  • DESKTOP-0J9OKKC  192.168.0.17        │
│  │ Mac  │──────┐         │    client · 延迟 3ms · 剪贴板 1.9       │
│  └──────┘      │         │  • [+ 添加设备]  (Phase 3a 生效)       │
│         ┌──────┴──┐      │                                        │
│         │ Win PC │       │  发现: UDP 24801 / 上次: .17           │
│         └────────┘       │  [重新发现]  [诊断日志]                 │
├──────────────────────────┴────────────────────────────────────────┤
│ [启动 Core] [重启] [停止]   [Server 配置] [Client 配置]   [设置…]  │
└───────────────────────────────────────────────────────────────────┘
```

### 3.1 状态 pill（顶栏）

| 状态 | 文案 | 颜色语义 |
|------|------|----------|
| disconnected | 未连接 | 灰 |
| connecting | 连接中… | 黄 |
| connected | 已连接 N 台 | 绿 |
| discovery | 发现中… | 蓝 |
| error | 连接失败 | 红 + 可点查看日志 |

---

## 4. 与 Qt 的映射表（冻结后施工）

| UI 区块 | 建议实现 | 数据来源 |
|---------|----------|----------|
| 顶栏 pill | 新 `QLabel` + `QSS` 或 `StatusBadge` 小部件 | `CoreProcess::connectionStateChanged` |
| 拓扑区 | **Phase 1**：静态图 + 标签；**Phase 3**：`QGraphicsView` 或简化 `QLabel` 网格 | server config screens |
| 对端列表 | `QListWidget` / `QTableWidget` | IPC + 配置 |
| 发现按钮 | `QPushButton` | 触发 core 侧重连 / `ClientApp` 路径 |
| 底栏按钮 | 复用现有 `btnToggleCore` 等 | 现有 slot |

---

## 5. Design Tokens（**已冻结 · 方案 B**）

实现经 `IUiThemePort` → `ProBrandTheme`（见 `UI_PLUGIN_ARCHITECTURE.md`）。

| Token | 值 | 说明 |
|-------|-----|------|
| 主色 | `#2563EB` | 主按钮、链接、选中边框 |
| 页面底 | `#F8FAFC` | 主窗背景 |
| 卡片底 | `#FFFFFF` | 面板 |
| 边框 | `#E2E8F0` / `#CBD5E1` | 分割 |
| 正文 | `#0F172A` / 副文案 `#64748B` | |
| 成功态 | `#DCFCE7` / `#166534` | 连接 pill |
| 圆角 | 8px（卡片）、10–12px（窗口内大容器） | QSS |
| 字体 | 系统默认；辅助 12–13px | |

---

## 6. 验收标准（UI 施工完成后）

- [x] 不破坏 Phase 1：Server/Client 配置仍可到达（**编辑** 菜单 · 组内切换/连接）  
- [x] Core 启停与现行为一致（底栏）  
- [x] 连接态与 `logs.sh --mac` 一致可核对  
- [x] 主窗布局对齐 `main-window-preview.html`（UI-1b）；对称 wire 仍 Phase 3b  

---

## 7. 效果图版本

| 版本 | 文件 | 说明 |
|------|------|------|
| v0 | `../prototypes/main-window-preview.html` | 方案 B 静态 HTML |