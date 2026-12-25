任务：确认 O-25 评估、否掉开关回退方案，然后执行架构整改 **Phase 2.1 / 2.2（输入所有权单一状态机）**，以单一状态机替换 D-01b 启发式仲裁补丁栈。**注意**：日志里的 `mesh D-01b: drop injected` 是 `MeshInputOwnership.cpp:67-81` 对 `!localPhysical` 注入回流事件的刻意丢弃（防回流），**不是已确认的用户故障，不得把它当作 bug 或设为「归零」目标**。本轮**不编码 O-25 单进程双角色**（留到 Phase 2.3 + 垂直切片），不改 Phase 3。

【一、对 O-25 评估的裁定】
- 已读 `docs/architecture/O25_SINGLE_PROCESS_ASSESSMENT.md`（56 行）。**认可其结论**：「不建议在 InputOwnership 与周期重连未收口前启动 O-25 编码」；认可它按闸门停在评估、未擅自编码 O-25。
- **否决 §45–46 的 `feature/o25-single-core` 开关方案**：该方案「保留开关、false 恢复双进程」违反 `ARCH_RECTIFY_2026-12-22.md` §3.6「**禁止以默认关闭的新开关保留旧路径**」与「不要中间态」。回滚一律靠**独立 commit 回退点**，不引入双路径开关。把 §45–46 从评估文档中删掉，改为「回滚 = 独立 commit 回退 + 保留前一 commit 为 main 可回退点」。
- 事件循环合并方式、触点清单、风险缓解三项保留，作为 Phase 2.3 的输入。

【二、本轮范围：Phase 2.1 / 2.2】
依据 `docs/architecture/ARCH_RECTIFY_2026-12-22.md` §3.2.1、§4 Phase 2.1/2.2、§5 G3/G4；真源 `PRO_TARGET_ARCHITECTURE.md` §3.3；纪律 `.cursor/skills/deskflow-pro-development/SKILL.md`、`.cursor/skills/deskflow-pro-tech-guard/SKILL.md`。

1. **2.1 新建纯领域 `InputOwnershipService`**（`src/lib/deskflow/input/`，无 Qt、无平台头、无 Settings）：
   - 输入事件：`LocalPointerMove/Button/Wheel/Key`、`RemotePointerMove/Button/Wheel/Key`、`PeerDisconnected`、`ExplicitSwitch(peer)`、`PanicKey`。
   - 输出命令：`InjectLocal`、`ForwardToRemote(peer)`、`Drop`、`SwitchActiveTo(peer)`、`SwitchActiveToLocal`。
   - 规则（**无时间窗、无位移阈值、无重试次数**）：本地物理输入永远拥有所有权并立即 reclaim；远端输入永不触发本机越界切屏；非 active 的远端输入丢弃；peer 断开所有权回本地；panic 强制回本地。
   - 表驱动单测 `InputOwnershipServiceTests` 覆盖 D01-1~7 场景序列（含交叉态、连续 20 次来回、断开重连）。

2. **2.2 `Server.cpp` 改为「采集 → 服务 → 执行」**：
   - 触点：`onKeyDown/Up`（:1677/:1717）、`onMouseDown/Up`（:1859/:1891）、`onMouseMove*`（:1920/:1937/:2098/:2101）、`onMouseWheel`（:2290）、`avoidJumpZone`（:821）、`isSwitchOkay` 附近（:931-951）。
   - 删除 D-01b 补丁栈：`m_meshSuppressedKeyButtons`、`m_meshSuppressedMouseButtons`、`kMeshBorderSwitchGraceMs`、`kReclaimPrimaryAfterSwitchMs`、`kReclaimPrimaryMinMotion`、`nudgeCursorOffJumpZone`、`avoidJumpZone` 的 mesh 特判、`shouldReclaimPrimaryFromMeshPointer` 及所有 `mesh D-01b: drop injected` 分支。
   - `ipcMeshOutboundPeerConnectedForArbitration()`（`CoreIpc.cpp:40`）只可作为「本机是否有出站会话」的事实输入，**不参与所有权规则**；本轮仍保留双 core 传输，Phase 2.3 再一并删除 IPC 原子与第二进程。

3. **守门与单测**：`tools/ai/arch-lint.sh` 增 FAIL 规则——`server/Server.cpp` 禁 `mesh D-01b` / `drop injected` / `m_meshSuppressed` / `nudgeCursorOffJumpZone`；`tools/ai/pro-test.sh` 纳入 `InputOwnershipServiceTests`；每步独立 commit 跑 `arch-lint.sh` exit 0、`pro-test.sh` 全绿。

【三、验收（原始日志与命令输出，不接受口头描述）】
- 双机同 SHA 部署（`pro-deploy.sh` + `win-deploy.sh`），两端启动日志含同一 commit SHA。
- **G3 / D01-1~7**：单次越界仅 1 次 switch、5s 内无反向 switch/reclaim；对端注入真实生效（移动/点击/键盘）；反向同；连续 20 次来回无回跳；无双边 `grabbed clipboard … from` 自机自抓；交叉态规则正确；双机空闲 5 分钟无异常重连。
- **输入行为专项**：不再出现 `mesh D-01b: drop injected` 这类补丁栈日志（因整栈已删，输入决策改由 `InputOwnershipService` 输出命令统一给出）；注意这**不等于**「注入事件必须全部放行」，防回流语义仍须由单一状态机的 `Drop` 命令正确实现，并以 D01-1~7 与用户实测为准。
- `arch-lint.sh` exit 0（含新规则）、`pro-test.sh` 全绿；`ARCH_STATUS.md` 对应 D-01 项更新，仍 `partial` 的列明待 Phase 2.3 收口的部分。

【四、输出格式】
1. commit 列表（SHA + 一句话 + 触达文件数）
2. `InputOwnershipService` 状态机与命令映射表
3. `Server.cpp` 删除清单（分支/常量/函数，带行号）
4. arch-lint 新规则与 pro-test 输出
5. 双机 D01-1~7 + 现场故障专项原始日志时间窗
6. 一句话结论：D-01b 补丁栈是否已由单一状态机替换、D01-1~7 是否通过、是否具备进入 Phase 2.3 的条件

【五、禁止】
- **不编码 O-25 单进程双角色**、不删第二进程 / `mesh-outbound-client.ini` / `MeshOutboundProcess` / relay（Phase 2.3 范围）。
- 不调阈值（`kMeshBorderSwitchGraceMs` / `kReclaim*` / `10000` / `5000` / `3000` 等）、不加 `sleep`/`pumpOnce`/重试/时间窗守卫；不引入 `feature/o25-single-core` 之类双路径开关。
- 不改 `translations/deskflow_*.ts`；不提交 `*.dmg` 与 `.workbuddy-ai/`；不覆盖 `/Applications/Deskflow-TIS.app`；不动稳定线 `ninghonggang/deskflow`。
- 开工前先报告 `translations/deskflow_*.ts` 未提交改动的归属与去留（由用户决定），不混入本轮提交。
- 引用必须带文件路径与行号；不得跳过 `arch-lint.sh` / `pro-test.sh` 直接部署。
