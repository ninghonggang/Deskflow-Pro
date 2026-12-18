# Cursor 交接：架构整改执行单（DDD / 策略 / 插件 + 设计补强）

> **给你的角色**：你是 Deskflow-Pro 的实现者。本文件是用户审阅后的整改执行单；**先读本文件 + `docs/architecture/ARCH_REVIEW_2026-12-18.md`**，再动手。
> **工作区**：`/Volumes/NhgWork/01-work/99-我的资料/MyProgram/001-Deskflow/Deskflow-Pro`（只改本仓库）。
> **真源优先级**：`docs/design/USER_GOALS.md`（产品闸门）> 本文件 / `ARCH_REVIEW_2026-12-18.md`（整改范围）> `docs/design/MESH_PRODUCT_SPEC.md`（规格）> `.cursor/skills/deskflow-pro-development/SKILL.md`（编码规范，按 WP-0 校准后）。
> **外部参考**：`WorkBuddy/2026-12-17-14-10-08/ShareMouse-Intel/FACTS.md`（只读；引用事实用 `SM-*` ID；**不复制代码/密钥，不进运行时**）。

---

## 0. 必读（按顺序，≤10 分钟）

1. `docs/architecture/ARCH_REVIEW_2026-12-18.md`（根因、WP、设计问题 D-01..D-12）
2. `docs/design/USER_GOALS.md`（G1–G8、§4 Out of scope）
3. `.cursor/skills/deskflow-pro-development/SKILL.md` + `reference.md`（注意：WP-0 会校准其中过期内容，**以 WP-0 修订后的为准**）
4. `docs/architecture/PRO_TARGET_ARCHITECTURE.md`
5. `docs/design/MESH_PRODUCT_SPEC.md`、`docs/design/MESH_DEVELOPMENT_TRACKER.md`
6. `docs/dev/clipboard_lazy_transfer.md`（剪贴板行为，改 WP-1/2/4 前必读）

---

## 1. 硬约束（违反即返工）

- **只改 Deskflow-Pro**；不动 `ninghonggang/deskflow`、`deskflow-src`、`/Applications/Deskflow-TIS.app`。
- **构建只用 `build-pro/`**；验证跑 `bash tools/ai/pro-test.sh`。
- **不主动 `git commit` / `git push`**，除非用户明确要求；提交时**只 add 自己改的文件**，不提交 `translations/deskflow_*.ts`。
- **不新增“预留接口”**：任何新端口/接口必须同时有实现 + 接线 + 单测；否则不写。
- **不保留死代码**：被替代的旧路径要删（或先委托再删），不允许“新旧并存无期限”。
- **不改线协议**（本次只改实现与文档；`kMsgDHostState` 仅写设计草案并登记，不落代码）。
- **不引入动态 `dlopen`**、不改 QML、不改 24800/24801 端口。
- **不把 ShareMouse 逆向产物/文本协议/默认明文/无认证发现引入代码**；只借能力语义。
- 每个 WP **单独 commit**（用户允许后），commit message 写 **why**（如 `refactor(clipboard): make ClipboardOrchestrator sole lazy-flag owner (WP-1)`）。

---

## 2. 执行顺序与检查点

```
WP-0 规范校准（先做，防照错文档改）
  ↓
WP-1 剪贴板策略收口 + 全局原子退役（P0）
  ↓
WP-2 插件工厂产真适配器（P0）
  ↓
WP-3 Safe 异常边界 + OSX adapter 去静态（P0）
  ↓
WP-4 Server/Client 平台分支 + Orchestrator 扩权（P1）
  ↓
WP-5 mesh 领域净化 + 小缺陷（P1）
  ↓
WP-6 设计补强（P1，改文档；可与 WP-4/5 并行）
```

**检查点规则**：每个 WP 完成后，先输出「改动文件 + 验收命令输出 + 未决问题」；遇到下列情况**停下来问用户**，不要自行拍板：
- 删除 vs 实现死接口（WP-1 默认删除，但需用户确认一次）；
- WP-2 中 `IPlatformComputer` 签名不足、需要改 `IPlatformComputer.h` 公开接口；
- WP-4 委托迁移超出剪贴板文件分支（例如牵连 `Client` 握手/`Proxy`）；
- WP-6 中任何与 `USER_GOALS.md` G1–G8 或 §4 冲突的措辞。

---

## 3. WP-0 · 规范与状态校准（文档，先做）

