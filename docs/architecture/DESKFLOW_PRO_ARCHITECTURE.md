# Deskflow-Pro 架构草案

状态：**草案**（2026-12-16）  
目的：在**不破坏** Deskflow-TIS 稳定使用线（[ninghonggang/deskflow](https://github.com/ninghonggang/deskflow) `feature/clipboard-images` + 本机 `/Applications/Deskflow-TIS.app`）的前提下，为可扩展剪贴板/多平台能力定义目标架构与演进路径。

---

## 1. 两条产品线关系

```mermaid
flowchart LR
  subgraph stable["稳定线 ninghonggang/deskflow"]
    TIS["Deskflow-TIS.app\nMac Server ↔ Win Client\n文件懒传已验收"]
    BR["分支 feature/clipboard-images\n构建 build-clipboard/"]
    TIS --> BR
  end

  subgraph pro["实验/演进线 Deskflow-Pro"]
    PRO["Deskflow-Pro 源码树\n独立 .git / 独立构建目录"]
    ARCH["端口 + 能力注册\n插件化演进"]
    PRO --> ARCH
  end

  stable -.->|"基线快照"| pro
  stable -."x 不在此仓库改 TIS 部署".- TIS
```

| 维度 | 稳定线 fork | Deskflow-Pro |
|------|----------------|--------------|
| 远程 | `github.com/ninghonggang/deskflow` | `github.com/ninghonggang/Deskflow-Pro` |
| 用途 | 日常 Mac↔Win 文件/文本/图片 | 架构重构、Linux 文件、多机、插件化 |
| 构建 | `build-clipboard/` | 建议 `build-pro/` |
| 安装包 | `Deskflow-TIS.app` | 未来 `Deskflow-Pro.app`（独立 Bundle ID） |

---

## 2. 现状架构（As-Is）

```mermaid
flowchart TB
  subgraph app["应用进程 GUI + Core"]
    ServerApp["ServerApp / ClientApp"]
    ServerApp --> createComputer["createComputer()\n#if WIN32 / __APPLE__ / X11 / Ei"]
  end

  subgraph orchestration["编排层"]
    Server["Server.cpp"]
    Client["Client.cpp"]
    Proxy["ClientProxy1_6 / 1_9"]
  end

  subgraph domain["领域 / 协议"]
    FileClip["deskflow::fileclip\nCOFR / CFET / lazyFileClipboard()"]
    IClipboard["IClipboard / ClipboardChunk"]
  end

  subgraph platform["平台 Bridge"]
    Computer["Computer → IPlatformComputer"]
    OSX["OSXComputer.mm"]
    Win["MSWindowsComputer"]
    X11["XWindowsComputer / EiComputer\n文件端口默认 false"]
  end

  app --> orchestration
  orchestration --> domain
  orchestration --> Computer
  Computer --> OSX
  Computer --> Win
  Computer --> X11
```

### 2.1 结构性限制（Pro 要解决的）

1. `ClientProxy1_9::fileClipboardSupported()` 只表示协议 ≥1.9，不表示 OS 已实现文件端口。
2. 全局 `lazyFileClipboard()` 与平台能力未解耦。
3. `createComputer()` 编译期 `#if`，非能力注册表。
4. 文件 lazy 分支分散在 Server / Client / 各 OS / `IClipboard`。
5. Server 偏两机拓扑，client↔client 文件中继未建模。

---

## 3. 目标架构（To-Be）

```mermaid
flowchart TB
  subgraph usecases["用例层"]
    SyncClipboard["SyncClipboard（文本/图片 eager）"]
    OfferFileClipboard["OfferFileClipboard"]
    FulfillFileOnPaste["FulfillFileOnPaste"]
  end

  subgraph ports["端口"]
    IFilePort["IClipboardFilePort"]
    ITransport["IFileClipTransport"]
    ICapability["ICapabilityRegistry"]
    IProgress["IFileTransferUI"]
  end

  subgraph domain_pro["领域 Pro"]
    FileSession["FileClipSession"]
    Policy["TransferPolicy"]
  end

  subgraph adapters["适配器"]
    OSXAdp["OSXClipboardFileAdapter"]
    WinAdp["WinClipboardFileAdapter"]
    LinuxAdp["LinuxClipboardFileAdapter"]
    Net19["NetworkClipboard1_9Adapter"]
  end

  usecases --> ports
  ports --> domain_pro
  adapters -.->|implements| ports
  orchestration_pro["ClipboardOrchestrator"] --> usecases
```

macOS `LazyClipboardPhase`（`Normal` / `AwaitingRemotePaste` / `IgnoringOwnPasteboardWrite`）应收拢到 **OSX Adapter**，不泄漏到 `Server.cpp`。

### 3.2 扩展与故障隔离（已实现）

- **`PlatformClipboardModuleRegistry`**：Mac / Win / Null 静态模块；宿主按 OS 选一个，否则 **Null**（能力 0）。
- **`SafeClipboardFilePort`**：包装平台 port；`setFilePromise` 失败只返回 false + 日志，**不拖垮** Server/Client 主路径。
- **`Computer::m_fileClipPort`**：文件剪贴板唯一入口；核心只认 `IClipboardFilePort` + 能力位。
- **加新平台**：新增 `IPlatformClipboardModule` 实现 + `registerXxxClipboardModule()`，**不改** Orchestrator 用例代码；模块异常时回退 Null。

Pro 独立单测：`bash tools/ai/pro-test.sh`（仅 `build-pro/`，与 deskflow 稳定线无关）。

---

## 4. 演进路线图

| Phase | 交付 | 成功标准 |
|-------|------|----------|
| **0** | 独立 GitHub 仓、`build-pro` 约定、本文档 | 稳定线可并行使用 |
| **1** | `IClipboardFilePort` + Orchestrator + CapabilityRegistry | Mac/Win 回归 A1–A15 |
| **2** | Linux 文件 Adapter | 至少一种桌面环境粘贴文件成功 |
| **3** | 多机 relay / 可选动态插件 | 设计评审后再编码 |

---

## 5. 构建与部署隔离

- Pro：**仅** `build-pro/`。
- 稳定线：`build-clipboard/` → `Deskflow-TIS.app`。
- 未来独立 `CFBundleIdentifier`（如 `org.deskflow.pro`）。

---

## 6. 参考（稳定线已落地）

- `docs/dev/clipboard_lazy_transfer.md`
- `docs/dev/AI_HANDOVER.md`
- `OSXComputer.mm`、`MSWindowsComputer.cpp`、`Server.cpp`、`FileClipboard.*`

| 日期 | 说明 |
|------|------|
| 2026-12-16 | 初稿 |
| 2026-12-16 | 增加开发规范 skill：`.cursor/skills/deskflow-pro-development/` |

---

## 7. 开发规范（Agent / 人工）

- **仓库边界**：见 `AGENTS.md` — 默认只改 Deskflow-Pro，不改稳定线 `ninghonggang/deskflow`。
- **DDD + 策略 + 静态插件**：`.cursor/skills/deskflow-pro-development/SKILL.md`；模式详解见同目录 `reference.md`。
- **Phase 1 实施顺序**：见 `reference.md` §5。