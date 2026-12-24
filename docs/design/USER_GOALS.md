# Deskflow-Pro — 用户目标（实施唯一真源）

> **效力**：本文优先于产品草案里的 `[DECISION]`、可落地性矩阵里的「待确认」、以及 Agent 自行增加的对话闸门。  
> **用户已于 2026-12-17 口头确认**下列目标；Agent **直接实现**，不得再以「等你排版 / 等你拍板 / 等设计评审」停步。

---

## 1. 一句话

**网内多台装了 Deskflow-Pro 的电脑组一队：界面里每台平级；人坐在哪台就用哪台的鼠标键盘操作整组；光标越过屏幕边缘按布局切到对端——像 ShareMouse，但走 Deskflow 24800 + 现有 TLS/长密钥，不用反编译竞品。**

---

## 2. 必须交付（P0）

| # | 目标 | 验收口径 |
|---|------|----------|
| G1 | **对等键鼠** | 双机（Mac+Win）真机：在 **任意一侧** 桌前，本机键鼠可控制对端；不只「Server 一侧越界」 |
| G2 | **对称连接** | 每台 **监听 24800** + **向组内 peer 主动建链**（listen + dial）；无「永久主机/永久从机」产品语义 |
| G3 | **组内平级 UI** | 主窗见 `main-window-preview.html`：拓扑/文案不暴露主次；Server/Client 大单选不作为主流程 |
| G4 | **屏幕布局** | 独立「屏幕布局」页见 `screen-layout-preview.html`；多机相对位置可配（逻辑可继续 `ComputerSetupView`） |
| G5 | **长密钥入组** | MWB 式：共享密钥 + 主机名 + TLS 指纹；向导可用（`LongKeyPairingStrategy`） |
| G6 | **品牌 B** | `#2563EB` 等 Pro 皮（`ProBrandTheme`） |
| G7 | **剪贴板** | 保持懒传等行为；改 mesh 时 **回归 Mac↔Win 文本/图片/文件**，不故意砍能力；**三路（文本/图片/文件）数据、序号、开关、故障域相互隔离**，改一路不得影响另两路（见 `PRO_TARGET_ARCHITECTURE.md` §3.4.1、`ARCH_REVIEW_2026-12-24.md`）；端口契约异步不阻塞（零 `wait_for`/`pumpOnce`/`sleep`） |
| G8 | **构建线** | 仅 `build-pro/`；不覆盖 `/Applications/Deskflow-TIS.app` |

---

## 3. 技术边界（已接受，非「等你确认」）

| 项 | 选择 |
|----|------|
| GUI | **Qt 6 Widgets**（不用 QML） |
| 线协议 | **TCP 24800**（首版不拆 ShareMouse 式第二输入端口） |
| 发现 | UDP 24801 / 可选 mDNS；**同组密钥** 才组网 |
| 对称实现路径 | 允许 **每机多个 deskflow-core**（`--new-instance`）→ 再收敛单进程双角色 |
| 布局权威（hub 配置源） | **首期默认**：组成员中 **stableId 字典序最小**（迁移期兼容 screen 名）存 authoritative 布局；同步语义见 **`MESH_PRODUCT_SPEC.md` W-02**；M0 过渡可用手动 `sync-mesh-layout.sh` |
| 代码结构 | 端口 + Strategy + UseCase（`UI_PLUGIN_ARCHITECTURE.md`）；**纪律是为了可改，不是不干活** |

---

## 4. 首期明确不做（Out of scope · 勿再拿来问用户）

- 多套布局 **profile** 下拉（ShareMouse 式切换场景）
- **密钥轮换 / New Key** 首版流程
- **6 位配对码**（已选长密钥）
- 复刻 MWB **15100/15101** 双端口
- 全盘重做 Settings 对话框
- 动态 `dlopen` 插件
- 反编译 ShareMouse 闭源包

---

## 5. 与旧文档的关系（已对齐）

