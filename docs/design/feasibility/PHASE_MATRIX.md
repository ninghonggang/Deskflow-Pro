# 可落地性矩阵（复核）

状态：**草案** — 供 AI 施工前自检；**不**替代用户对产品方向的确认。

## 图例

| 符号 | 含义 |
|------|------|
| ✅ | 代码/协议已具备，补测试或文档即可 |
| 🟡 | 需有限开发 + 设计冻结 |
| 🔴 | 依赖未确认决策或 Phase 前置 |
| 📋 | 仅设计/原型，本 Phase 不写 |

## 能力 × Phase

| 能力 | Phase 1（当前） | Phase 3a | Phase 3b | 阻断项 |
|------|-----------------|----------|----------|--------|
| 剪贴板文件 lazy | ✅ 已实现主体 | ✅ | ✅ | **A1–A15 真机** |
| `CapabilityRegistry` / Adapters | ✅ | ✅ | ✅ | Server 仍有厚编排 🟡 |
| UDP 24801 `findServer` | ✅ 已有 | 🟡 增强 announce | 🟡 | **[DECISION]** 是否 server 主动广播 |
| TLS + fingerprint | ✅ | ✅ | ✅ | — |
| 多 RemoteHost 逗号列表 | ✅ 上游 | 🟡 Pro 默认化 | 🟡 | — |
| 对称「每台都是 server」 | 📋 | 📋 | 🔴 | **[DECISION]** hub 选举 vs 全 mesh |
| 长密钥配对 | 📋 | 🟢 | 🟡 | **UI-2 GUI 已落地**；wire/core 组密钥仍 Phase 3a |
| 主界面「设备拓扑」 | 📋 | 🟡 | 🟡 | **已冻结**：主窗+布局页 · `UI_PLUGIN_ARCHITECTURE` |
| 任意机作键鼠 primary | 📋 | 📋 | 🔴 | 依赖 3b + `IInputRouter` |
| client↔client 文件中继 | 📋 | 📋 | 🔴 | `clipboard_lazy_transfer` 未定义 |
| Linux 文件端口 | 🟡 Phase 2 | 🟡 | 🟡 | 独立 Phase 2 |

## 主界面重设计（Qt）

| 项 | 可落地性 | 说明 |
|----|----------|------|
| 在现有 `MainWindow.ui` 上增量改版 | ✅ | 971×197 扁条 → 可扩高度，不必须 QML |
| 新增「拓扑/连接」区 | 🟡 | 需冻结线框；数据来自 `CoreProcess` 已有信号 |
| 配对向导（6 位码） | 🔴 | 依赖 3a 协议/设置项 **[DECISION]** |
| HTML 效果图 → Qt 像素级 | 🟡 | 效果图仅对齐布局；实现用 Qt 样式表/图标 |
| 替换全盘 Settings 对话框 | 🔴 | 非首期； **[DECISION]** 范围 |

## 技术栈约束（已存在，不建议 Agent 擅自改）

- GUI：**Qt 6 Widgets**（`src/lib/gui/`）
- Core：**deskflow-core** 子进程 + IPC
- 控制协议：**TCP 24800**（线协议沿用）
- 发现：**UDP 24801**（`ServerDiscovery.h`）

## 建议施工顺序（待用户确认后执行）

```mermaid
flowchart LR
  P1A[Phase 1: pro-test + A1-A15]
  P1B[Phase 1: Server 编排抽离]
  UI0[主界面 v0 仅连接态/发现态 UI]
  P3a[Phase 3a 配对+发现]
  P3b[Phase 3b mesh]
  P1A --> P1B
  P1A --> UI0
  UI0 --> P3a
  P3a --> P3b
```

**Agent 默认**：在用户确认主界面方案前，**只做 P1A/P1B，不改 `MainWindow` 布局范式**。