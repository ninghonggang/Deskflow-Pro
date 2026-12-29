---
name: deskflow-pro-development
description: >-
  Deskflow-Pro 架构与编码规范：DDD 四域端口、策略模式、静态插件；无中间态、端口无静默默认、异步端口契约、单一输入所有权、产品级验收闸门。
  真源 USER_GOALS + ARCH_RECTIFY_2026-12-22。剪贴板/连接/布局/输入/mesh 开发、Epic MB 端口抽取与架构复核时使用。
---

# Deskflow-Pro 开发规范

## 强制加载（用户约定）

开发 Deskflow-Pro **必须**先阅读并遵守本 skill；实现过程中若规范与实情不符，可更新本 skill 或 `reference.md`，但**不得以方便为由绕过 skill 中的依赖规则与反模式**。Phase 标签与矩阵不阻碍 `USER_GOALS.md` G1/G2。

**产品唯一闸门**：`docs/design/USER_GOALS.md`（G1–G8）。  
**当前整改总纲（无中间态硬标准）**：`docs/architecture/ARCH_RECTIFY_2026-12-22.md`（6 个架构性根因 R-A~R-F、Phase 0–4、发布闸门 G1–G8）。  
**目标架构真源**：`docs/architecture/PRO_TARGET_ARCHITECTURE.md`（四域端口 + Epic MB）。  
**实现状态真源**：`docs/architecture/ARCH_STATUS.md`（as-built 账本；**整改目标：无 `partial`、无 `dead`**）。  
演进说明：`docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md`；治理 `.cursor/rules/deskflow-pro-design-governance.mdc`。  
**禁止**以「冻结 / Phase 未做完 / 只迁一部分」为由停止 G1/G2 或停止端口抽取。  
行为语义（懒传、验收用例）：`docs/dev/clipboard_lazy_transfer.md`、`docs/dev/AI_HANDOVER.md`。  
**最近两轮止血结论**：`docs/dev/CURSOR_PROMPT_TLS_FIX_2026-12-23.md`（TLS 握手 poll 标志 / `steady_clock` 超时）、`docs/dev/CURSOR_PROMPT_HELLO_GUI_DOCK_2026-12-23.md`（Barrier hello 断流 / GUI 日志热路径 / Dock activationPolicy）。  
**技术硬约束（踩坑速查）**：`.cursor/skills/deskflow-pro-tech-guard/SKILL.md`（OpenSSL 非阻塞握手、Qt 线程亲和、CGEventTap 非阻塞、GUI 日志热路径、macOS activationPolicy、线协议定宽整数；改 `net/`、`platform/`、`gui/`、SecureSocket、剪贴板 promise 时必读）。  
Mac 构建/部署：`.cursor/skills/deskflow-cursor-ops/SKILL.md`（Pro 用 `build-pro/`，勿覆盖 TIS）。

## 工作区边界（用户约定）

我们现在所有的修改都是指Deskflow-Pro，Deskflow没有特别说明的情况下暂时不再修改了。

- **只改**本仓库（`github.com/ninghonggang/Deskflow-Pro`）及本机 `Deskflow-Pro` 目录。
- **默认不改** `ninghonggang/deskflow`、本机 `deskflow-src`、`/Applications/Deskflow-TIS.app`，除非用户明确要求。对照表：`docs/dev/STABLE_LINE.md`。
- 从稳定线同步代码：仅用户要求时 `rsync`/cherry-pick，且**不要**反向把 Pro 实验未经回归的改动写回稳定线。

## 何时读本 skill

- 新增/修改剪贴板（异步文件拉取、所有权状态机、host 拆分）、文件传输、协议 Proxy、平台 `*Computer`。
- 引入/修改 `IClipboardFilePort`、`IFilePromiseProvider`、`ClipboardOwnership`、`InputOwnershipService`、`SwitchPolicy`、`CapabilityRegistry`、`ClipboardOrchestrator`。
- 讨论 DDD、策略模式、插件化、开闭原则、输入所有权、Linux 文件能力。
- 复核架构合规或按整改总纲推进 Phase 0–4。

细节与模式对照表见 [reference.md](reference.md)。

---

## 1. 架构目标（四条硬标准）

**领域与编排不依赖 OS 与协议版本；OS/网络通过端口适配器注入；传输/切换/所有权策略与配置在边界构建并注入；同一能力只有一条生产路径，无中间态。**

四条不可妥协的硬标准（源自 `ARCH_RECTIFY_2026-12-22.md`）：

