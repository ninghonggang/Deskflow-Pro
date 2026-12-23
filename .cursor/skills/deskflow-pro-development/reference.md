# Deskflow-Pro：DDD / 策略 / 插件 — 参考与决策树

本文件是 `.cursor/skills/deskflow-pro-development/SKILL.md` 的延伸阅读；实现争论或架构复核时打开。  
**当前目标架构真源**：`docs/architecture/ARCH_RECTIFY_2026-12-22.md`（无中间态、四条硬标准、Phase 0–4、G1–G8 闸门）。本文件已按其对齐，旧的 WP-0..WP-5 / `partial` 过渡口径仅作 as-built 事实参考，不是允许的新写法。

---

## 1. DDD 精简对照（非教科书）

### 1.1 核心思想（本项目用到的部分）

- **Ubiquitous Language**：代码里用 `Offer`、`FulfillOnPaste`、`Session`、`Ownership`、`Capability`、`SwitchDecision`，不用“推一把”“老逻辑”等口语变量名。
- **Bounded Context**：`Clipboard`、`Connection`、`Layout`、`Input` 四个上下文；文件子域用 `fileclip` 命名空间，与键盘/鼠标上下文 **不** 混在同一个 Orchestrator 里。
- **Hexagonal / Ports**：领域在中心；TLS 协议、NSPasteboard、Win32 API 都是外侧适配器。
- **无中间态**：同一能力只有一条生产路径；`ARCH_STATUS.md` 阶段收口不得有 `partial`；正确性不得依赖时间窗/阈值/重试次数/sleep（除 OS 固有 settle，如 80ms ⌘V，且必须注释依据）；端口不得有静默默认。

### 1.2 本项目实体与值对象（目标态）

| 类型 | 候选 | 说明 | 目标 Phase |
|------|------|------|-----------|
| 实体 | `ClipboardOwnership` | `{ ownerPeerId, seq, origin: LocalUserCopy \| RemoteOfferInstall \| RemoteGrab }`；客户端仅 `LocalUserCopy` 上报 grab，替代 2s 回声窗 | Phase 1 |
| 实体 | `FileClipSession` | 有 `seq`，生命周期跨越 offer→fetch→finish；现状分散在 `fileclip::Receiver/Sender` | Phase 1+ |
| 值对象 | `IFilePromiseProvider` 回调 | `fetchAsync(int itemIndex, std::function<void(bool ok, std::vector<std::string> paths)> done)`；必须在事件循环线程调用、完成回调同线程触发、可取消 | Phase 1 |
| 值对象 | `FileDescriptor` | COFR 载荷，不可变 | Phase 1+ |
| 值对象 | `CapabilitySet` **[as-built]** | 位集，握手后固定 | — |
| 值对象 | `SwitchPolicy` | `{ blockFullScreen, blockMaximized, cornerMask, cornerSize, lockedToComputer }`；配置边界构建后注入 `Server` | Phase 3 |
| 值对象 | `SwitchDecision` | `{ allowed, reason: None\|Corner\|FullScreen\|Maximized\|LockedToComputer\|TwoTap\|EdgeWait }`；判定与日志共用同一真相 | Phase 3 |
| 领域服务 | `InputOwnershipService` | 纯领域状态机；输入事件 → 输出命令（`InjectLocal`/`ForwardToRemote`/`Drop`/`SwitchActiveTo*`），零时间窗/位移阈值 | Phase 2 |
| 领域事件（可选） | `FileOfferInstalled`、`PasteFulfillmentStarted` | 日志/测试用，可用函数调用代替 | — |

### 1.3 分层与现有代码映射

```
[ 应用 ] ServerApp / ClientApp                    → 组装依赖、进程入口；O-25 终局为单进程双角色
[ 配置边界 ] Settings 适配器 → SwitchPolicy/provider → 注入 Server（Server 内零 Settings::value）
[ 用例 ] ClipboardOrchestrator                    → 唯一剪贴板入口；替代 Server/Client 内大片剪贴板分支
[ 领域 ] ClipboardOwnership, InputOwnershipService,
         SwitchPolicy, TransferPolicy, FileClipSession → 纯规则；零 Qt/无平台头
[ 端口 ] I* 接口（含 IFilePromiseProvider::fetchAsync） → src/lib/deskflow/clipboard/、input/
[ 适配 ] *Adapter, *Proxy                         → 现有 OSXComputer、MSWindowsComputer、ClientProxy1_9
[ 基础设施 ] TLS, 临时文件, IPC UI                → 现有 Chunk、progress dialog
```

