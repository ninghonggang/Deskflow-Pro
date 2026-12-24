# Deskflow-Pro 产品设计总览（AI 可开发草案）

版本：**0.2 修订** · 2026-12-24  
治理：**`USER_GOALS.md` 为唯一实施真源**；本文为产品背景/流程图参考，冲突一律以 `USER_GOALS.md` 为准。原文 `[DECISION: 待用户确认]` /「未冻结」已于 2026-12-17 随 G1–G8 定案，仅作历史留痕，对 Agent 无效（见 `.cursor/rules/deskflow-pro-design-governance.mdc`）。

---

## 1. 产品定位

| 项 | 说明 |
|----|------|
| 产品 | **Deskflow-Pro**：多机共享键鼠 + 剪贴板（含文件懒传） |
| 与稳定线 | TIS / `deskflow-src` 隔离；见 `docs/dev/STABLE_LINE.md` |
| 近期目标 | Phase 1 行为等价 + 端口化；主界面为 Pro 品牌与连接体验升级 |
| 中期目标 | Phase 3 多机发现/配对；体验参考 MWB，协议延续 Deskflow 24800 |

---

## 2. 系统架构图（现网 + Pro 目标）

### 2.1 现网（Phase 1 真值）

```mermaid
flowchart TB
  subgraph mac["Mac 节点"]
    GUI["Deskflow GUI\nQt MainWindow"]
    CORE_S["deskflow-core server\n:24800 LISTEN"]
    GUI -->|QProcess IPC| CORE_S
  end
  subgraph win["Windows 节点"]
    GUI_W["deskflow GUI"]
    CORE_C["deskflow-core client"]
    GUI_W --> CORE_C
  end
  CORE_C -->|TLS TCP| CORE_S
  DISC["UDP :24801 发现\n仅 client→server 查询"]
  CORE_C -.-> DISC
  CORE_S -.-> DISC
```

### 2.2 目标（对称 mesh — 逻辑视图，已按 G2 定案）

```mermaid
flowchart TB
  subgraph nodes["Deskflow 组"]
    N1["Node A\nlistener + outbound"]
    N2["Node B\nlistener + outbound"]
    N3["Node C\n…"]
  end
  N1 <--> N2
  N2 <--> N3
  ORCH["MeshOrchestrator\nhub=stableId 字典序最小"]
  N1 --> ORCH
  N2 --> ORCH
  CLIP["ClipboardOrchestrator"]
  ORCH --> CLIP
```

细节见 `docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md` §8。

---

## 3. 业务流程

### 3.1 今日典型：Mac Server + Win Client（Phase 1）

```mermaid
sequenceDiagram
  participant U as 用户
  participant G as Pro GUI
  participant S as core server
  participant W as Win client
  U->>G: 启动 Pro / 连接
  G->>S: 拉起 core
  W->>S: TLS 连接 24800
  S-->>G: IPC 连接态
  U->>U: 鼠标越过屏幕边
  S->>W: 输入事件
  U->>U: 复制文件 Mac
  Note over S,W: COFR 元数据，不传内容
  U->>U: Win Ctrl+V
  W->>S: CFET / 分块
```

### 3.2 目标：加入配对与发现（Phase 3a — 草案）

```mermaid
sequenceDiagram
  participant A as 机器 A GUI
  participant B as 机器 B GUI
  A->>A: 生成长密钥 + 主机名（G5，非 6 位码）
  B->>B: 输入长密钥 + 主机名
  A->>B: 握手 TLS + 校验指纹 + 登记拓扑
  Note over A,B: 24800/24801 扩展或沿用配置同步
  A->>B: 布局矩阵同步（W-02，stableId 最小为权威）
```

### 3.3 主界面用户旅程（重设计）

```mermaid
flowchart LR
  L[启动/托盘] --> H{已配置?}
  H -->|否| W[欢迎/配对向导\nPhase 3a]
  H -->|是| M[主仪表盘]
  M --> C[连接/重连]
  M --> T[拓扑编辑\n屏幕布局页]
  M --> S[设置]
  M --> Log[日志/诊断]
  C --> R[越界控制就绪]
```

---

## 4. 可落地性结论（复核摘要）

| 主题 | 结论 |
|------|------|
| Phase 1 剪贴板 + 部署 | ✅ `pro-test` / A1–A15 与 mesh **并行** |
| 主界面 Qt 重设计 | ✅ 已冻结，见 `USER_GOALS.md` G3/G4 |
| Phase 3 mesh | 🟡 按 `USER_GOALS.md` G1/G2 实施；hub 首期=字典序最小 screen 名 |
| AI Studio HTML 效果图 | ✅ 作评审；`prototypes/main-window-preview.html` |
| 照搬 MWB 双端口 15100/15101 | 🔴 **不建议** Agent 擅自做；与 24800 生态冲突 |

完整矩阵：`feasibility/PHASE_MATRIX.md`。

---

## 5. 主界面（索引）

详见 **[ui/MAIN_WINDOW_REDESIGN.md](./ui/MAIN_WINDOW_REDESIGN.md)**：

- 现状 `MainWindow.ui` 控件清单与痛点  
- 提案 **v0** 线框（ASCII）  
- 效果图 HTML  
- Qt objectName 映射表（施工用）

---

## 6. 非功能需求（草案）

| NFR | 要求 |
|-----|------|
| 安全 | 保持 TLS + fingerprint；配对码不落日志明文 |
| 性能 | 输入通道优先；文件走现有 lazy 通道 |
| 可访问性 | Qt 控件键盘可达；状态不仅靠颜色 |
| 国际化 | 沿用现有 `tr()`；中文为优先验收语言 |

---

## 7. 已冻结产品决策（2026-12-17）

1. **主窗 + 独立屏幕布局页** — 是  
2. **对称多机** — 是（core Phase 3b；GUI 先只读连接态）  
3. **对等键鼠** — 组内节点**不分主次**；在任意一台前用本机鼠标键盘即可操作组网内各 Deskflow-Pro（光标在哪台、哪台捕获，越界按屏幕布局路由；见架构 §8 `IInputRouter`）。**交付在 3b**；过渡拓扑仍可能单链路监听+接入。  
4. **配对** — **长密钥**（MWB 式）  
5. **视觉** — **方案 B** 品牌色  
6. **实现** — DDD + 策略 + **可替换静态插件**（`docs/design/ui/UI_PLUGIN_ARCHITECTURE.md`）

首期不做（USER_GOALS §4 Out of scope，勿再问用户）：密钥轮换 / New Key、布局多 profile、6 位配对码。