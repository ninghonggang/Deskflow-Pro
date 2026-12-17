# Deskflow-Pro 设计文档索引

> **治理规则**：`.cursor/rules/deskflow-pro-design-governance.mdc`  
> **关键设计/技术方向未经用户确认不得标为「已冻结」。**

## 文档地图

| 文档 | 内容 | 冻结状态 |
|------|------|----------|
| [DESKFLOW_PRO_PRODUCT_DESIGN.md](./DESKFLOW_PRO_PRODUCT_DESIGN.md) | 产品目标、可落地性、业务流程、与 Phase 关系 | 草案 |
| [../architecture/DESKFLOW_PRO_ARCHITECTURE.md](../architecture/DESKFLOW_PRO_ARCHITECTURE.md) | 技术架构、剪贴板端口、§8 多机 mesh | §1–7 草案；§8 草案 |
| [ui/MAIN_WINDOW_REDESIGN.md](./ui/MAIN_WINDOW_REDESIGN.md) | 主窗口信息架构、线框、Qt 映射 | **已冻结 · UI-1b 已施工** |
| [ui/UI-1b_VERIFICATION.md](./ui/UI-1b_VERIFICATION.md) | 主窗验收与自动化命令 | 2026-12-17 |
| [ui/UI_PLUGIN_ARCHITECTURE.md](./ui/UI_PLUGIN_ARCHITECTURE.md) | 主界面/配对/布局的 DDD·策略·静态插件 | **已冻结 2026-12-17** |
| [ui/aistudio-handoff.md](./ui/aistudio-handoff.md) | 如何用 AI Studio 做 HTML 效果图（施耐利同款交接） | 流程说明 |
| [feasibility/PHASE_MATRIX.md](./feasibility/PHASE_MATRIX.md) | Phase 1 / 3a / 3b 可落地矩阵 | 草案 |
| [prototypes/index.html](./prototypes/index.html) | **效果图导航**（主窗口 / 屏幕布局 / 视觉对比） | 草案 v0 |
| [ui/PAIRING_AND_SECURITY.md](./ui/PAIRING_AND_SECURITY.md) | MWB/配对白话说明 | 说明 |

## 行为真源（非 redesign）

- `docs/dev/clipboard_lazy_transfer.md` — 懒传、A1–A15
- `docs/dev/AI_HANDOVER.md` — 部署与运维

## 参考的外部设计技能（只借结构，不借栈）

| 来源 | 路径 | 借什么 |
|------|------|--------|
| 施耐利 | `schnelle-ui-design` · `…/aistudio/*.md` | 线框模板、AI Studio 交接、KPI/壳层分区 |
| MOMX | `.cursor/rules/momx-designcraft-lifecycle.mdc` | 阶段 Read、设计先于代码、评审闸门 |
| DesignCraft | `~/.cursor/skills/designcraft-guide/SKILL.md` | 路由：一次只加载 1–2 个设计技能 |

## 冻结记录（用户确认后由 Agent 更新）

| 日期 | 议题 | 决议 | 确认人 |
|------|------|------|--------|
| 2026-12-17 | 多机模型 | **对称**（每台 listen+互连） | 用户 |
| 2026-12-17 | 主界面 IA | **主窗连接态 + 独立「屏幕布局」页**（升级 `ComputerSetupView`，参考 ShareMouse） | 用户 |
| 2026-12-17 | 视觉 | **B · Pro 品牌色**（`#2563EB` 等 + QSS），见 `prototypes/visual-compare.html` | 用户 |
| 2026-12-17 | 配对 | **长密钥**（MWB 式：共享 security key + 主机名 + TLS） | 用户 |
| 2026-12-17 | 实现纪律 | UI/配对/发现：**DDD + 策略 + 可替换静态插件**，禁止写死 | 用户 |