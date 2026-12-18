---
name: deskflow-pro-development
description: >-
  Deskflow-Pro 架构与编码规范：DDD 四域端口、策略模式、静态插件；真源 USER_GOALS + PRO_TARGET_ARCHITECTURE。
  剪贴板/连接/布局/输入/mesh 开发与 Epic MB 端口抽取时使用。
---

# Deskflow-Pro 开发规范

## 强制加载（用户约定）

开发 Deskflow-Pro **必须**先阅读并遵守本 skill；实现过程中若规范与实情不符，可更新本 skill 或 `reference.md`，但**不得以方便为由绕过 skill 中的依赖规则与反模式**。Phase 标签不阻碍 `USER_GOALS.md` G1/G2。

**产品唯一闸门**：`docs/design/USER_GOALS.md`（G1–G8）。  
**目标架构真源**：`docs/architecture/PRO_TARGET_ARCHITECTURE.md`（四域端口 + Epic MB）。  
**实现状态真源**：`docs/architecture/ARCH_STATUS.md`（as-built / partial / dead / to-be + 豁免表）。  
演进说明：`docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md`；治理 `.cursor/rules/deskflow-pro-design-governance.mdc`。  
**禁止**以「冻结 / Phase 未做完 / 只迁一部分」为由停止 G1/G2 或停止端口抽取。  
行为语义（懒传、验收用例）：`docs/dev/clipboard_lazy_transfer.md`、`docs/dev/AI_HANDOVER.md`。  
Mac 构建/部署：`.cursor/skills/deskflow-cursor-ops/SKILL.md`（Pro 用 `build-pro/`，勿覆盖 TIS）。

## 工作区边界（用户约定）

我们现在所有的修改都是指Deskflow-Pro，Deskflow没有特别说明的情况下暂时不再修改了。

- **只改**本仓库（`github.com/ninghonggang/Deskflow-Pro`）及本机 `Deskflow-Pro` 目录。
- **默认不改** `ninghonggang/deskflow`、本机 `deskflow-src`、`/Applications/Deskflow-TIS.app`，除非用户明确要求。对照表：`docs/dev/STABLE_LINE.md`。
- 从稳定线同步代码：仅用户要求时 `rsync`/cherry-pick，且**不要**反向把 Pro 实验未经回归的改动写回稳定线。

## 何时读本 skill

- 新增/修改剪贴板、文件传输、协议 Proxy、平台 `*Computer`。
- 引入 `IClipboardFilePort`、`CapabilityRegistry`、`ClipboardOrchestrator`。
- 讨论 DDD、策略模式、插件化、开闭原则、Linux 文件能力。

细节与模式对照表见 [reference.md](reference.md)。

---

## 1. 架构目标（一句话）

**领域与编排不依赖 OS 与协议版本；OS/网络通过端口适配器注入；传输策略与能力由注册表决定，禁止散落的全局开关与 `#if` 业务分支。**

---

## 2. DDD 在本项目中的落点

| DDD 概念 | Deskflow-Pro 对应 | 状态 | 允许依赖 |
|----------|-------------------|------|----------|
| **限界上下文** | `Clipboard`（含 File 子域 `deskflow::fileclip`） | [as-built] | 不直接 include 平台头文件 |
| **聚合** | `FileClipSession`（owner、seq、临时路径、校验、取消） | [to-be] | 端口接口；现状见 `fileclip::Receiver/Sender/Manifest` |
| **领域服务** | `TransferPolicy`（文件 lazy / 非文件 eager） | [partial] | 纯规则 + `ICapabilityRegistry`；`decide(ClipboardPayload)` [to-be] |
| **应用服务** | `ClipboardOrchestrator` | [partial] | 领域 + 端口；lazy 同步已有，文图/大块 Server 分支待迁 |
| **端口** | `IClipboardFilePort` | [as-built] | 仅抽象 |
| **端口** | `IFileClipTransport`、`IFileTransferUI` | [to-be] | 无实现；`IFileClipTransport.h` 仅 `isLazy()` 标记且零引用 → **WP-1 删除** |
| **端口** | `INonFileClipboardSync`、`IClipboardImageSync` | [dead] | 零引用 → **WP-1 删除**；语义见 `clipboard_lazy_transfer.md` |
| **适配器** | `OSX*Adapter`、`Win*Adapter`、`ClientProxy1_9` | [partial] | 文件 adapter 有；网络传输策略未抽象为 `IFileClipTransport` |
| **防腐层** | Proxy 层把线协议消息映射为端口调用 | [as-built] | 不反向暴露 wire 格式给 OS 层 |

### 2.1 Qt 与基础设施边界

领域包 `src/lib/deskflow/{mesh,clipboard,connection,pairing}/` 内**领域逻辑**：