1. **端口契约不阻塞**：端口不逼调用方 `wait_for` / `pumpOnce` / `sleep` 轮询；异步回调在事件循环线程触发。
2. **输入所有权只有一个决策者**：单一状态机，禁止散落的阈值/时间窗/启发式仲裁。
3. **策略与配置注入而非 Server 直读**：`isSwitchOkay` 内零 `Settings::value`，注册表可注入 fake。
4. **端口无静默默认**：不得 `= false` 默认实现、空实现或静默 fallback；非 fallback 失败 `LOG_ERR` + 启动自检失败。

---

## 2. DDD 在本项目中的落点

> 状态列以 `ARCH_STATUS.md` 为准（as-built 事实）；**整改目标态以 `ARCH_RECTIFY_2026-12-22.md` §3 为准，阶段收口时不得留 `partial`**。当前 [as-built] / [partial] 是待消除的中间态，不是允许的新写法。

| DDD 概念 | Deskflow-Pro 对应 | 当前状态 → 目标态 | 允许依赖 |
|----------|-------------------|-------------------|----------|
| **限界上下文** | `Clipboard`（含 File 子域 `deskflow::fileclip`）、`Connection`、`Layout`、`Input` | [as-built] | 不直接 include 平台头文件 |
| **聚合** | `FileClipSession`（owner、seq、临时路径、校验、取消）；`ClipboardOwnership`（ownerPeerId、seq、origin） | [to-be] → as-built（Phase 1） | 端口接口；现状见 `fileclip::Receiver/Sender/Manifest` |
| **领域服务** | `TransferPolicy`（lazy / eager）、`InputOwnershipService`（单一输入所有权状态机） | [partial / to-be] → as-built（Phase 1/2） | 纯规则 + `ICapabilityRegistry`；零 Qt/无平台头 |
| **应用服务** | `ClipboardOrchestrator` | [partial] → as-built（Phase 1 host 拆分后） | 领域 + 端口；grab/内容变更/peer 生命周期已迁，primary receive/senders 待迁 |
| **端口** | `IClipboardFilePort` + `IFilePromiseProvider`（`fetchAsync`） | [as-built] → 异步化（Phase 1） | 仅抽象；禁止同步 `FilePromiseFetch` |
| **端口** | `IFileTransferUI` | [to-be] | 无实现 |
| **端口** | `IClipboardSlotStore`、`IPrimaryTransferPort`、`IPeerClipboardTransport`、`IClipboardPolicyView`、`IClipboardUiPort` | [to-be]（拆分 `IClipboardHost` 57 虚函数肥宿主） | 仅抽象 |
| **已删/别名** | `IFileClipTransport` removed (WP-1)；`IClipboardImageSync` 现为 `using IClipboardImageSync = INonFileClipboardSync;`（Phase 4.1 定去留） | 见 `ARCH_STATUS.md` | 勿以旧 WP-1 表述判断当前文件是否存在 |
| **适配器** | `OSX*Adapter`、`Win*Adapter`、`ClientProxy1_9` | [partial] | 文件 adapter 有；网络传输策略未抽象 |
| **防腐层** | Proxy 层把线协议消息映射为端口调用 | [as-built] | 不反向暴露 wire 格式给 OS 层 |

### 2.1 Qt 与基础设施边界

领域包 `src/lib/deskflow/{mesh,clipboard,connection,pairing,input}/` 内**领域逻辑**：

- **允许**：Qt 基础值类型（`QString`、`QVector`、`QRect`、`QJsonObject` 等）。
- **禁止**：`Settings`、`QSettings`、`QNetworkInterface` / `QHostAddress`、`QFile` / `QDir` / `QStandardPaths`、GUI IPC 直连。  
  → 上述调用只能出现在 **适配器**、`gui/`、`platform/`、`net/`；配置经 `SwitchPolicy` / provider 在边界构建后注入。
- **守门**：`bash tools/ai/arch-lint.sh`（`ARCH_LINT_MESH_INFRA` 默认 `FAIL`，无 WARN 阶段；整改 Phase 3 追加 6 条 FAIL 规则）。

### 2.2 四域最小 DDD 表（状态摘要）