**提纯原则**：`deskflow::fileclip` 中协议状态机保留在领域；**OS 粘贴回调** 移到 `IClipboardFilePort`；`fetchAsync` 完成回调在事件循环线程写 pasteboard / 返回 `WM_RENDERFORMAT`，tap/hook 回调只投递并立即返回。

---

## 2. 策略模式（GoF Strategy）

### 2.1 定义

一族算法（传输方式、切换条件、所有权决策）封装为接口或注入值对象，上下文（Orchestrator / Server / 状态机）持有接口并在运行时切换实现。

### 2.2 本项目三类策略（目标态）

1. **越界切换策略** `SwitchPolicy` + `SwitchConditionRegistry::fromPolicy` **[Phase 3]**
   - 变体：`CornerSwitchCondition`、`LockToComputerSwitchCondition`、`FullScreenSwitchCondition`、`MaximizedSwitchCondition`。
   - 配置在 Settings 边界构建 `SwitchPolicy` 注入 `Server`；条件构造函数接收自己的开关，**不再**把开关塞进 `SwitchEvaluationContext`；`evaluate(ctx) -> SwitchDecision{allowed, reason}`。
   - 目标：删除 `Server.cpp` 的 `static const SwitchConditionRegistry`、逐次 `Settings::value` 与 blocked 原因二次判定。

2. **输入所有权策略** `InputOwnershipService` **[Phase 2]**
   - 单一纯领域状态机，替换 D-01/D-01b 的 IPC 原子 + grace/reclaim/nudge/reclaim 启发式补丁栈。
   - 规则：本地物理输入永远拥有所有权并立即 reclaim；远端输入永不触发本机越界切屏；非 active 远端输入丢弃；peer 断开/恐慌键回本地。
   - 终局 O-25 单进程双角色：一台机器一个 core 进程同时持有 `Server` 与出站 `ClientSession`，共享一个事件循环与一个 `InputOwnershipService`，远端注入标记 `Origin::Remote` 且不回流入本地业务事件。

3. **剪贴板传输/所有权策略** `IFilePromiseProvider` + `ClipboardOwnership` + `TransferPolicy` **[Phase 1]**
   - `TransferPolicy` 含 `FileList` → 文件端口 + lazy（若能力允许）；否则 → 文本/图 eager（`INonFileClipboardSync`；`IClipboardImageSync` 是其别名，Phase 4.1 定去留）。
   - `IFileClipTransport` 已 removed (WP-1)，不再作为目标策略骨架；异步拉取由 `IFilePromiseProvider::fetchAsync` 承担。

### 2.3 与“策略”易混的模式

| 模式 | 区别 | 本项目 |
|------|------|--------|
| Strategy | 运行时换算法/条件集合 | `SwitchPolicy`、`TransferPolicy`、`InputOwnershipService` |
| Bridge | 抽象与实现分离，常一起编译 | `Computer` ↔ `IPlatformComputer`（保留，文件能力迁移到 Port） |
| Adapter | 把旧接口转成目标接口 | Wire 消息 / OS API → `IFilePromiseProvider`、`IClipboardFilePort` |
| State | 对象行为随内部状态变 | `ClipboardOwnership`、macOS Adapter 内 phase（后者不是领域 Session） |

---

## 3. 插件模式（分阶段）

### 3.1 意图

新增平台或协议实现时 **少改或不改** Orchestrator（开闭原则）。

### 3.2 阶段对比

| | 静态插件（Phase 1–2） | 动态插件（Phase 3） |
|--|----------------------|---------------------|
| 注册 | `registerModule()` 在 `main` 前 | `dlopen` + 工厂符号 |
| 部署 | 单二进制 | 主程序 + 模块目录 |
| 风险 | 低 | ABI、安全、签名 |
| 本项目 | **当前标准** | 仅评审后 |

### 3.3 静态插件最小 API（建议）

```cpp
struct PlatformClipboardModule {
  const char* id;  // "osx", "windows", "x11"
  CapabilitySet defaultCapabilities();
  std::unique_ptr<IClipboardFilePort> createFilePort(const PortContext&);
};
void registerPlatformClipboardModule(PlatformClipboardModule);
```

