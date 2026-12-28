> **执行状态（2026-12-28）**：**部分完成**。Step 1–4（契约/异步/ownership/host 瘦身/arch-lint 基线）已在 main 合入（见 `ARCH_STATUS` §6、基线 `4bba5b2`）。**Step 5（G5 + 三路故障隔离真机）未签收**；平台 `MSWindowsClipboard` 全格式路径、MB-CL 目录分路 → **`CLIPBOARD_PHASE1_STATUS.md` §6 Phase 1b**。下文保留原始任务描述。

任务：执行 Deskflow-Pro 架构整改 **Phase 1（剪贴板域真分路）**，根治「改一个连接问题影响双机粘贴、改粘贴影响文件复制、改文件复制影响图片粘贴」的级联故障。本单是 `docs/dev/CURSOR_PROMPT_ARCH_RECTIFY_2026-12-22.md` 的 Phase 1 强化执行单，不改 Phase 2–4 范围。

【背景与现场结论】
- 仓库：Deskflow-Pro（工作区根目录），基线 HEAD = `f613c61`。
- 完整审核与文件:行证据见 `docs/architecture/ARCH_REVIEW_2026-12-24.md`（先读）。
- 结论：不是「全混成一坨」，而是「DDD 骨架 + 共享内核 + 同步端口」中间态。规划上 `PRO_TARGET_ARCHITECTURE.md` §3.4 与 `docs/dev/clipboard_lazy_transfer.md` §0 决策 3 都要求文本/图片/文件三路独立，但代码里三者共用同一 `Clipboard` 槽位、同一 `ServerClipboardSlot`、同一 57 虚函数 `IClipboardHost` 与同一条同步 `FilePromiseFetch` 流程。
- 级联传导链（必须打断）：
  1. 连接/握手 → 能力位/lazy/seq 归零（`Server.cpp:2323/2338-2342/2359`、`Client::setOptions` 的 `5535297` 覆盖 hello 的 `m_enableClipboard`）→ 剪贴板槽位；
  2. `Server::syncClipboards()`（`:1559-1580`）同一循环内 `syncClipboardFileOffer(id)` 命中即 `continue`，跳过 eager 文本/图片；`ClipboardOrchestratorContentChanged.cpp:54-74/110-120` 一次变更同时覆盖全格式并清空全部 `fileOffer*`；`ClipboardOrchestratorGrab.cpp:28-41` 2 秒回声窗同时管三路 grab；
  3. `IClipboard.h:60-72` 一个 `Format` 枚举含 Text/HTML/Bitmap/PNG/.../FileList，`Clipboard.h` 一槽存全部格式；`IClipboardImageSync` 只是 `INonFileClipboardSync` 别名，`BarrierClipboardImageSync::pushToActive` 直接转发 `BarrierClipboardTextSync::pushToActive`，文本与图片没有独立管线。
- 本轮**禁止**继续在症状层叠补丁（如再扩 `IClipboardHost`、再加时间窗/中继分支/阈值）。
- **开工前先确认工作区**：当前磁盘有未提交的在途改动（`src/lib/deskflow/ipc/MeshOutboundClipboardRelay.*`、`Server.cpp`、`ClipboardOrchestrator*`、`ServerProxy.cpp`、`translations/deskflow_*.ts` 等）。先报告这些改动的归属与去留（提交 / 暂存 / 丢弃由用户决定），**不要**在在途 D-01 中继补丁上继续叠 Phase 1；`translations/*.ts` 一律不得混入本轮提交。

【第一步：加载规范，确认口径】
按顺序读：
1. `docs/architecture/ARCH_REVIEW_2026-12-24.md`（审核结论与证据）
2. `docs/architecture/ARCH_RECTIFY_2026-12-22.md`（§2.2 R-A/R-D、§3.1 剪贴板、§3.4 端口完整性、§3.6 中间态判定、§4 Phase 1、§5 G1/G2/G5）
3. `docs/architecture/PRO_TARGET_ARCHITECTURE.md`（§3.4 与 §3.4.1 三路隔离硬约束）
4. `docs/dev/clipboard_lazy_transfer.md`（§0 决策 3 与 §0.1 三路隔离契约）
5. `docs/design/USER_GOALS.md`（G7 已补全图片与三路故障隔离验收口径）
6. `docs/architecture/ARCH_STATUS.md`
7. `.cursor/skills/deskflow-pro-development/SKILL.md`、`reference.md`、`.cursor/skills/deskflow-pro-tech-guard/SKILL.md`