| 域 | 聚合/核心 | 端口（目标） | 适配器（现状） | 禁止 |
|----|-----------|--------------|----------------|------|
| **Connection** | 会话、握手扩展 | `IPeerHandshake`、`IMeshConnectionStrategy` | `SymmetricListenAndDialStrategy`、握手仍在 Proxy [partial]；终局 O-25 单进程双角色 | Proxy 内长期堆 mesh 特例；双 core 靠 IPC 原子仲裁；**功能开发不得同轮回改 `tools/ai/windows/*mesh*` 部署链**（见 `deskflow-pro-dev-knowledge` §7） |
| **Layout** | `ScreenLayout`、revision | `ILayoutStore`、`ILayoutCompiler` | `SettingsLayoutStore`、`LayoutSyncUseCase` [partial] | mesh 领域文件直读 `Settings` |
| **Input** | `InputOwnershipService`、active primary、越界 | `IInputRouter`、`ISwitchCondition`、`SwitchPolicy` | `MeshRuntime`、`SwitchCondition` [partial] | `Server.cpp` 新增 mesh 长 `if` 链、直读 `Settings::value`、`static const` 注册表 |
| **Clipboard** | `ClipboardOwnership`、`fileclip` 协议状态 | `IClipboardFilePort` + `IFilePromiseProvider`、`ClipboardOrchestrator` | Mac/Win module + `CapabilityRegistry` [partial] | 同步等待/泵事件循环、时间窗守卫、静默默认 |

详表：`PRO_TARGET_ARCHITECTURE.md` §3；逐项状态：`ARCH_STATUS.md`；目标态：`ARCH_RECTIFY_2026-12-22.md` §3。

**依赖规则（强制）**

```
用例/Orchestrator → 端口接口 → 适配器
适配器 ↛ 用例（禁止）
平台 Adapter ↛ Server.cpp 私有状态（如 macOS phase 枚举）
```

**macOS 特例**：`LazyClipboardPhase` 等状态机只属于 **OSX Clipboard File Adapter** 内部实现，不得作为参数传到 `Server` 或通用领域类型。

---

## 3. 策略模式（Strategy）

### 3.1 用在哪

| 策略接口 | 变体 | 选择依据 | 状态 |
|----------|------|----------|------|
| `SwitchPolicy` + `SwitchConditionRegistry::fromPolicy` | Corner / LockToComputer / FullScreen / Maximized | 配置边界构建，注入 `Server`；`evaluate(ctx) -> SwitchDecision{allowed, reason}` | 目标（Phase 3，替换 `static const` 注册表与 `Settings::value` 直读） |
| `InputOwnershipService` | 本地物理输入 / 远端输入 / 断开 / panic | 单一纯领域状态机输出 `InjectLocal`/`ForwardToRemote`/`Drop`/`SwitchActiveTo*` | 目标（Phase 2，替换 D-01b 阈值/grace/nudge/reclaim 补丁栈） |
| `TransferPolicy` | lazy file / eager 文图 | `all(peers, kProtoFileClipLazy)` **且** 本机 `kPlatformFilePromise` | [partial]；`ClipboardOrchestrator::syncLazy*` [as-built] |
| `IFilePromiseProvider`（`fetchAsync`） | OSX / Win 异步文件拉取 | 端口回调，tap/hook 零阻塞 | 目标（Phase 1，替换同步 `FilePromiseFetch`） |
| `IClipboardFilePort` | OSX / Win / Null（仅显式 fallback） | 模块注册 + `supports()` | [as-built]；工厂失败改为报错而非静默降级 |

### 3.2 写法要求

- 在 **Orchestrator / Policy / 配置边界**选策略一次；下游只持有接口指针/引用或注入的值对象。
- **禁止**在 `Server.cpp` 深嵌套里直读 `Settings::value`、写 `static const ...Registry`、或让 blocked 日志再算一遍判定原因（两份真相）。
- `SwitchDecision` 同时给出 `allowed` 与 `reason`，日志直接使用 `decision.reason`，禁止二次构造条件类判定。
- 新平台：新增 **Adapter 类 + 注册一行**，不改 Orchestrator 用例代码（开闭）。

### 3.3 实施顺序（Epic MB，与 G1/G2 并行）

见 `PRO_TARGET_ARCHITECTURE.md` §6：**Connection 握手 → Discovery → Layout 编译 → Input 包 → Clipboard 三分支**。  
剪贴板：`ClipboardOrchestrator` 为唯一入口；文/图/文件 **不得** 再叠在 `Server.cpp` 同一分支里。  
行为回归：`clipboard_lazy_transfer.md` A1–A15 与 mesh 真机 **并行**，不互相挡。  
整改阶段顺序见 `ARCH_RECTIFY_2026-12-22.md` §4：Phase 0 止血 → 1 剪贴板 → 2 输入所有权/单进程双角色 → 3 策略注入与端口完整性 → 4 清理与验收。

---

## 4. 插件模式（分阶段，勿跳步）

### 静态插件（首期：无 dlopen）