- **允许**：Qt 基础值类型（`QString`、`QVector`、`QRect`、`QJsonObject` 等）。
- **禁止**：`Settings`、`QSettings`、`QNetworkInterface` / `QHostAddress`、`QFile` / `QDir` / `QStandardPaths`、GUI IPC 直连。  
  → 上述调用只能出现在 **适配器**、`gui/`、`platform/`、`net/`；mesh 迁出见 WP-5。  
- **守门**：`bash tools/ai/arch-lint.sh`（WP-1 起；mesh 命中 WP-1 为 WARN，WP-5 后为 FAIL）。

### 2.2 四域最小 DDD 表（状态摘要）

| 域 | 聚合/核心 | 端口（目标） | 适配器（现状） | 禁止 |
|----|-----------|--------------|----------------|------|
| **Connection** | 会话、握手扩展 | `IPeerHandshake`、`IMeshConnectionStrategy` | `SymmetricListenAndDialStrategy`、握手仍在 Proxy [partial] | Proxy 内长期堆 mesh 特例 |
| **Layout** | `ScreenLayout`、revision | `ILayoutStore`、`ILayoutCompiler` | `SettingsLayoutStore`、`LayoutSyncUseCase` [partial] | mesh 领域文件直读 `Settings` [WP-5] |
| **Input** | active primary、越界 | `IInputRouter`、`ISwitchCondition` | `MeshRuntime`、`SwitchCondition` [partial] | `Server.cpp` 新增 mesh 长 `if` 链 |
| **Clipboard** | `fileclip` 协议状态 | `IClipboardFilePort`、`ClipboardOrchestrator` | Mac/Win module + `CapabilityRegistry` [partial] | 全局 `lazyFileClipboard()` 散落读写 [WP-1] |

详表：`PRO_TARGET_ARCHITECTURE.md` §3；逐项状态：`ARCH_STATUS.md`。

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
| `IFileClipTransport` [to-be] | Lazy COFR/CFET / Eager 1.8 | `ICapabilityRegistry` 按 peer | 未实现；逻辑在 Proxy + `fileclip` |
| `INonFileClipboardSync` [dead] | 文本 eager | 固定；**不得**与文件共用 lazy 路径 | WP-1 删头文件；现状 `IClipboard` + Proxy |
| `IClipboardImageSync` [dead] | 位图 eager | 同上 | WP-1 删除 |
| `TransferPolicy` [partial] | lazy file / fallback eager | `all(peers, kProtoFileClipLazy)` **且** 本机 `kPlatformFilePromise` | `ClipboardOrchestrator::syncLazy*` [as-built] |
| `IClipboardFilePort` [as-built] | OSX / Win / Null | 模块注册 + `supports()` | 工厂仍可能桥回 Computer [WP-2] |

### 3.2 写法要求

- 在 **Orchestrator 或 Policy** 里选策略一次；下游只持有接口指针/引用。
- **禁止**在 `Server.cpp` 深嵌套里同时判断 `fileClipboardSupported()`、`lazyFileClipboard()`、平台宏。
- 新平台：新增 **Adapter 类 + 注册一行**，不改 Orchestrator 用例代码（开闭）。

### 3.3 实施顺序（Epic MB，与 G1/G2 并行）

见 `PRO_TARGET_ARCHITECTURE.md` §6：**Connection 握手 → Discovery → Layout 编译 → Input 包 → Clipboard 三分支**。  
剪贴板：`ClipboardOrchestrator` 为唯一入口；文/图/文件 **不得** 再叠在 `Server.cpp` 同一分支里。  
行为回归：`clipboard_lazy_transfer.md` A1–A15 与 mesh 真机 **并行**，不互相挡。

---

## 4. 插件模式（分阶段，勿跳步）

### 静态插件（首期：无 dlopen）

- **不是** `dlopen`；是 **`PlatformClipboardModuleRegistry` + `IPlatformClipboardModule`**（Mac / Win / Null）。
- 对外只暴露 **`SafeClipboardFilePort`** / `Computer::m_fileClipPort`；模块失败 → Null，**本体继续跑**（eager 或跳过 lazy promise）。
- 新模块：`registerXxxClipboardModule()` + `createFilePort()`；禁止在用例层写 OS 分支。
- `ServerApp::createComputer()` 仍可 `#if` 选 `IPlatformComputer`；**文件能力**只来自模块注册表。

### Phase 3：动态插件（Out of scope 首期）

- 共享 ABI 稳定的端口 vtable；独立 `.so`/`.dll`；见 `USER_GOALS.md` §4。
- **动态 `dlopen` 首期不做**；与 G1/G2 mesh 无关。

### GUI / 连接 / 配对（与剪贴板并列）