确认已切换到四条硬标准：**端口契约不阻塞、输入所有权单一决策者、策略与配置注入而非 Server 直读、端口无静默默认**；以及「不要中间态」（`ARCH_STATUS.md` 无 `partial`、同一能力只有一条生产路径、正确性不依赖时间窗/阈值/重试/sleep）。

【第二步：设计先于代码——把三路隔离写成可执行契约】
在 `src/lib/deskflow/clipboard/` 下先落接口与契约（可独立 commit）：
1. 明确三路各自的数据模型与端口：
   - `INonFileClipboardSync`（文本，eager）：只处理 `Format::Text`/`HTML`/`RTF`；
   - `IClipboardImageSync`（图片，eager）：只处理 `Format::Bitmap`/`PNG`/`GIF`/`SVG`/`JPEG`/`WebP`/`TIFF`，**不得是 `INonFileClipboardSync` 的别名，不得转发给文本实现**；
   - `IClipboardFilePort`（文件，lazy/promise）：只处理文件 offer / promise / 分块传输。
2. 三路各自持有独立的槽位状态与序号（文本/图片/文件互不覆盖、互不 `continue` 跳过），各自有独立启用开关与失败域：一路失败/清空/被拒不得影响另两路。
3. 删除 `IClipboardImageSync.h` 的 `using ... = INonFileClipboardSync;` 别名；`BarrierClipboardImageSync` 独立实现图片 marshall/unmarshall，`BarrierClipboardTextSync` 独立实现文本。
4. `Server::syncClipboards()` 拆成三路独立调用，禁止「文件 offer 命中即跳过文本/图片」的互斥结构；`ServerClipboardSlot` 拆分或保证三路状态字段物理隔离。
5. 契约写进头文件注释 + 单测可验证（fake 注入一路失败，另两路仍成功）。

【第三步：异步端口 + 所有权状态机 + 宿主瘦身】
按 `ARCH_RECTIFY_2026-12-22.md` §3.1 与 §4 Phase 1 执行，每步独立 commit：
1. **1.1 异步文件拉取端口**：`IClipboardFilePort.h` 用 `IFilePromiseProvider::fetchAsync(int, std::function<void(bool, std::vector<std::string>)>)` 替换同步 `FilePromiseFetch`；`ClipboardOrchestrator` 实现 provider（投递请求 + 注册回调，零 `wait_for`/`pumpOnce`/`sleep`/`condition_variable` 等待循环）；OSX/Win 适配器在 tap/hook 回调里只调用 `fetchAsync` 并立即返回；删 `ClipboardFileFetchState` 的 `cv`/`mutex` 等待循环。
2. **1.2 剪贴板所有权状态机**：`ClipboardOwnership { ownerPeerId, seq, origin: LocalUserCopy|RemoteOfferInstall|RemoteGrab }`；客户端仅 `LocalUserCopy` 上报 grab；offer 安装置 `RemoteOfferInstall`；删 `ClipboardOrchestratorGrab.cpp:28-41` 的 2 秒 `kOfferEchoIgnoreWindow` 与 `fileOfferSentAt/AtSet` 时间戳字段；删 `ContentChanged.cpp:66-74` 的 `scheduleSyncWhenMouseIdle()` 定时重试，改显式 `NeedsResolution` 状态。
3. **1.3 拆 57 虚函数 `IClipboardHost`**：按角色拆为 `IClipboardSlotStore`、`IPrimaryTransferPort`、`IPeerClipboardTransport`、`IClipboardPolicyView`、`IClipboardUiPort`；primary receive 与 senders 全部迁入 `ClipboardOrchestrator`（或 `FileTransferUseCase`）；`ServerClipboardHost` 退化为薄适配器；`NullClipboardHost` 同步瘦身；`ARCH_STATUS.md` 中 `ClipboardOrchestrator` 由 `partial` → `as-built`。
4. **1.4 端口无静默默认**：`IPlatformComputer::fileClipboardPromiseActive()` 改纯虚或由 `IClipboardFilePort::promiseActive()` 纯虚承担；`PlatformClipboardModuleRegistry` 非 fallback 工厂失败 `LOG_ERR` + 启动自检失败，不再静默 `isFallback()`；`SafeClipboardFilePort` 保留 try/catch 但记 `LOG_ERR` 一次。