**目标**：让 skill/架构文档不再“把 to-be 写成 as-built”，并让 TRACKER 不再虚标 done。

**改动文件**
- `.cursor/skills/deskflow-pro-development/SKILL.md`
- `.cursor/skills/deskflow-pro-development/reference.md`
- `.cursor/rules/deskflow-pro-design-governance.mdc`（仅阅读顺序/编号对齐）
- `docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md`（章节编号、§3.2 表述）
- `docs/design/MESH_DEVELOPMENT_TRACKER.md`
- 新建 `docs/architecture/ARCH_STATUS.md`

**步骤**
1. `SKILL.md`：给 §2/§3/§4 表中每个类型加 `[as-built]` / `[partial]` / `[to-be]` 标记：
   - `FileClipSession`、`FileDescriptor`、`IFileTransferUI`、`LazyFileTransport`、`EagerFileTransport`、`TransferPolicy::decide(ClipboardPayload)`、`IDiscoveryTransport`、`IUiThemePort`（实际 `IUiTheme`）→ 标 `[to-be]` 或删除；说明现状对应物（`fileclip::Receiver/Sender/Manifest`、`IUiTheme`、`IFileClipTransport` 仅 `isLazy()` 标记且零引用待 WP-1 处理）。
   - 修正 `** never **` 为正常中文/加粗。
2. `SKILL.md` §4 规则改写：
   - 原文“模块不得写 `lazyFileClipboard()` 全局原子”改为：
     > **禁止新增**对 `lazyFileClipboard()` / `setLazyFileClipboard()` 的直接读写；唯一写点 = `ClipboardOrchestrator`；存量调用点列于 `docs/architecture/ARCH_STATUS.md` 豁免表，按 WP-1 逐项清零。
   - 新增 §2.1「Qt 与基础设施边界」：领域层**允许** Qt 基础类型（`QString/QVector/QRect`）；**禁止** `Settings`、`QSettings`、`QNetworkInterface/QHostAddress`、`QFile/QDir/QStandardPaths`、`IPC` 直接出现在 `src/lib/deskflow/{mesh,clipboard,connection,pairing}/` 的领域逻辑中（适配器/`gui`/`platform`/`net` 允许）。
   - 新增 §2.2「四域最小 DDD 表」：Connection / Layout / Input / Clipboard 各自的聚合、值对象、端口、适配器、禁止项（可从 `PRO_TARGET_ARCHITECTURE.md §3` 摘录并标注状态）。
   - §6 开发流程补：改完必须跑 `bash tools/ai/pro-test.sh` 与 `bash tools/ai/arch-lint.sh`（WP-1 会创建该脚本）。
3. `reference.md`：§5 状态改为真实：1 骨架 / 2-3 双路径（待 WP-2）/ 4 仅 legacy 布尔映射 / 5 仅包全局开关（待 WP-1）；决策树加“Settings/QSettings/网络接口 → 适配器，不进领域”。
4. `DESKFLOW_PRO_ARCHITECTURE.md`：章节编号重排（§8 挪到 §5 之后，或改 governance 引用）；§3.2 删除“唯一入口/已实现”过度表述，改为“WP-2 完成后成立”。
5. `MESH_DEVELOPMENT_TRACKER.md`：
   - 顶部补“状态定义”：`done` = 代码 + 接线 + 单测；`verified` = 真机签字；**只有接口/Null 实现 = `partial`**。
   - `M3-3`、`M4-1`、`M4-2`、`M3-1` → `partial` 并备注原因；`MB-CL1` → `todo`（WP-1 决定删/做后更新）。
6. 新建 `ARCH_STATUS.md`：表格列「类型/接口 | 位置 | 状态(as-built/partial/dead/to-be) | 调用点/豁免 | 负责 WP」。

**验收**
```bash
grep -n "as-built\|to-be\|partial" .cursor/skills/deskflow-pro-development/SKILL.md | head
grep -n "FileClipSession\|IUiThemePort\|IFileTransferUI" .cursor/skills/deskflow-pro-development/*.md
# 期望：每处都有 [to-be] 或已删除
```

---

## 4. WP-1 · 剪贴板策略收口 + 全局原子退役（P0）

**目标**：消除“死策略接口 + 全局开关被到处读写”，让 `ClipboardOrchestrator` 真正成为唯一决策/写入点。

