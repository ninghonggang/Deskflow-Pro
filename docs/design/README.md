# Deskflow-Pro 设计文档索引

> **实施真源**：[`USER_GOALS.md`](./USER_GOALS.md)（用户 P0 目标，优先于草案里一切「待确认」）。  
> **治理**：`.cursor/rules/deskflow-pro-design-governance.mdc`

## 文档地图

| 文档 | 内容 | 状态 |
|------|------|------|
| **[USER_GOALS.md](./USER_GOALS.md)** | **用户 P0 目标 + Out of scope + 实施顺序** | **真源** |
| **[CLIPBOARD_AND_DATA_TRANSPORT.md](./CLIPBOARD_AND_DATA_TRANSPORT.md)** | **剪贴板：控制/数据双 TLS、CLCH/CLBF、Epic CT** | **真源 · 2026-12-30** |
| [CLIPBOARD_TRANSPORT_CT_SPEC.md](./CLIPBOARD_TRANSPORT_CT_SPEC.md) | **Epic CT 实施规格（CT-2.5→CT-5）：回声闸门/单航班/序号/能力位/数据面文件** | 实施规格 · 2026-12-31 |
| [DESKFLOW_PRO_PRODUCT_DESIGN.md](./DESKFLOW_PRO_PRODUCT_DESIGN.md) | 产品背景、流程图（次要） | 0.2 修订；已清 `[DECISION]`/「未冻结」冲突口径，以 USER_GOALS 为准 |
| [../architecture/DESKFLOW_PRO_ARCHITECTURE.md](../architecture/DESKFLOW_PRO_ARCHITECTURE.md) | 技术架构、剪贴板端口、§6 多机 mesh | §1–4/7–8 草案；§3.2/§6 标 partial；状态见 [ARCH_STATUS](../architecture/ARCH_STATUS.md) |
| [ui/MAIN_WINDOW_REDESIGN.md](./ui/MAIN_WINDOW_REDESIGN.md) | 主窗口信息架构、线框、Qt 映射 | **已冻结 · UI-1b 已施工** |
| [ui/UI-1b_VERIFICATION.md](./ui/UI-1b_VERIFICATION.md) | 主窗验收与自动化命令 | 2026-12-17 |
| [ui/UI_PLUGIN_ARCHITECTURE.md](./ui/UI_PLUGIN_ARCHITECTURE.md) | 主界面/配对/布局的 DDD·策略·静态插件 | **已冻结 2026-12-17** |
| [ui/aistudio-handoff.md](./ui/aistudio-handoff.md) | 如何用 AI Studio 做 HTML 效果图（施耐利同款交接） | 流程说明 |
| [feasibility/PHASE_MATRIX.md](./feasibility/PHASE_MATRIX.md) | Phase 1 / 3a / 3b 可落地矩阵 | 草案 |
| [research/SHAREMOUSE_PUBLIC_MODEL.md](./research/SHAREMOUSE_PUBLIC_MODEL.md) | ShareMouse 公开行为 ↔ Pro 3b（**非逆向**） | 2026-12-17 |
| **[MESH_GLOBAL_PLAN.md](./MESH_GLOBAL_PLAN.md)** | **全局规划**：ShareMouse 能力语义落点、五支柱、R1–R4 路线图 | **2026-12-17** |
| **[MESH_PRODUCT_SPEC.md](./MESH_PRODUCT_SPEC.md)** | **对称 mesh 产品规格**（复核、优化/补充清单、W-01/W-02） | **实施规格 2026-12-17** |
| **[MESH_DEVELOPMENT_TRACKER.md](./MESH_DEVELOPMENT_TRACKER.md)** | **开发任务状态真源**（todo/done/verified、R1 关门） | **持续更新** |
| [MESH_IMPLEMENTATION_TASKS.md](./MESH_IMPLEMENTATION_TASKS.md) | Epic 验收口径与执行顺序（状态见 TRACKER） | 2026-12-17 |
| [prototypes/index.html](./prototypes/index.html) | **效果图导航**（主窗口 / 屏幕布局 / 视觉对比） | 草案 v0 |
| [ui/PAIRING_AND_SECURITY.md](./ui/PAIRING_AND_SECURITY.md) | MWB/配对白话说明 | 说明 |
| [../architecture/ARCH_REVIEW_2026-12-18.md](../architecture/ARCH_REVIEW_2026-12-18.md) | 架构审查：根因 / 整改 WP / 设计复核（对照 ShareMouse 事实） | 2026-12-18 |
| [../dev/CURSOR_HANDOVER_ARCH_FIX.md](../dev/CURSOR_HANDOVER_ARCH_FIX.md) | Cursor 交接执行单（WP-0..WP-6） | 2026-12-18（已被 2026-12-22 整改取代） |
| [../architecture/ARCH_RECTIFY_2026-12-22.md](../architecture/ARCH_RECTIFY_2026-12-22.md) | 架构整改总纲：问题分析 / 目标架构（无中间态）/ Phase 0–4 / 产品级验收闸门 | **2026-12-22 · 执行中** |
| [../dev/CURSOR_PROMPT_ARCH_RECTIFY_2026-12-22.md](../dev/CURSOR_PROMPT_ARCH_RECTIFY_2026-12-22.md) | Cursor 整改提示词（可直接粘贴） | 2026-12-22 |
| [../dev/CURSOR_PROMPT_TLS_FIX_2026-12-23.md](../dev/CURSOR_PROMPT_TLS_FIX_2026-12-23.md) | Cursor 止血修复提示词：TLS 握手自旋导致双机链路全断 | 2026-12-23 |
| [../dev/CURSOR_PROMPT_HELLO_GUI_DOCK_2026-12-23.md](../dev/CURSOR_PROMPT_HELLO_GUI_DOCK_2026-12-23.md) | Cursor 第二轮修复提示词：Barrier hello 断流 / GUI 转圈 / Dock 不可见 | **2026-12-23 · 止血优先** |
| [../dev/CURSOR_PROMPT_REVIEW_SKILL_ALIGN_2026-12-23.md](../dev/CURSOR_PROMPT_REVIEW_SKILL_ALIGN_2026-12-23.md) | Cursor 只读复核提示词：按更新后的 skill/技术 guard 复核架构与三个止血 commit | 2026-12-23 |
| [../dev/CURSOR_PROMPT_GUI_DNS_BLOCK_2026-12-23.md](../dev/CURSOR_PROMPT_GUI_DNS_BLOCK_2026-12-23.md) | Cursor 修复提示词：Mac GUI 主线程同步 DNS/mDNS 反查卡死（beachball） | **2026-12-23 · 根因已定位（`e47a764` 已修）** |
| [../architecture/ARCH_REVIEW_2026-12-24.md](../architecture/ARCH_REVIEW_2026-12-24.md) | 整体架构/DDD 审核：规划 vs 落地、级联故障传导链（文件:行）、设计文档缺陷清单 | **2026-12-24** |
| [../architecture/CLIPBOARD_PHASE1_STATUS.md](../architecture/CLIPBOARD_PHASE1_STATUS.md) | **剪贴板 Phase 1 完成定义**、§3.4.1 对照、Phase 1b/MB-CL backlog | **2026-12-28 · 真源** |
| [../dev/CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md](../dev/CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md) | Cursor Phase 1 强化执行单：文本/图片/文件三路真分路 + 异步端口 + 拆 57 虚函数宿主 | **2026-12-24 · 部分完成**（Step 1–4  largely；**Step 5 G5/隔离专项未签收**；平台分路 → Phase 1b / MB-CL） |