| 旧说法 | 处理 |
|--------|------|
| `README.md` 冻结表 | 与本文 **G1–G6** 一致，保留作索引 |
| `DESKFLOW_PRO_PRODUCT_DESIGN.md` 里「待用户选布局」 | **作废**，以 G3/G4 为准 |
| `PHASE_MATRIX`「3b 前必须 A1–A15」 | **改为并行回归**，不得阻塞 G1/G2 编码 |
| `.cursor/rules`「3b 须设计评审 / 3a 须用户确认拓扑」 | **已删除**（见 governance 修订） |
| `[DECISION: 待用户确认]` 散落段落 | 实现时 **忽略**；仅 §4 Out of scope 生效 |

---

## 6. 实施顺序（Agent 默认执行，无须再问）

1. **闭环 G1/G2（R1）**：`MESH_DEVELOPMENT_TRACKER` Epic **M0** → Release R1 verified  
2. **W-01 / W-02**：Epic **M1** stableId → **M2** 布局同步（ShareMouse 级体验，非抄协议）  
3. **增强入组**：core 组密钥校验、`IDiscoveryTransport`（与 M0 并行不挡 R1）  
4. **剪贴板回归**：Epic **M5** + `clipboard_lazy_transfer.md` A1–A15  
5. **3c**：非 primary client↔client 文件中继（G7）

---

## 7. 实现状态（as-built · 随开发更新）

| 项 | 状态 |
|----|------|
| G2 对称 GUI | `SymmetricMeshUseCase` + `MeshOutboundProcess`（`--new-instance`） |
| G1 路由 | `Server` 切屏 → `MeshRuntime` / `IInputRouter` + IPC `activeComputer`；双机各 **Server+outbound** |
| G4 布局 | `MeshLayoutUseCase` 镜像相邻格；配对/启动自动 `addClientAdjacent` |
| G5 密钥 | GUI 长密钥；`PairingGroupKey` 读 settings；入组写入 `pairing/groupKey` |
| G3 | 对称开启时隐藏「编辑」降级菜单；Pro **入站/出站** 双徽章（见 `MESH_PRODUCT_SPEC.md` §6） |
| G7 | 自动化：`tools/ai/pro-test.sh`（含剪贴板 + mesh 单测）；**A1–A15 真机** 仍建议双机抽测；**三路隔离未收口**（`ARCH_STATUS.md`：`ClipboardOrchestrator` 仍 `partial`），按 `docs/dev/CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md` 执行 Phase 1 |
| 架构 §8 core 编排器 | `MeshOrchestrator` 在 **plan 层** + GUI 执行；未合并为单进程双角色 |
| **G1/G2 真机闭环** | **进行中**：`MESH_DEVELOPMENT_TRACKER.md` §Release R1、Epic **M0** |
| **架构（DDD/策略/插件）** | **整改执行中（非终态）**：真源 `docs/architecture/ARCH_RECTIFY_2026-12-22.md` + `ARCH_REVIEW_2026-12-24.md` + `PRO_TARGET_ARCHITECTURE.md`（§3.4.1 三路隔离）；当前为「DDD 骨架 + 共享内核 + 同步端口」中间态，先完成剪贴板 Phase 1（`CURSOR_PROMPT_CLIPBOARD_SPLIT_2026-12-24.md`）再去 `partial`；`MESH_DEVELOPMENT_TRACKER.md` §Epic MB |
| **ShareMouse 对齐** | `MESH_GLOBAL_PLAN.md` / `MESH_PRODUCT_SPEC.md`（情报：WorkBuddy `ShareMouse-Intel/`，非运行时） |
| **任务状态** | **只维护** [`MESH_DEVELOPMENT_TRACKER.md`](./MESH_DEVELOPMENT_TRACKER.md) |

## 8. 效果图与线框（视觉真源）

- `docs/design/prototypes/main-window-preview.html`
- `docs/design/prototypes/screen-layout-preview.html`
- `docs/design/prototypes/visual-compare.html`（右栏 B）