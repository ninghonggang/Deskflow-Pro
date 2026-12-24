# O-25 单进程双角色评估（Deskflow-Pro · 2026-12-24）

> 闸门：用户确认本文后再编码 Phase 2.3。依据 `ARCH_RECTIFY_2026-12-22.md` §2、§4 Phase 2.3。

## 现状（as-built）

- **双 `deskflow-core`**：主进程 `server`（GUI 拉起）+ 出站 `client --new-instance -s mesh-outbound-client.ini`（`MeshOutboundProcess` / `SymmetricMeshUseCase`）。
- **D-01/D-01b**：`CoreProcess::syncMeshOutboundPeerState` + IPC `meshOutboundPeer` + `Server.cpp` 注入丢弃（现场 465× `drop injected`）。
- **文件 relay**：`MeshOutboundFileRelay` / `MeshOutboundClipboardRelay` 第二通道读出站会话。
- **GUI 维持**：`MainWindow` 10s `requestRefresh`、5s TCP probe、出站 exit 3s 重启（`MeshOutboundProcess` exit 15 = 有意 SIGTERM）。

## 目标形态

- **单进程**：一台机器仅一个 `deskflow-core`，同事件循环内 **Server + 出站 ClientSession**（或等价 `MeshOutboundSession` 嵌入 `ServerApp`）。
- **输入**：统一 `InputOwnershipService`（Phase 2.1）；远端事件标 `Origin::Remote`，不回灌本地物理队列。
- **剪贴板**：出站会话仅 TLS 数据面；**删除** mesh-outbound 专用 relay 与 D-01 剪贴板双核豁免（仍保留 lazy 文件端口）。

## 主要触点文件（预估）

| 域 | 删除/弱化 | 新增/迁入 |
|----|-----------|-----------|
| GUI | `MeshOutboundProcess.*`、`SymmetricMeshUseCase::launchOutbound` 分支、`mesh-outbound-client.ini` 写入 | 单 core 启动参数/配置段 `mesh.outbound` |
| Core app | 第二 `Client` 进程入口 | `ServerApp` 内嵌 outbound dialer；共享 `IEventQueue` |
| Server | D-01b 丢弃分支、IPC 原子 | 调用 `InputOwnershipService` |
| IPC | `meshOutboundPeer*`、`MeshOutboundFileRelay*` | 进程内指针/会话句柄 |
| Win 部署 | outbound 脚本/双实例锁 | 无 |

## 事件循环合并方式

1. `Server` 构造后由 `MeshPlanService` 创建 **常驻 outbound connector**（今日 `Client` 逻辑抽为 `OutboundMeshClient` 组件，非 `QProcess`）。
2. 握手/TLS 与入站 `ClientListener` 共用 `SecureSocket` 工厂与指纹库；**无** GUI 管道转发。
3. GUI 仅 `CoreProcess` 一条 IPC；mesh 状态由 core 推送 `meshPeer` / `HSTA` 即可。

## 风险

| 风险 | 缓解 |
|------|------|
| macOS TCC（辅助功能）责任进程变化 | 保持 GUI 为 responsible process，core 仍为子进程（仍 1 个 core） |
| Win 单进程体积/崩溃面 | 分阶段：先 Mac 单进程验收，再 Win |
| 回归 G1–G4 键鼠路由 | Phase 2.1 状态机先于 O-25 合并 |
| 文件剪贴板 relay 删除 | Orchestrator 直连接出站会话对象，单测 fake session |

## 回滚

- 保留 `feature/o25-single-core` 开关（Settings）：`false` 恢复现双进程 + `MeshOutboundProcess`（一个发布周期）。
- 文档与 `mesh-outbound-client.ini` 生成代码 **不删**，用开关挂载，直至 G7 30min 稳定。

## 建议顺序

1. 完成 **P0 重连止血** + **P1 InputOwnershipService**（消除 D-01b 丢弃）。
2. 本评估确认后：**Mac 单进程 PR** → G7 → Win。
3. 删除双进程栈与 relay（独立 commit，便于 bisect）。

## 结论（是否建议现在编码）

**不建议在 InputOwnership 与周期重连未收口前启动 O-25 编码**；单进程会放大现有「刷新/重启 outbound」与输入仲裁问题。确认本评估后，可从「Mac + 配置开关」做垂直切片。