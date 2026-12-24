# 交给 Cursor：按更新后的开发 skill 复核当前架构与止血修复（只读）

> 用法：直接把下面代码块整段粘贴给 Cursor，或让它读本文件。  
> 性质：**只读复核，本轮不要修改任何代码或文档**。输出结论与下一步后等我确认。

---

```text
任务：按更新后的 Deskflow-Pro 开发 skill 与整改总纲，只读复核当前代码库，输出结构化差距清单与下一步建议。本轮禁止修改任何代码、文档或配置。

【背景】
- 仓库：Deskflow-Pro（工作区根目录），当前 HEAD = 19798be。
- 我已把 .cursor/skills/deskflow-pro-development/SKILL.md 与 reference.md 按 docs/architecture/ARCH_RECTIFY_2026-12-22.md（整改总纲）对齐更新，消除了旧 WP-0..WP-5 / partial / Null 本体继续跑 / arch-lint WARN 等过时口径。
- 另新增 .cursor/skills/deskflow-pro-tech-guard/SKILL.md（技术硬约束与踩坑速查：OpenSSL 非阻塞握手、Qt 线程亲和、CGEventTap 非阻塞、GUI 日志热路径、macOS activationPolicy、线协议定宽整数），并由主开发 skill 交叉引用。
- 最近三个止血 commit：
  - b717321 fix(net): restore TLS application data polling after cc1c1a5
  - 88fffc2 fix(gui): cache log prefs and cap LogWidget flush batch
  - 19798be fix(gui): keep macOS Dock icon when hiding main window to tray

【第一步：加载规范，确认口径一致】
按顺序读：
1. .cursor/skills/deskflow-pro-development/SKILL.md
2. .cursor/skills/deskflow-pro-development/reference.md
3. .cursor/skills/deskflow-pro-tech-guard/SKILL.md（技术硬约束；核对其中每条证据与当前代码是否属实，尤其 SecureSocket.cpp:592-624、QtPlatformEventPump.cpp:15-18、CoreProcess.cpp:128/136、LogWidget.cpp:41-43/70-93、OSXHelpers.mm:106-115、MainWindow.cpp 的 19798be 改动）
4. docs/architecture/ARCH_RECTIFY_2026-12-22.md（尤其 §3 目标架构、§3.4 端口完整性、§3.6 中间态判定、§4 分阶段、§5 发布闸门）
5. docs/architecture/ARCH_STATUS.md
6. docs/design/USER_GOALS.md（产品唯一闸门 G1–G8）

确认你已经切换到新口径，特别是这四条硬标准：
- 端口契约不阻塞（IFilePromiseProvider::fetchAsync，零 wait_for/pumpOnce/sleep 轮询，tap/hook 回调零阻塞）
- 输入所有权只有一个决策者（InputOwnershipService 单一状态机，删除 D-01b 阈值/grace/nudge/reclaim 补丁栈；终局 O-25 单进程双角色）
- 策略与配置注入而非 Server 直读（SwitchPolicy 注入、SwitchConditionRegistry::fromPolicy、SwitchDecision 同时给 allowed 与 reason；Server.cpp 内零 Settings::value、零 static const Registry）
- 端口无静默默认（纯虚 + 启动自检，非 fallback 工厂失败 LOG_ERR，不再 isFallback() 静默降级 / Null 本体继续跑）

若你在项目其他文档（如 PRO_TARGET_ARCHITECTURE.md、DESKFLOW_PRO_ARCHITECTURE.md、CURSOR_HANDOVER_ARCH_FIX.md、MESH_DEVELOPMENT_TRACKER.md、AI_HANDOVER.md、.cursor/rules/*）里发现与新 skill / 整改总纲冲突的旧表述，逐条列出来（文件:行 + 原文 + 建议改法），但本轮不要改。

【第二步：复核三个止血 commit 的实际效果与回归风险】
逐行看：
- git show b717321（src/lib/net/SecureSocket.cpp）：确认是否真正恢复了 TLS 握手后的应用数据 poll（读/写标志），且不回到 a20c531 的 WANT_ACCEPT writable-poll 自旋、不破坏 cc1c1a5 的 steady_clock 15s 超时与 SSL_set_fd 只绑一次。对照现场要求：Barrier hello 不再出现 "new client is unresponsive" 每 3 秒重连风暴。
- git show 88fffc2（CoreProcess.cpp/.h、MeshOutboundProcess.cpp/.h、LogWidget.cpp/.h）：确认是否消除了日志热路径逐行 Settings::value、是否限制了 LogWidget 批量 flush 行数与 WidgetWidth 换行重排开销，评估在重连风暴下 GUI 仍是否会 beachball。
- git show 19798be（src/lib/gui/MainWindow.cpp）：确认隐藏到托盘时是否保持 NSApplicationActivationPolicyRegular、Dock 图标常驻、菜单栏图标保留，且不破坏 CloseToTray 行为。

对每个 commit 给出结论：达成目标 / 部分达成 / 未达成 / 引入新回归，附代码依据（文件:行）。

【第三步：按四条硬标准逐条扫描当前代码，给符合度与差距】
每条给出 as-built 证据（文件:行）与距目标态的差距，并标出对应整改 Phase：
1. 同步端口契约：IClipboardFilePort.h 的 FilePromiseFetch、ClipboardOrchestratorFileClipboard.cpp 的 wait_for/pumpOnce、OSXClipboardFileAdapter.mm 的 GCD 主线程/后台线程派发、OSXComputer.mm 的 tap 回调。
2. 单一输入所有权：Server.cpp 的 onMouseMovePrimary/Secondary/onKey*/onMouseWheel、MeshInputOwnership、D-01b 相关阈值常量与 IPC 原子、isSwitchOkay；当前是否仍是双 core + IPC 仲裁。
3. 策略注入：Server.cpp 是否仍直读 Settings::value、static const SwitchConditionRegistry、blocked 原因二次判定；SwitchEvaluationContext 是否仍塞开关位。
4. 端口无静默默认：IPlatformComputer.h 的 fileClipboardPromiseActive() 默认值、PlatformClipboardModuleRegistry 的 isFallback()、SafeClipboardFilePort 的错误处理、IClipboardHost.h 57 虚函数肥宿主、IClipboardImageSync.h 别名现状。

【第四步：工具链与闸门差距】
- 执行 bash tools/ai/arch-lint.sh 与 bash tools/ai/pro-test.sh，记录实际 exit code 与输出。
- 对照 ARCH_RECTIFY_2026-12-22.md §3.4 要求的 6 条新增 FAIL 规则，指出 tools/ai/arch-lint.sh 当前缺哪几条（当前仅见 mesh 基础设施、lazy 原子、policy sync 点等规则）。
- 对照 ARCH_STATUS.md，列出仍为 partial 的能力项，按 Phase 0–4 映射，指出哪一阶段已具备启动条件、哪一阶段被哪一步阻塞。

【输出格式】
1. 口径一致性结论（是否已切换到新 skill；发现的其他文档冲突清单）
2. 三个止血 commit 复核表（commit / 目标 / 结论 / 代码依据 / 风险）
3. 四条硬标准符合度表（标准 / 现状证据 / 差距 / 对应 Phase）
4. arch-lint / pro-test 实际结果与缺失规则清单
5. 按 Phase 0–4 的下一步执行建议（明确先做哪一步、为什么、验收标准）
6. 一句话总体结论：当前是否已具备进入架构整改 Phase 0/1 的条件

【禁止】
- 本轮不要修改任何代码、文档、配置；不要执行部署（pro-deploy/win-deploy）。
- 不要调阈值（kMeshBorderSwitchGraceMs / kReclaim* / kOfferEchoIgnoreWindow 等）、不要加 sleep/pumpOnce/重试。
- 不要改 translations/deskflow_*.ts；不要提交 *.dmg 与 .workbuddy-ai/；不要覆盖 /Applications/Deskflow-TIS.app。
- 报告要精确，引用必须带文件路径与行号；不要口头描述代替证据。
```