## 行为真源（非 redesign）

- `docs/dev/clipboard_lazy_transfer.md` — 懒传、A1–A15
- `docs/dev/AI_HANDOVER.md` — 部署与运维

## 参考的外部设计技能（只借结构，不借栈）

| 来源 | 路径 | 借什么 |
|------|------|--------|
| 施耐利 | `schnelle-ui-design` · `…/aistudio/*.md` | 线框模板、AI Studio 交接、KPI/壳层分区 |
| MOMX | `.cursor/rules/momx-designcraft-lifecycle.mdc` | 阶段 Read、设计先于代码、评审闸门 |
| DesignCraft | `~/.cursor/skills/designcraft-guide/SKILL.md` | 路由：一次只加载 1–2 个设计技能 |

## 产品摘要（详述见 USER_GOALS.md）

2026-12-17：**对等键鼠 + 对称 mesh + 主窗/布局 Pro 皮 + 长密钥 + 品牌 B**。  
2026-12-30：**剪贴板传输**按 ShareMouse 合理语义 — **24800 控制 + 24802 数据**（`CLIPBOARD_AND_DATA_TRANSPORT.md`）；废止「首期单端口混传」。  
2026-12-18 **DisplayTile**：扩展屏仅布局/展示，不参与 mesh 传输（`MESH_PRODUCT_SPEC.md` §5.2.1）。  
实施顺序见 `USER_GOALS.md` §6。