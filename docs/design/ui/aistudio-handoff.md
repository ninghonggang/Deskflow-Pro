# AI Studio 效果图交接（对齐施耐利 `aistudio` 习惯）

> Deskflow-Pro 运行时是 **Qt**，AI Studio 产出为 **HTML 原型**，仅用于评审与给 AI/人工实现 Qt 时对照，**不**作为运行时嵌入。

## 施耐利仓库中的参考

| 参考 | 路径（本机） |
|------|----------------|
| UI 设计说明书样例 | `…/schnelle/.../public/assets/aistudio/*UI*.md` |
| 技能中的交接说明 | `schnelle-ui-design` → `tools/schnelle-ai-pack/design/aistudio/README.md`（若存在） |
| 线框结构 | 页眉 / 筛选 / KPI 行 / 图表区 — 映射到 **主窗口分区** 见 [MAIN_WINDOW_REDESIGN.md](./MAIN_WINDOW_REDESIGN.md) |

## MOMX 中的参考

| 参考 | 用途 |
|------|------|
| `momx-designcraft-lifecycle.mdc` | 需求→设计→UI→实现分阶段 Read |
| `momx-design-before-code` | 无设计审不动代码 |
| `docs/reviews/momx-design-review-*.md` | 设计审章节结构（背景/范围/流程/验收） |

## 本仓库效果图落点

| 产物 | 路径 |
|------|------|
| HTML 预览 | `docs/design/prototypes/main-window-preview.html` |
| 线框与 Qt 映射 | `docs/design/ui/MAIN_WINDOW_REDESIGN.md` |
| 冻结后 | 在 `docs/design/README.md` 冻结表登记版本号 |

## 推荐 AI Studio Prompt 骨架（复制到 Studio 时改 `[DECISION]` 项）

```text
产品：Deskflow-Pro 桌面 KVM（Qt 实现，先做 HTML 效果图）
画布：单页主窗口，宽 960px，高 520px，浅色专业工具风（勿游戏风）
分区：
1) 顶栏：应用名、本机 screen 名、连接总状态 pill
2) 左：2D 设备拓扑（2–4 台，可拖拽位置 — 仅示意）
3) 右：连接详情（server/client 角色、24800、TLS、对端列表）
4) 底：主操作 [连接] [复制配对码] [设置] [查看日志]
约束：不是 Web 应用；不要侧边导航；中文简体
输出：单 HTML 文件 + 内联 CSS；附组件标注表
```

生成后：将 HTML 存入 `docs/design/prototypes/`，并在 `MAIN_WINDOW_REDESIGN.md` 更新「效果图版本」行。

## Cursor 内实现时

1. Read `MAIN_WINDOW_REDESIGN.md` 冻结段落  
2. 只改 `MainWindow.ui` / `MainWindow.cpp` 映射表中的控件  
3. **勿**把 Web 组件库引入 Qt 工程  