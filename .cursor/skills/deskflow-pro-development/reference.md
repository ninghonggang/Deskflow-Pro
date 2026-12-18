# Deskflow-Pro：DDD / 策略 / 插件 — 参考与决策树

本文件是 `.cursor/skills/deskflow-pro-development/SKILL.md` 的延伸阅读；实现争论时打开。

---

## 1. DDD 精简对照（非教科书）

### 1.1 核心思想（本项目用到的部分）

- **Ubiquitous Language**：代码里用 `Offer`、`FulfillOnPaste`、`Session`、`Capability`，不用“推一把”“老逻辑”等口语变量名。
- **Bounded Context**：剪贴板是一个上下文；文件子域用 `fileclip` 命名空间，与键盘/鼠标上下文 **不** 混在同一个 Orchestrator 里。
- **Hexagonal / Ports**：领域在中心；TLS 协议、NSPasteboard、Win32 API 都是外侧适配器。

### 1.2 本项目实体与值对象（建议）

| 类型 | 候选 | 说明 |
|------|------|------|
| 实体 | `FileClipSession` **[to-be]** | 有 `seq`，生命周期跨越 offer→fetch→finish；现状分散在 `fileclip::Receiver/Sender` |
| 值对象 | `FileDescriptor` **[to-be]** | COFR 载荷，不可变 |
| 值对象 | `CapabilitySet` **[as-built]** | 位集，握手后固定 |
| 领域事件（可选） | `FileOfferInstalled`、`PasteFulfillmentStarted` | 日志/测试用，Phase 1 可用函数调用代替 |

### 1.3 分层与现有代码映射

```
[ 应用 ] ServerApp / ClientApp          → 组装依赖、进程入口
[ 用例 ] ClipboardOrchestrator          → 新建；替代 Server/Client 内大片剪贴板分支
[ 领域 ] FileClipSession, TransferPolicy → 新建/从 FileClipboard 提纯
[ 端口 ] I* 接口                        → 新建目录 deskflow/clipboard/
[ 适配 ] *Adapter, *Proxy               → 现有 OSXComputer、MSWindowsComputer、ClientProxy1_9
[ 基础设施 ] TLS, 临时文件, IPC UI      → 现有 Chunk、progress dialog
```

**提纯原则**：`deskflow::fileclip` 中协议状态机保留在领域；**OS 粘贴回调** 移到 `IClipboardFilePort`。

---

## 2. 策略模式（GoF Strategy）

### 2.1 定义

一族算法（传输方式、同步策略）封装为接口，上下文（Orchestrator）持有接口并在运行时切换实现。

### 2.2 本项目三类策略

1. **传输策略** `IFileClipTransport` **[to-be]**（WP-1 删除未接线头文件）  
   - 目标：`LazyFileTransport` / `EagerFileTransport`  
   - 现状：COFR/CFET 在 `ClientProxy1_9` + `deskflow::fileclip`

2. **同步策略** `TransferPolicy::decide(ClipboardPayload)` **[to-be]**  
   - 含 `FileList` → 文件端口 + lazy（若能力允许）  
   - 否则 → 文本/图 eager（现状：`IClipboard` + Proxy，非独立端口）

3. **平台策略** `IClipboardFilePort`  
   - 每 OS 一种实现；Linux 初期可为 `NullClipboardFilePort`（`supports()=false`）

### 2.3 与“策略”易混的模式

| 模式 | 区别 | 本项目 |
|------|------|--------|
| Strategy | 运行时换算法 | Transport、Policy |
| Bridge | 抽象与实现分离，常一起编译 | `Computer` ↔ `IPlatformComputer`（保留，文件能力迁移到 Port） |
| Adapter | 把旧接口转成目标接口 | Wire 消息 → `IFileClipTransport` |
| State | 对象行为随内部状态变 | **仅** macOS Adapter 内 phase，不是领域 Session |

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

---

## 4. 决策树：这段代码放哪？

```
是否读写的键在 Settings / QSettings / QNetworkInterface / QFile / QStandardPaths？
  是 → gui/ports/* 或 common 适配器；mesh 领域只收快照（WP-5）
  否 ↓
是否涉及 NSPasteboard / Win32 Clipboard / X11 selection？
  是 → IClipboardFilePort 适配器（或其实现文件）
  否 ↓
是否涉及 COFR/CFET/线协议版本？
  是 → Proxy 内侧（目标 IFileClipTransport [to-be]）
  否 ↓
是否决定 lazy vs eager 或能否对某 peer 开 lazy？
  是 → ClipboardOrchestrator + CapabilityRegistry（唯一写 lazy 开关，WP-1）
  否 ↓
是否编排“复制/切屏/粘贴/取消”多步？
  是 → ClipboardOrchestrator（应用/用例层）
  否 ↓
是否纯 owner/seq/校验规则？
  是 → 领域（fileclip 命名空间；长期 FileClipSession [to-be]）
```

---

## 5. Phase 1 任务分解（实施 backlog）

状态（2026-12-18，见 `ARCH_STATUS.md`）：

1. **端口骨架** [partial]：`IClipboardFilePort`、模块注册 [as-built]；`IFileClipTransport` / `INonFile*` / `IClipboardImageSync` [dead，WP-1 删]。
2. **OSX Adapter** [partial]：adapter 存在；工厂仍可能桥 `PlatformComputerFilePort`（WP-2）。
3. **Win Adapter** [partial]：同上。
4. **CapabilityRegistry** [as-built]：`TransferPolicy::decide(payload)` [to-be]；legacy `fileClipboardSupported()` 映射仍在。
5. **Orchestrator** [partial]：`syncLazyFileClipboard` [as-built]；全局 `lazyFileClipboard()` 仍多处读，写点待收口（WP-1）。
6. **回归** [partial]：`pro-test.sh` 单测通过；A1–A15 真机待签字。

**架构整改 WP-0→6**：见 `docs/dev/CURSOR_HANDOVER_ARCH_FIX.md`。  
**Phase 2 后续**：Server/Client 剪贴板大块迁入 Orchestrator（MB-CL3 / WP-4）。

每步单独 commit，便于 bisect。

---

## 6. 推荐阅读（概念，非依赖）

- Eric Evans — Bounded Context、Aggregates（仅概念，不引入重型 CQRS）。
- GoF — Strategy、Bridge、Adapter。
- Alistair Cockburn — Hexagonal Architecture（端口命名来源）。

实现时以 **本仓库架构文档 + clipboard_lazy_transfer** 为准，书仅为背景。