**改动文件（预计）**
- 删除或实现：`src/lib/deskflow/clipboard/IFileClipTransport.h`、`INonFileClipboardSync.h`、`IClipboardImageSync.h`（及 `CMakeLists.txt` 对应条目；`CapabilityFlags.h` 未用常量按需清理）
- `src/lib/deskflow/clipboard/ClipboardOrchestrator.{h,cpp}`
- `src/lib/deskflow/FileClipboard.{h,cpp}`（仅保留定义/访问器，见步骤 2）
- `src/lib/deskflow/IClipboard.cpp`、`src/lib/platform/OSXClipboard.cpp`、`src/lib/platform/MSWindowsClipboard.cpp`、`src/lib/platform/MSWindowsComputer.cpp`
- `src/lib/client/Client.cpp`
- `src/unittests/deskflow/ClipboardCapabilityTests.cpp`（补用例）
- 新建 `tools/ai/arch-lint.sh`

**步骤**
1. **先向用户确认一次**：三个死接口默认**删除**（git 历史可恢复）；如用户要保留，则必须同时落 `LazyFileClipTransport`/`EagerFileClipTransport` 实现并接线（工作量大，不推荐本次）。
2. `FileClipboard.{h,cpp}`：`setLazyFileClipboard` 不再对外公开（改为 `friend` 或仅通过 `ClipboardOrchestrator` 的私有通道；最简：把原子移到 `ClipboardOrchestrator.cpp` 匿名命名空间，`FileClipboard` 只保留 `lazyFileClipboard()` 读取或干脆把读取也改成参数注入——**推荐后者**：见步骤 3 的注入方案，二选一后全仓统一）。
   - 方案 A（最小改动）：`ClipboardOrchestrator` 持有 `std::atomic<bool>` 静态/单例，提供 `lazyFileClipboardEnabled()` / `setLazyFileClipboardEnabled(bool)`；`FileClipboard.cpp` 删全局原子，`lazyFileClipboard()` 转发到 Orchestrator 静态访问器。
   - 方案 B（更纯）：`IClipboard::copy` / 平台 clipboard 从参数/构造注入 `bool lazyFileClip`；需要改 `IClipboard` 调用链，风险高。**本次选 A**，并在 `ARCH_STATUS.md` 记“全局原子迁入 Orchestrator 单点，长期目标 B”。
3. `ClipboardOrchestrator` 新增：
   ```cpp
   bool lazyFileClipboardEnabled() const;
   void syncClientLazyFileClipboard(bool serverSupportsLazy, CapabilitySet localCaps);
   ```
   `syncLazyFileClipboard(peers)` 保持；内部写 `setLazyFileClipboardEnabled(lazy)`（唯一写点）。
4. `Client.cpp:598-602` 改调 `m_clipboardOrchestrator.syncClientLazyFileClipboard(m_serverFileClipboard, localCaps)`（若 Client 无 Orchestrator 成员则新增一个，构造在 `Client` 内）；`Client.cpp:657-658` 改调 `syncClientLazyFileClipboard(false, 0)`。
5. 读取方：`IClipboard.cpp:210` 不能直接读全局——若选 A，可继续经 `ClipboardOrchestrator::instance()` 访问器读取（并在 `ARCH_STATUS` 标注“待 B 注入”）；**必须**去掉平台宏/平台头依赖，且 `IClipboard.cpp` 不再 `#include "deskflow/FileClipboard.h"` 的 `setLazy...` 写路径。平台 clipboard（OSX/Win）同理改调访问器。
6. 新建 `tools/ai/arch-lint.sh`：
   ```bash
   #!/usr/bin/env bash
   set -euo pipefail
   fail=0
   # 1) lazy flag 唯一写点
   hits=$(grep -rn "setLazyFileClipboard" src/lib --include=*.cpp --include=*.h --include=*.mm | grep -v "clipboard/ClipboardOrchestrator" || true)
   [ -n "$hits" ] && { echo "[FAIL] setLazyFileClipboard outside Orchestrator:"; echo "$hits"; fail=1; }
   # 2) 领域层不得直连基础设施
   hits=$(grep -rn "QSettings\|QNetworkInterface\|common/Settings.h" src/lib/deskflow/mesh --include=*.cpp --include=*.h | grep -v "Adapter\|Store" || true)
   [ -n "$hits" ] && { echo "[WARN] mesh domain infra usage:"; echo "$hits"; }
   # 3) Server.cpp 剪贴板区不得再出现平台宏（WP-4 后启用为 FAIL）
   exit $fail
   ```
   接入 `pro-test.sh` 末尾（若不想改 pro-test，至少写进 `SKILL.md` 必跑清单）。