【第四步：守门规则与单测（缺一不可）】
1. `tools/ai/arch-lint.sh` 新增 FAIL 规则（对齐 `ARCH_RECTIFY` §3.4 + 三路隔离）：
   - `ClipboardOrchestrator*` / `IClipboardFilePort.h` 禁 `wait_for` / `sleep_for` / `pumpOnce` / `condition_variable` 等待循环；
   - 禁 `IClipboardImageSync.h` 出现 `using IClipboardImageSync = INonFileClipboardSync` 或 `BarrierClipboardImageSync` 调用 `defaultNonFileClipboardSync`；
   - 禁 `Server::syncClipboards` 中 `syncClipboardFileOffer` 命中后 `continue` 跳过 `pushToActive`；
   - 禁 `IClipboardHost.h` 恢复为单接口 >40 个纯虚函数；
   - `server/Server.cpp` 禁 `Settings::value(`、禁 `static const .*Registry`；
   - 禁 `fileClipboardPromiseActive()` 带默认实现。
2. `tools/ai/pro-test.sh` 纳入新单测：`AsyncFilePromiseTests`（回调线程、取消、超时、tap 零阻塞）、`ClipboardOwnershipTests`（echo、对端新复制、空剪贴板、promise active）、`ClipboardThreeWayIsolationTests`（三路独立 marshall、一路失败另两路成功、独立开关）、`PlatformPortContractTests`。
3. 每个 commit 跑 `bash tools/ai/arch-lint.sh`（exit 0）与 `bash tools/ai/pro-test.sh`（全绿）。

【第五步：验收（产品级，证据为原始日志与命令输出）】
- 双机同 SHA 部署（`pro-deploy.sh` + `win-deploy.sh`），两端启动日志含同一 commit SHA；
- `ARCH_RECTIFY` §5 G5 全项：文本双向（中文/emoji）、图像双向（截图）、文件双向（单/多文件、Win 延迟渲染源、Mac Finder→Win 资源管理器）、≥50MB 粘贴期间 tap 不超时、复制后立即切屏再粘贴、对端新复制不被吞、空剪贴板不覆盖对端、无 `clipboard 0 has files but path read failed`；
- **三路故障隔离专项**：分别人为禁用/失败文本、图片、文件一路，验证另两路仍双向可用；证明改任一路不再影响另两路；
- `quartz event tap was disabled by timeout` = 0；`arch-lint.sh` exit 0（含新规则）、`pro-test.sh` 全绿；
- `ARCH_STATUS.md` 无 `partial`、`git status` 干净（无 `translations/*.ts`、`*.dmg`、`.workbuddy-ai/`）。

【输出格式】
1. 每步 commit 列表（SHA + 一句话 + 触达文件数）
2. 三路隔离契约落地对照表（文本/图片/文件 × 端口/数据模型/序号/开关/故障域）
3. arch-lint 新增规则清单与 pro-test 新增单测清单（含实际输出）
4. 双机 G5 + 三路故障隔离专项原始日志时间窗
5. `ARCH_STATUS.md` 更新结果（确认无 `partial`）
6. 一句话结论：级联故障是否已打断、是否具备进入 Phase 2 的条件

【禁止】
- 不调阈值（`kOfferEchoIgnoreWindow` / `kMeshBorderSwitchGraceMs` / `kReclaim*` / `kInactivityTimeout`）、不加 `sleep`/`pumpOnce`/重试/时间窗守卫。
- 不扩 `IClipboardHost`、不新增中继分支或 `enableClipboard` 覆盖式补丁。
- 不进入 Phase 2（输入所有权 / O-25 单进程双角色）、不部署到 `/Applications/Deskflow-TIS.app`。
- 不改 `translations/deskflow_*.ts`；不提交 `*.dmg` 与 `.workbuddy-ai/`。
- 引用必须带文件路径与行号；不要口头描述代替证据。
