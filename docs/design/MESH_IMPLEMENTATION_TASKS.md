# 对称 Mesh 实施任务（验收口径与 Epic 说明）

> **任务状态真源**：[`MESH_DEVELOPMENT_TRACKER.md`](./MESH_DEVELOPMENT_TRACKER.md)（记录每项 `todo` / `done` / `verified` 与日期）。  
> **规格**：[`MESH_PRODUCT_SPEC.md`](./MESH_PRODUCT_SPEC.md) · **全局**：[`MESH_GLOBAL_PLAN.md`](./MESH_GLOBAL_PLAN.md)

本文保留 **验收标准** 与 Epic 范围；**进度更新只改 TRACKER**，避免双份漂移。

---

## Release R1 关门定义（G1/G2 最小可用）

双机（Mac `NhgMacBook` + Win `DESKTOP-*`）、同 LAN、同 `groupKey`：

1. Mac/Win GUI/Core **版本 git 前缀一致**
2. 每机：`deskflow-core server` + `deskflow-core client --new-instance`（mesh-outbound）
3. 每机：**24800 LISTEN** + ≥1 **ESTABLISHED** 至对端 24800
4. 双方日志：`client "<对端屏名>" has connected`，30s 内无 disconnect 风暴
5. UI：**入站已连接 · 出站已连接**；底栏文案不矛盾
6. 越界双向各 1 次；`switch` / `activeComputer` 可见
7. 文本剪贴板 Mac↔Win 各 1 次

（TRACKER 表 **R1-1~R1-7** 逐项勾选。）

---

## Epic 索引

| Epic | 目标 | 优先级 | 状态见 TRACKER |
|------|------|--------|----------------|
| **MA** | DDD/策略/插件：Registry、PlanService、TopologyPort | P0 架构 | §Epic MA |
| **M0** | 连接闭环、部署、顶替、真机 R1 | P0 | §Epic M0 |
| **M1** | W-01 屏幕 stableId + `kMsgDScreenCatalog` | P0 | §Epic M1 |
| **M2** | W-02 布局模型 + 权威同步（G4 产品级） | P0 | §Epic M2 |
| **M3** | SwitchCondition、多屏路由 | P1 | §Epic M3 |
| **M4** | 主机状态、Panic、深色广播 | P1 | §Epic M4 |
| **M5** | 剪贴板 A1–A15 对称回归 | G7 | §Epic M5 |
| **M6** | 文档、矩阵、TRACKER 维护 | 贯穿 | §Epic M6 |
| **M7** | Wire 定宽纪律 W-07 | P0 与 M1/M2 同步 | §Epic M7 |

---

## 建议执行顺序

```mermaid
flowchart LR
  MA[MA 架构] --> M0[M0 R1]
  M0 --> M1[M1 stableId]
  M1 --> M2[M2 布局]
  M2 --> M3[M3 路由]
  M0 --> M5[M5 剪贴板]
  M2 --> M4[M4 状态/Panic]
```

**当前（2026-12-23）**：代码 Epic MA/M1/M2 已收口 → **P0 双机连通（`DEV_DEBT_QUEUE.md` S1–S6）** → **R1 verified** → ROAM-2 → ARCH Phase 0 收尾 → Phase 1+。

---

## 首期不做

见 `USER_GOALS.md` §4；`MESH_PRODUCT_SPEC.md` D-01/D-02；布局多 profile、`rc_*`、剪贴板热键、dlopen。剪贴板 **24802 数据通道**：Epic **CT**（`CLIPBOARD_AND_DATA_TRANSPORT.md`），非 ShareMouse 6555 协议复刻。

---

| 日期 | 变更 |
|------|------|
| 2026-12-17 | 初版 |
| 2026-12-17 | 状态迁移至 `MESH_DEVELOPMENT_TRACKER.md`；增 Epic MA |