7. 单测：`ClipboardCapabilityTests` 增 `clientLazyDecision`（server 支持 + 本机 caps 全 → true；缺 Promise → false；server 不支持 → false），并验证 `syncLazyFileClipboard` 对 `lazyFileClipboardEnabled()` 的写读一致。

**验收**
```bash
bash tools/ai/arch-lint.sh
grep -rn "setLazyFileClipboard\|lazyFileClipboard" src/lib --include=*.cpp --include=*.h --include=*.mm
# 期望：写点仅 ClipboardOrchestrator.cpp；读点仅 Orchestrator 访问器 + 已登记调用方
bash tools/ai/pro-test.sh
```

---

## 5. WP-2 · 插件工厂产真适配器（P0）

**目标**：`IPlatformClipboardModule::createFilePort` 返回**真正的平台适配器**，`Computer` 不再内部 new 适配器、不再回退旧 `m_computer`。

**改动文件**
- `src/lib/deskflow/clipboard/MacClipboardModule.cpp`、`WinClipboardModule.cpp`
- `src/lib/platform/OSXComputer.{h,mm}`、`MSWindowsComputer.{h,cpp}`
- `src/lib/deskflow/Computer.cpp`
- `src/lib/deskflow/clipboard/PlatformComputerFilePort.{h,cpp}`（删除或降级为兼容桥）
- `src/lib/deskflow/clipboard/PlatformClipboardModuleRegistry.cpp`（如删桥）
- `src/unittests/deskflow/ClipboardModuleRegistryTests.cpp`

**步骤**
1. `MacClipboardModule::createFilePort(IPlatformComputer *computer)`：`return std::make_unique<OSXClipboardFileAdapter>(static_cast<OSXComputer*>(computer));`（需在 macOS 条件编译/源文件中 include `platform/OSXClipboardFileAdapter.h`；模块文件本身是跨平台编译的，可用工厂函数 `createOSXClipboardFilePort(IPlatformComputer*)` 声明在 `OSXClipboardFileAdapter.h`，模块调用它，避免模块 include AppKit）。
   - 同型：`WinClipboardModule` 调 `createMSWindowsClipboardFilePort(computer)`。
   - 若 `computer == nullptr` 仍返回 `NullClipboardFilePort`。
2. `OSXComputer`：删除成员 `m_fileClipAdapter` 的 `make_unique`，改为**由 `Computer` 注入的 port 使用**？——注意 `OSXComputer` 内部仍需要 adapter 做 poll phase / event tap 回调。两种做法：
   - **做法 1（推荐，改动小）**：`OSXComputer` 保留 `m_fileClipAdapter` 作为自身实现细节；模块工厂不再另建 adapter，而是返回一个薄适配器 `PlatformComputerFilePort` **但** `Computer` 不再回退 `m_computer`，且 `PlatformComputerFilePort` 仅剩这一处用途（在 `ARCH_STATUS` 标注为“过渡桥”）。
   - **做法 2（彻底）**：模块创建 `OSXClipboardFileAdapter`，通过 `OSXComputer::setFileClipPort(IClipboardFilePort*)` 让 Computer 复用同一实例；`OSXComputer::getClipboardFilePaths/setFilePromise/clearFilePromise` 改为调用注入的 port；`Computer::m_fileClipPort` 与 `OSXComputer` 共用（需处理所有权：port 由 `Computer` 持有，`OSXComputer` 持裸指针）。
   - **本次选做法 2**；若发现 `OSXComputer` 生命周期/构造顺序冲突（port 需要 computer，computer 需要 port），改为做法 1 并在输出里说明。
3. `Computer.cpp`：
   - `getClipboardFilePaths`：删除 `return m_computer->getClipboardFilePaths(...)` 回退；port 不支持直接返回 false。
   - `setFilePromise`：删除自身 `hasAll(capabilities(), kPlatformFilePromise)` 检查（由 `SafeClipboardFilePort` 统一）；直接 `return m_fileClipPort->setFilePromise(...)`。
   - `clearFilePromise`：只调 port 一次，删除 `m_computer->clearFilePromise()`。