- **不是** `dlopen`；是 **`PlatformClipboardModuleRegistry` + `IPlatformClipboardModule`**（Mac / Win / Null）。
- 对外只暴露 **`SafeClipboardFilePort`** / `Computer::m_fileClipPort`；**端口无静默默认**：非 fallback 环境下工厂失败直接 `LOG_ERR` + 启动自检失败，不再 `isFallback()` 静默降级继续跑。仅显式声明 `supports() == false` 的 Null/Stub 可用于受支持的无能力平台。
- `SafeClipboardFilePort` 保留 try/catch 防火墙，但记录 `LOG_ERR` 一次而非静默吞。
- 新模块：`registerXxxClipboardModule()` + `createFilePort()`；禁止在用例层写 OS 分支。
- `ServerApp::createComputer()` 仍可 `#if` 选 `IPlatformComputer`；**文件能力**只来自模块注册表。

### Phase 3：动态插件（Out of scope 首期）

- 共享 ABI 稳定的端口 vtable；独立 `.so`/`.dll`；见 `USER_GOALS.md` §4。
- **动态 `dlopen` 首期不做**；与 G1/G2 mesh 无关。

### GUI / 连接 / 配对（与剪贴板并列）

- 主界面与配对：IA 与品牌色见 `docs/design/ui/MAIN_WINDOW_REDESIGN.md`；架构见 `docs/design/ui/UI_PLUGIN_ARCHITECTURE.md`。
- **禁止写死**：配对、发现、主题、mesh 策略须为 **端口 + 可替换 Strategy/Module**（`IPairingPort`、`IDiscoveryTransport` [to-be]、`IUiTheme` [as-built]、`MeshConnectionStrategyRegistry` [as-built]）。
- **Mesh 任务状态**：开发与 Agent 更新 `docs/design/MESH_DEVELOPMENT_TRACKER.md`（真源），验收口径见 `MESH_IMPLEMENTATION_TASKS.md`。
- **Mesh 线协议（W-07）**：新消息必须走 `docs/dev/mesh_protocol_checklist.md`；`ProtocolUtil::readf/writef` 定宽整数（`uint8_t`/`uint16_t`/`uint32_t`），与 `ScreenCatalogCodec` / `LayoutBroadcastService` 一致。
- `MainWindow` / 布局对话框 **只调用应用层 UseCase**，不嵌入密钥生成、UDP、对称连接逻辑。
- **macOS Dock**：隐藏主窗到托盘时保持 `NSApplicationActivationPolicyRegular`（Dock 图标常驻），不得切到 `Accessory`。

### 插件契约检查清单

- [ ] 模块只导出工厂 + 能力描述，不导出全局 mutable 状态
- [ ] 端口无静默默认：纯虚必须由每个平台实现，缺能力显式 `supports() == false`；非 fallback 工厂失败报错并阻断启动
- [ ] **禁止新增**对 `lazyFileClipboard()` / `setLazyFileClipboard()` 的直接读写；**唯一写点** = `ClipboardOrchestrator`（WP-1）；存量豁免见 `ARCH_STATUS.md`，按 WP 清零

---

## 5. 能力位（与架构文档一致）

```
kProtoFileClipLazy   = 1 << 0
kPlatformFileRead    = 1 << 8
kPlatformFilePromise = 1 << 9
kPlatformPasteHook   = 1 << 10  // macOS 等
```

**`fileClipboardSupported()` 迁移**：对外语义改为 `registry.peerSupports(peer, kProtoFileClipLazy | requiredPlatformBits)`；协议 Proxy 只上报原始协议版本，**不**单独宣称“支持文件”。能力位只由 `CapabilityRegistry` / `TransferPolicy` 消费。

---

## 6. 每次改动的开发流程

### 6.1 动手前

- [ ] 确认工作目录为 **Deskflow-Pro**（见上文边界约定）
- [ ] 读 `ARCH_RECTIFY_2026-12-22.md` §3/§4，确认改动属于哪一 Phase，是否越界；**不得跨阶段预留默认关闭的半成品开关**
- [ ] 若动行为：对照 `clipboard_lazy_transfer.md` 决策表（文件 vs 非文件、弹窗时机）

### 6.2 编码

- [ ] 新类型放在正确层（端口头在 `deskflow/clipboard/` 或 `deskflow/input/`，Adapter 在 `platform/...`）
- [ ] 单 PR 主题：一个端口或一个 Adapter，避免“顺便改 Server 排版”
- [ ] 不提交 `translations/deskflow_*.ts`（除非用户明确要求）；不提交 `*.dmg`、`.workbuddy-ai/`
- [ ] 构建目录仅用 `build-pro/`