`createComputer()` 最终只做：取当前 OS 对应 module → 创建 Port + 原有 `IPlatformComputer`（键盘鼠标仍走 Bridge）。  
**端口无静默默认**：非 fallback 环境下工厂失败直接 `LOG_ERR` + 启动自检失败；仅显式 `supports() == false` 的 Null/Stub 可用于受支持的无能力平台。`SafeClipboardFilePort` 保留 try/catch 但记录 `LOG_ERR` 一次。

---

## 4. 决策树：这段代码放哪？

```
是否出现 wait_for / pumpOnce / sleep_for / 后台线程调用同步 fetch？
  是 → 禁止；改成 IFilePromiseProvider::fetchAsync 回调式（端口契约不阻塞）
  否 ↓
是否读入/决定输入所有权或越界开关（Settings / QSettings / 阈值 / 时间窗）？
  是 → InputOwnershipService（纯领域）或 SwitchPolicy 配置边界注入 Server；
       禁止 Server.cpp 直读 Settings::value、static const Registry、二次判定原因
  否 ↓
是否读写的键在 Settings / QSettings / QNetworkInterface / QFile / QStandardPaths？
  是 → gui/ports/* 或 common 适配器；mesh 领域只收快照
  否 ↓
是否涉及 NSPasteboard / Win32 Clipboard / X11 selection？
  是 → IClipboardFilePort / IFilePromiseProvider 适配器（tap/hook 零阻塞，回调在事件循环线程）
  否 ↓
是否决定复制/粘贴所有权（echo / 对端新复制 / promise active）？
  是 → ClipboardOwnership 状态机（按来源，不按时间窗）
  否 ↓
是否编排“复制/切屏/粘贴/取消”多步？
  是 → ClipboardOrchestrator（应用/用例层）
  否 ↓
是否纯 owner/seq/校验规则？
  是 → 领域（fileclip 命名空间；长期 FileClipSession）
```

---

## 5. 当前整改 Phase 索引（替代旧 Phase 1 backlog）

> 完整步骤、删除清单与验收见 `docs/architecture/ARCH_RECTIFY_2026-12-22.md` §4；执行单见 `docs/dev/CURSOR_PROMPT_ARCH_RECTIFY_2026-12-22.md`。旧的 `CURSOR_HANDOVER_ARCH_FIX.md` 已被整改总纲取代。

| Phase | 目标 | 关键交付 |
|-------|------|----------|
| **0 止血收口** | 可发布、可验证 | 修 P0-1（恢复主线程 fetch）、止血补丁按主题拆 commit（排除 `translations/*.ts`/`*.dmg`/`.workbuddy-ai/`）、工具链路径、双机同 SHA 基线取证 |
| **1 剪贴板** | 异步端口 + 所有权 + host 瘦身 | `IFilePromiseProvider::fetchAsync`、`ClipboardOwnership`、拆 `IClipboardHost` 57 虚函数为角色端口、显式路径解析；单测 `AsyncFilePromiseTests` / `ClipboardOwnershipTests` |
| **2 输入所有权** | 单一状态机 → 单进程双角色 | `InputOwnershipService` + D01-1~7 表驱动单测；O-25 单进程双角色（进入前 ≤80 行评估 `O25_SINGLE_PROCESS_ASSESSMENT.md`），删除 D-01b 补丁栈与双 core |
| **3 策略注入与端口完整性** | 策略做实、无静默默认 | `SwitchPolicy` / `SwitchConditionRegistry::fromPolicy` / `SwitchDecision`；端口纯虚化与启动自检；`arch-lint.sh` 新增 6 条 FAIL 规则 |
| **4 清理与产品验收** | 无 `partial`、G1–G8 全绿 | 清死代码/别名/旧脚本；刷新 `ARCH_STATUS.md`；跑完整 §5 发布闸门并归档证据 |

每步单独 commit，便于 bisect；每阶段 `arch-lint.sh` exit 0 + `pro-test.sh` 全绿 + 更新 `ARCH_STATUS.md` + 贴原始日志证据。**禁止调阈值、禁止加 `sleep`/`pumpOnce`/重试、禁止把新实现藏在默认关闭开关后。**

---

## 6. 推荐阅读（概念，非依赖）

- Eric Evans — Bounded Context、Aggregates（仅概念，不引入重型 CQRS）。
- GoF — Strategy、Bridge、Adapter。
- Alistair Cockburn — Hexagonal Architecture（端口命名来源）。

实现时以 **本仓库架构文档（`ARCH_RECTIFY_2026-12-22.md` + `ARCH_STATUS.md`）+ `clipboard_lazy_transfer.md`** 为准，书仅为背景。