4. 删除 `PlatformComputerFilePort`（做法 2 后零引用）；若做法 1，则保留并在类注释标“过渡桥，WP-5 后移除”。
5. 单测：`ClipboardModuleRegistryTests` 增：macOS/Windows 下 `createSafeFilePort(&fakeComputer)` 的 `capabilities()` 非 0（可用测试桩 computer 或仅验证动态类型）；`safePortSurvivesFailingInner` 改为真抛异常（见 WP-3）。

**验收**
```bash
grep -rn "m_computer->getClipboardFilePaths\|m_computer->setFilePromise\|m_computer->clearFilePromise" src/lib/deskflow/Computer.cpp
# 期望：0 命中
grep -rn "PlatformComputerFilePort" src/lib
# 期望：0（做法 2）或仅定义+1 处使用（做法 1，需在输出说明）
bash tools/ai/pro-test.sh
```

---

## 6. WP-3 · Safe 异常边界 + OSX adapter 去静态 + 注册表健壮性（P0）

**改动文件**
- `src/lib/deskflow/clipboard/SafeClipboardFilePort.cpp`
- `src/lib/platform/OSXClipboardFileAdapter.{h,mm}`、`src/lib/platform/OSXComputer.mm`
- `src/lib/deskflow/clipboard/IPlatformClipboardModule.h`、`NullClipboardModule.h`、`PlatformClipboardModuleRegistry.{h,cpp}`
- `src/unittests/deskflow/ClipboardModuleRegistryTests.cpp`

**步骤**
1. `SafeClipboardFilePort`：每个 override 方法用 `try { ... } catch (const std::exception &e) { LOG_WARN(...); return false; } catch (...) { LOG_WARN(...); return false; }`（`clearFilePromise` 返回 void 则只记日志）；`capabilities()`/`supports()` 同样保护，异常时返回 0/false。
2. 单测 `ThrowingFilePort`：让 `getFilePaths`、`setFilePromise`、`clearFilePromise` 真 `throw std::runtime_error("boom")`；断言 `safe->getFilePaths(...) == false`、`setFilePromise == false`、`clearFilePromise()` 不抛、进程不崩。
3. `OSXClipboardFileAdapter`：
   - 删除 `static PromiseContext *s_promiseContext` 与静态 `new/delete`；改成员 `std::unique_ptr<PromiseContext> m_promiseContext;`。
   - `fulfillPendingPasteForEventTap()` / `hasPendingPasteOffer()` 改**实例方法**；`OSXComputer.mm:1236-1241` 改 `m_fileClipAdapter->hasPendingPasteOffer()` / `m_fileClipAdapter->fulfillPendingPasteForEventTap()`。
   - 若 event tap 回调必须是静态 C 函数：在 `OSXComputer` 内保存 `OSXClipboardFileAdapter*` 单例并在类注释写明“每进程单实例”；不得再用全局裸指针。
4. 注册表：
   - `m_builtinRegistered` 改 `std::once_flag` + `std::call_once`（`ensureBuiltinModulesRegistered() const` 里 `call_once`）。
   - `IPlatformClipboardModule` 增 `virtual bool isFallback() const { return false; }`；`NullClipboardModule` override 返回 true；`selectModule()` 去掉 `"null"` 字符串比较，改 `module->isFallback()`。
5. 单测：构造两个 `OSXClipboardFileAdapter`（macOS 下）或至少验证 `fulfillPendingPasteForEventTap` 不再依赖静态；`ClipboardModuleRegistryTests` 验证 fallback 选择。

**验收**
```bash
grep -n "s_promiseContext\|new PromiseContext" src/lib/platform/OSXClipboardFileAdapter.*
# 期望：0
grep -n "std::string_view(module->moduleId()) == \"null\"" src/lib/deskflow/clipboard/PlatformClipboardModuleRegistry.cpp
# 期望：0
bash tools/ai/pro-test.sh
```

---

## 7. WP-4 · Server/Client 平台分支 + Orchestrator 扩权（P1）

**目标**：剪贴板文件用例迁入 `ClipboardOrchestrator`；`Server.cpp` 剪贴板区不再有平台宏。