### 6.3 完成后

- [ ] 跑 `bash tools/ai/pro-test.sh` 与 `bash tools/ai/arch-lint.sh`（FAIL 则不得部署；整改完成后含新增 6 条规则全绿）
- [ ] 更新 `ARCH_STATUS.md` / `DESKFLOW_PRO_ARCHITECTURE.md` 若边界或状态变化；阶段收口不留 `partial`
- [ ] 在 commit message 中写 **why**（端口化/能力/fix 行为），conventional commit，每阶段独立 commit
- [ ] Mac↔Win 相关：按 ops skill 构建部署**同一 commit SHA**；按 `ARCH_RECTIFY_2026-12-22.md` §5 G1–G8 贴原始日志时间窗证据，不接受口头描述

---

## 7. 反模式（禁止）

| 反模式 | 后果 | 应做 |
|--------|------|------|
| 同步端口契约：`FilePromiseFetch` / `wait_for` / `pumpOnce` / `sleep_for` 轮询 | tap 超时、主线程被拖住、Qt 线程亲和破坏 | `IFilePromiseProvider::fetchAsync` 回调式，tap 回调零阻塞 |
| 把同步 `fetch` 或 `pumpOnce` 挪到 GCD/后台线程 | 假异步、文件粘贴挂起（P0-1） | 在事件循环线程执行，回调同线程触发 |
| 用时间窗/阈值/重试次数兜底正确性（2s 回声窗、grace/nudge/reclaim、`scheduleSyncWhenMouseIdle`） | 偶发吞内容、调一处坏另一处 | 显式状态机（`ClipboardOwnership` / `InputOwnershipService`），按来源而非时间决策 |
| `Server.cpp` 直读 `Settings::value` / `static const ...Registry` / blocked 原因二次判定 | 策略不可测、两份真相 | `SwitchPolicy` 注入 + `SwitchConditionRegistry::fromPolicy` + `SwitchDecision.reason` |
| 端口静默默认（`= false`、空实现、`isFallback()` 静默降级） | 漏实现成死代码直到现场暴露 | 纯虚 + 启动自检；非 fallback 失败 `LOG_ERR` |
| 同一能力两条生产路径 / 新实现藏在默认关闭开关后 | 中间态、不可验证 | 单一路径，删旧路径 |
| `LOG_INFO` 在每事件路径 / 日志热路径逐行读 `QSettings` | GUI 卡顿、刷屏 | `LOG_VERBOSE` + 缓存设置 + 批量限流 |
| 隐藏主窗到托盘时设 `NSApplicationActivationPolicyAccessory` | Dock 图标消失 | 保持 `NSApplicationActivationPolicyRegular` |
| 在 `Server.cpp` 加 macOS phase 分支 | 平台泄漏，Linux 无法复用 | Adapter 内状态机 |
| 用 `lazyFileClipboard()` 单独判断 | 与平台能力脱节 | `TransferPolicy` + Registry |
| `ClientProxy1_9::fileClipboardSupported()==true` 当 OS 能力 | Linux 误开 lazy | 能力位 |
| 为省事改稳定线 `deskflow-src` | 破坏 TIS | 仅 Pro |
| Phase 1 上 `dlopen` | 难调试、ABI 风险 | 静态注册表 |

---

## 8. 命名与文件约定

| 类型 | 命名 | 位置示例 |
|------|------|----------|
| 端口 | `IClipboardFilePort` / `IFilePromiseProvider` | `src/lib/deskflow/clipboard/` |
| 领域服务 | `ClipboardOwnership` / `InputOwnershipService` / `SwitchPolicy` / `SwitchDecision` | `src/lib/deskflow/clipboard/`、`src/lib/deskflow/input/` |
| 适配器 | `{Platform}ClipboardFileAdapter` | `src/lib/platform/osx/...` |
| 用例编排 | `ClipboardOrchestrator` | `src/lib/deskflow/clipboard/` |
| 能力 | `CapabilityRegistry` | 同目录 |
| 测试 | 行为名 + 平台 / 场景序列 | 优先回归用例编号 A1–A15、D01-1~7 注释 |

---

## 9. 与模式理论的对照

DDD / Strategy / Plugin 的通用定义、本项目映射表、决策树与当前整改 Phase 索引见 [reference.md](reference.md)。实现前若争论“该放哪一层”，以 reference 中的 **决策树** 及 `ARCH_RECTIFY_2026-12-22.md` §3 为准。
