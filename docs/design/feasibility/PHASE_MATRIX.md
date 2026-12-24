# 可落地性矩阵（复核）

状态：工程自检表；**产品方向以 `USER_GOALS.md` 为准**。Phase 标签不阻塞 G1/G2 实现。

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
| 剪贴板文件 lazy | ✅ 已实现主体 | ✅ | ✅ | **A1–A15 真机**（与 mesh **并行**，非开工闸门） |
| `CapabilityRegistry` / Adapters | ✅ | ✅ | ✅ | Server 仍有厚编排 🟡 |
| UDP 24801 `findServer` | ✅ 已有 | 🟡 增强 announce | 🟡 | **[DECISION]** 是否 server 主动广播 |
| TLS + fingerprint | ✅ | ✅ | ✅ | — |
| 多 RemoteHost 逗号列表 | ✅ 上游 | 🟡 Pro 默认化 | 🟡 | — |
| 对称「每台 listen + dial」 | 🔧 | 🔧 | 🔧 | **G2** 代码收口；**R1** 真机 `MESH_DEVELOPMENT_TRACKER.md` |
| Mesh 策略/拓扑端口（DDD） | ✅ | ✅ | ✅ | `MeshConnectionStrategyRegistry`、`ITopologyPort` |
| 屏幕 stableId + 布局同步 | ✅ | ✅ | ✅ | **W-01/W-02** 已落地；待 R1 verified |
| 长密钥配对 | 🟡 GUI ✅ | 🟡 core | 🟡 | **USER_GOALS G5**；core 组密钥校验可后补，不挡 G1 |
| 主界面「设备拓扑」 | ✅ UI-1b | — | — | **USER_GOALS G3** |
| 任意机作键鼠 primary | 🔧 | 🔧 | 🔧 | **G1**；`IInputRouter`/`SwitchCondition` 已接；R1 越界验收 |
| client↔client 文件中继 | 🔧 | 🔧 | 🔧 | `bf0c313` 已实现 D-01 出站 file offer 中继；三路隔离待 `ARCH_REVIEW_2026-12-24.md` Phase 1 收口 |
| Linux 文件端口 | 🟡 Phase 2 | 🟡 | 🟡 | 独立 Phase 2 |

## 主界面重设计（Qt）

| 项 | 可落地性 | 说明 |
|----|----------|------|
| 在现有 `MainWindow.ui` 上增量改版 | ✅ | 971×197 扁条 → 可扩高度，不必须 QML |
| 新增「拓扑/连接」区 | 🟡 | 需冻结线框；数据来自 `CoreProcess` 已有信号 |
| 配对向导（长密钥 G5） | 🟡 GUI ✅ | 长密钥已冻；core 组密钥校验可后补，不挡 G1/G2（见 `USER_GOALS.md` §4 不做 6 位码） |
| HTML 效果图 → Qt 像素级 | 🟡 | 效果图仅对齐布局；实现用 Qt 样式表/图标 |
| 替换全盘 Settings 对话框 | 🔴 | 非首期； **[DECISION]** 范围 |

## 技术栈约束（已存在，不建议 Agent 擅自改）

- GUI：**Qt 6 Widgets**（`src/lib/gui/`）
- Core：**deskflow-core** 子进程 + IPC
- 控制协议：**TCP 24800**（线协议沿用）
- 发现：**UDP 24801**（`ServerDiscovery.h`）

## 建议施工顺序（Agent 默认执行，无须再问；见 `USER_GOALS.md` §6）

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

**Agent 默认**：按 `USER_GOALS.md` §6 推进 **G1/G2**；P1 剪贴板与 mesh **并行**。