**改动文件**
- `src/lib/server/Server.cpp`、`src/lib/server/Server.h`
- `src/lib/client/Client.cpp`
- `src/lib/deskflow/clipboard/ClipboardOrchestrator.{h,cpp}`
- 新建端口（放 `src/lib/deskflow/clipboard/` 或 `src/lib/deskflow/platform/`）：`IPlatformEventPump.h`（或放 `connection/` 由你判断，需在输出说明理由）
- 平台实现：`src/lib/platform/OSXPlatformEventPump.{h,mm}`、`NullPlatformEventPump.h`

**步骤**
1. **平台等待端口**：把 `Server.cpp:2627-2632` 的 `#if defined(__APPLE__) QEventLoop ... #else sleep #endif` 抽为 `IPlatformEventPump::pumpOnce(int ms)`；`Server` 构造注入（默认 `NullPlatformEventPump` 做 sleep）；macOS 注入 `OSXPlatformEventPump`（`QCoreApplication::processEvents` 或 `QEventLoop`）。
2. **secure input 通知**（`Server.cpp:555` `#if defined(__APPLE__)`）：改调 `m_primaryClient->...` 已有方法或新增 `IPlatformInputHooks` 端口；若 `PrimaryClient` 已有 `getSecureInputApp()` 返回空即跳过，直接删 `#if` 用运行时判空。
3. **`WINAPI_LIBPORTAL` 启动/析构顺序**（`:179/:246`）：抽 `IPlatformStartupPolicy`（`orderPrimaryEnable()`），X11/LibPortal 与默认两种实现；`Server` 构造/析构调用。
4. **文件剪贴板迁入 Orchestrator**：按此顺序，每步保持可编译可测：
   a. 把 `handlePrimaryFileOffer`、`installPrimaryFilePromise`、`syncClipboards` 中 `m_fileOffer` 分支、`onFileClipboardOffer/Fetch/Chunk/Finish/Cancel` 的状态机迁入 `ClipboardOrchestrator`（Orchestrator 需要 `Server` 提供的回调/接口：`sendOfferToPeer`、`readPrimaryPaths`、`setPrimaryPromise`、`notifyClipboardFailed`；用一个小接口 `IClipboardHost` 注入，避免 Orchestrator include `Server.h`）。
   b. `Server` 保留事件注册与对 Orchestrator 的委托调用；删旧实现体。
   c. `Client::sendClipboard` 文件分支（`Client.cpp:419-460`）同理委托 `ClipboardOrchestrator`（Client 侧可用同一 Orchestrator 类，注入 `IClientClipboardHost`）。
5. 若范围失控（例如需要动 `ClientProxy1_9` 线协议），**停下来**，只完成 1–3 并报告。

**验收**
```bash
grep -n "#if defined(__APPLE__)\|#if WINAPI_LIBPORTAL" src/lib/server/Server.cpp
# 期望：0（或仅剩 include 守卫并说明）
grep -n "handlePrimaryFileOffer\|installPrimaryFilePromise" src/lib/server/Server.cpp
# 期望：0（已迁入 Orchestrator）
bash tools/ai/pro-test.sh
```

---

## 8. WP-5 · mesh 领域净化 + 小缺陷（P1）

**改动文件**
- `src/lib/deskflow/mesh/MeshPlanService.cpp`
- `src/lib/deskflow/mesh/MeshGroupRegistryBuilder.{h,cpp}`
- `src/lib/deskflow/mesh/MeshConnectionStrategyRegistry.{h,cpp}`、`MeshPlanService.cpp`
- `src/lib/deskflow/mesh/MeshLayoutNotify.{h,cpp}`
- `src/lib/deskflow/mesh/MeshOrchestrator.{h,cpp}`
- `src/lib/deskflow/mesh/input/SwitchCondition.{h,cpp}`、`SwitchConditionRegistry.{h,cpp}`
- 新建 adapter（放 `src/lib/gui/` 或 `src/lib/common/`）：`SettingsMeshGroupSource`、`LocalAddressProbe`、`MeshLayoutNotifyAdapter`
- 调用方：`SymmetricMeshUseCase.cpp`、`LayoutSyncUseCase.cpp`、`Server.cpp`（如调用 `notifyMeshAuthorityLayoutChanged`）