- 主界面与配对：**已冻结** IA 与品牌色见 `docs/design/ui/MAIN_WINDOW_REDESIGN.md`；架构见 `docs/design/ui/UI_PLUGIN_ARCHITECTURE.md`。
- **禁止写死**：配对、发现、主题、mesh 策略须为 **端口 + 可替换 Strategy/Module**（`IPairingPort`、`IDiscoveryTransport` [to-be]、`IUiTheme` [as-built]、`MeshConnectionStrategyRegistry` [as-built]）。
- **Mesh 任务状态**：开发与 Agent 更新 `docs/design/MESH_DEVELOPMENT_TRACKER.md`（真源），验收口径见 `MESH_IMPLEMENTATION_TASKS.md`。
- **Mesh 线协议（W-07）**：新消息必须走 `docs/dev/mesh_protocol_checklist.md`；`ProtocolUtil::readf/writef` 定宽整数（`uint8_t`/`uint16_t`/`uint32_t`），与 `ScreenCatalogCodec` / `LayoutBroadcastService` 一致。
- `MainWindow` / 布局对话框 **只调用应用层 UseCase**，不嵌入密钥生成、UDP、对称连接逻辑。

### 插件契约检查清单

- [ ] 模块只导出工厂 + 能力描述，不导出全局 mutable 状态
- [ ] 缺能力时返回 **Stub**（明确 `supports() == false`），不 silent 失败
- [ ] **禁止新增**对 `lazyFileClipboard()` / `setLazyFileClipboard()` 的直接读写；**唯一写点** = `ClipboardOrchestrator`（WP-1）；存量豁免见 `ARCH_STATUS.md`，按 WP 清零

---

## 5. 能力位（与架构文档一致）

```
kProtoFileClipLazy   = 1 << 0
kPlatformFileRead    = 1 << 8
kPlatformFilePromise = 1 << 9
kPlatformPasteHook   = 1 << 10  // macOS 等
```

**`fileClipboardSupported()` 迁移**：对外语义改为 `registry.peerSupports(peer, kProtoFileClipLazy | requiredPlatformBits)`；协议 Proxy 只上报原始协议版本，**不**单独宣称“支持文件”。

---

## 6. 每次改动的开发流程

### 6.1 动手前

- [ ] 确认工作目录为 **Deskflow-Pro**（见上文边界约定）
- [ ] 读架构 § 目标与 Phase；改动属于哪一 Phase，是否越界
- [ ] 若动行为：对照 `clipboard_lazy_transfer.md` 决策表（文件 vs 非文件、弹窗时机）

### 6.2 编码

- [ ] 新类型放在正确层（端口头在 `deskflow/clipboard/`，Adapter 在 `platform/...`）
- [ ] 单 PR 主题：一个端口或一个 Adapter，避免“顺便改 Server 排版”
- [ ] 不提交 `translations/deskflow_*.ts`（除非用户明确要求）
- [ ] 构建目录仅用 `build-pro/`

### 6.3 完成后

- [ ] 跑 `bash tools/ai/pro-test.sh`；自 WP-1 起必跑 `bash tools/ai/arch-lint.sh`（FAIL 则 pro-test 也应失败）
- [ ] 更新 `ARCH_STATUS.md` / `DESKFLOW_PRO_ARCHITECTURE.md` 若边界或状态变化
- [ ] 在 commit message 中写 **why**（端口化/能力/fix 行为）
- [ ] Mac↔Win 相关：按 ops skill 构建部署；回归文件 ⌘V/Ctrl+V + 文本/图 eager

---

## 7. 反模式（禁止）

| 反模式 | 后果 | 应做 |
|--------|------|------|
| 在 `Server.cpp` 加 macOS phase 分支 | 平台泄漏，Linux 无法复用 | Adapter 内状态机 |
| 用 `lazyFileClipboard()` 单独判断 | 与平台能力脱节 | `TransferPolicy` + Registry |
| `ClientProxy1_9::fileClipboardSupported()==true` 当 OS 能力 | Linux 误开 lazy | 能力位 |
| 为省事改稳定线 `deskflow-src` | 破坏 TIS | 仅 Pro |
| Phase 1 上 `dlopen` | 难调试、ABI 风险 | 静态注册表 |

---

## 8. 命名与文件约定

| 类型 | 命名 | 位置示例 |
|------|------|----------|
| 端口 | `IClipboardFilePort` | `src/lib/deskflow/clipboard/IClipboardFilePort.h` |
| 适配器 | `{Platform}ClipboardFileAdapter` | `src/lib/platform/osx/...` |
| 用例编排 | `ClipboardOrchestrator` | `src/lib/deskflow/clipboard/` |
| 能力 | `CapabilityRegistry` | 同目录 |
| 测试 | 行为名 + 平台 | 优先回归用例编号 A1–A15 注释 |

---

## 9. 与模式理论的对照

DDD / Strategy / Plugin 的通用定义及本项目映射表见 [reference.md](reference.md)。实现前若争论“该放哪一层”，以 reference 中的 **决策树** 为准。