**步骤**
1. `MeshPlanService::isMeshGroupConfigured()`：删除 `Settings::setValue(SymmetricMeshEnabled, true)` 写副作用；迁移到 `SymmetricMeshUseCase::migrateLegacySettings()`（启动时调用一次）。
2. `MeshGroupRegistryBuilder`：改为依赖注入 `ISettingsSnapshot`（值对象：localName、peerHost、peerScreen、recentHosts）与 `ILocalAddressProbe::isLocalHost(host)`；`buildFromSettings()` 移到 `SettingsMeshGroupSource`（gui/common 适配器）。领域侧保留 `buildFromSnapshot(snapshot, probe)` 纯函数。
3. `MeshConnectionStrategyRegistry::activeStrategy()`：不再读 `Settings`；改为 `activeStrategy(const QString &preferredId)` 或构造时传入；`MeshPlanService::runtimePlan()` 负责从 Settings 读 id 后传入（`MeshPlanService` 若仍读 Settings，则把读取也移到 `SymmetricMeshUseCase` 再传参，保证 `mesh/*.cpp` 无 `Settings`）。
4. `MeshLayoutNotify`：拆为纯函数 `mirrorLayoutJson(...)` + adapter `MeshLayoutNotifyAdapter`（文件/QSettings/IPC）；`Server`/调用方改用 adapter。领域层不留 `QSettings/QFile/QStandardPaths`。
5. `MeshOrchestrator`：删除 `m_planDirty`/`m_cachedPlan` 缓存（`runtimePlan()` 直接 `m_strategy.buildPlan(m_registry)`），或提供 `invalidate()` 并在 `notifyActiveScreen`/registry 变更时调用；二选一，默认删除缓存。
6. `SwitchConditionRegistry`：改 `std::vector<std::unique_ptr<SwitchCondition>>` + `registerCondition()`；构造时注册 `CornerJumpZoneCondition`（由 `CornerSwitchCondition` 改名，语义=热角阻止，避免与 ShareMouse `CanSwitchCorners` 混淆）与 `LockToComputerSwitchCondition`；`SwitchCondition.h` 注释去掉 `Server::`。
7. 更新/新增单测：`MeshConnectionStrategyRegistryTests`（策略选择显式传参）、`MeshOrchestratorTests`（plan 变化可见）、`SwitchConditionRegistry` 注册自定义条件。

**验收**
```bash
grep -rn "Settings\|QSettings\|QNetworkInterface\|QStandardPaths\|QFile" src/lib/deskflow/mesh --include=*.cpp --include=*.h
# 期望：0（若保留 adapter，adapter 必须移出 mesh/ 目录）
grep -rn "m_planDirty" src/lib/deskflow/mesh
# 期望：0
bash tools/ai/pro-test.sh
```

---

## 9. WP-6 · 设计补强（P1，改文档，不落 wire）

逐条对应 `ARCH_REVIEW_2026-12-18.md §5.2`：

| 设计问题 | 改哪个文档 | 写什么（要点） |
|---|---|---|
| D-01 双 core 仲裁 | `MESH_PRODUCT_SPEC.md` 新节「同机双 core 仲裁」 | ① 剪贴板归属：仅 server core 抓取/广播；outbound client 剪贴板由对端 server `DSetOptions` 关闭或忽略其本地变更；② 输入回环：outbound 注入事件不得被本机 server 再捕获（OS 层判定或 IPC 令牌）；③ R1 真机用例：Mac 复制→Win 粘贴→Mac 再粘贴无回环；④ 注明“收敛单进程前不得当最终形态” |
| D-02 发现鉴权 | `PAIRING_AND_SECURITY.md`、`MESH_PRODUCT_SPEC.md` | discovery payload 认证（HMAC(groupKey, nonce‖ts‖name)）或“发现仅提示、入组必须配对校验”；威胁模型对齐 `SM-SEC-002`；验收用例（错误密钥丢弃、重放丢弃） |
| D-03 主机状态门闸 | `MESH_PRODUCT_SPEC.md` W-03 节 | `HostState { Active, Idle, Locked, Sleeping, LoggingOff, ShuttingDown }` + `acceptsRemoteInput()`；`kMsgDHostState`（定宽）或扩展 `kMsgCScreenSaver`；注入入口门闸；对齐 `SM-FEA-014` |
| D-04 SwitchCondition 语义 | `MESH_PRODUCT_SPEC.md §5.2` | 改名 `CornerJumpZoneCondition`（阻止）vs ShareMouse `CanSwitchCorners`（允许）；补 FullScreen/Maximized/Force（`manualswitch`）条件；注册表化；TRACKER `M3-1` → partial |
| D-05 Panic 键 | `MESH_PRODUCT_SPEC.md` W-04 节 | 本地钩子先于远端转发消费；默认 Esc / `Ctrl+Alt+Esc`；`PanicCount=2` 连按断开；接口扩 `setKey/PanicCount`；验收“按 Esc 不发给远端” |
| D-06 权威离线 | `MESH_PRODUCT_SPEC.md §5.2.2` | 非权威只读；允许临时本地编辑，重连按 `Manual > modifiedAt > revision` 合并；不新增 profile |
| D-07 TLS 不可关 | `PAIRING_AND_SECURITY.md`、`MESH_PRODUCT_SPEC.md` | GUI 隐藏/禁用 `security/tlsEnabled`；core 忽略 false；单测；对齐 `SM-ENC-006` |
| D-08 switch hint 未接线 | `MESH_PRODUCT_SPEC.md §5.2`、`protocol_reference.md` | 标“已登记未实现”；TRACKER `M3-3` → partial；二选一：接线或退回 todo |
| D-09 TRACKER 口径 | `MESH_DEVELOPMENT_TRACKER.md` | 顶部状态定义；`M4-1/M4-2` → partial；`M5-1/M5-2` 注明真机待签字 |
| D-10 Windows stableId | `MESH_PRODUCT_SPEC.md §5.1` | fallback 链：EDID serial → DeviceID → 名+分辨率 hash；未识别屏重映射交互 |
| D-11 磁盘预检 | `clipboard_lazy_transfer.md` | 接收前可用空间 ≥ manifest 总大小 + 余量；失败提示 token；`Sink::start` 前置检查 + 单测 |
| D-12 逆向措辞 | `USER_GOALS.md §4`、`MESH_GLOBAL_PLAN.md`、`SHAREMOUSE_PUBLIC_MODEL.md`、`MESH_PRODUCT_SPEC.md` 头部 | 统一：“逆向产物仅作能力语义参考，不入库、不进运行时、不复制代码/密钥；真源仍是 USER_GOALS” |

**验收**：上述文档 grep 关键词存在；`MESH_DEVELOPMENT_TRACKER.md` 无 `done` 与 `Null 实现` 并存；`git diff --stat` 仅文档。

---

## 10. 统一验收与交付格式

**每个 WP 完成必跑**
```bash
cd /Volumes/NhgWork/01-work/99-我的资料/MyProgram/001-Deskflow/Deskflow-Pro
bash tools/ai/arch-lint.sh          # WP-1 创建后
bash tools/ai/pro-test.sh           # 构建 + 单测（仅 build-pro/）
git status --short                  # 确认无 translations/*.ts、无构建产物
```

**每个 WP 的输出格式（回复给用户）**
```markdown
## WP-x 完成
- 改动文件：<列表>
- 验收输出：<arch-lint / grep / pro-test 关键行>
- 未决/需确认：<无 或 具体问题 + 选项>
- 建议 commit message：<type(scope): why>
```

**禁止**：把“头文件已建/编译通过”当完成；把单测未覆盖的路径写成 done；顺手改线协议或稳定线；提交 translations。

---

## 11. 完成后的总验收（用户检查用）

```bash
# 1) 死端口清零
grep -rn "IFileClipTransport\|INonFileClipboardSync\|IClipboardImageSync" src/lib || echo "OK: dead ports removed"
# 2) 全局原子唯一写点
grep -rn "setLazyFileClipboard" src/lib | grep -v ClipboardOrchestrator || echo "OK: single writer"
# 3) Computer 无旧回退
grep -n "m_computer->getClipboardFilePaths\|m_computer->setFilePromise" src/lib/deskflow/Computer.cpp || echo "OK: port sole entry"
# 4) OSX adapter 无静态全局
grep -n "s_promiseContext" src/lib/platform/OSXClipboardFileAdapter.* || echo "OK: no static state"
# 5) mesh 领域无基础设施
grep -rn "QSettings\|QNetworkInterface\|common/Settings.h" src/lib/deskflow/mesh || echo "OK: domain clean"
# 6) Server 剪贴板区无平台宏
grep -n "#if defined(__APPLE__)\|#if WINAPI_LIBPORTAL" src/lib/server/Server.cpp || echo "OK: platform branches removed"
# 7) 规范与状态一致
grep -rn "\[to-be\]" .cursor/skills/deskflow-pro-development/SKILL.md | head
bash tools/ai/pro-test.sh
```
