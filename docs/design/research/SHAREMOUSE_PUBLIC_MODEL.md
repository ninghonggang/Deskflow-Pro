# ShareMouse 公开模式 ↔ Deskflow-Pro Phase 3b

> **说明**：本文仅基于 [ShareMouse 官方文档/FAQ](https://www.sharemouse.com/doc/) 与 Deskflow 自有 `docs/dev/protocol_reference.md`。**不对** ShareMouse 安装包做反编译或逆向；商用闭源软件的逆向可能违反许可与当地法律。
>
> **对照研究（非产品真源）**：本机 `WorkBuddy/.../ShareMouse-Reverse/` 与 `ShareMouse-Intel/`（`FACTS.md`、`GAP-ANALYSIS.md`）用于理解布局广播与稳定屏 ID；**实施规格**见 [`../MESH_PRODUCT_SPEC.md`](../MESH_PRODUCT_SPEC.md)，**任务**见 [`../MESH_IMPLEMENTATION_TASKS.md`](../MESH_IMPLEMENTATION_TASKS.md)。Pro 当前仍用各机 `deskflow-server.conf` **手动/配对时补格**，W-02 完成后由权威布局推送替代。

## 用户目标

两台及以上 **不分主次**；坐在任意一台前，用本机鼠标键盘操作组内各 Deskflow-Pro 节点（光标越界按布局路由）。传输上对齐 ShareMouse **控制 + 数据双 TCP 语义**（端口号为 Pro 自有）。

## ShareMouse 公开行为（产品层）

| 要点 | 官方描述 |
|------|----------|
| 形态 | 每台 Mac/Win 后台驻留，**不传输画面**，只传鼠标坐标与键盘 |
| 虚拟桌面 | 按 **Monitor Manager** 把各机显示器拼成一张「大桌面」 |
| 切换 | 指针越过显示器边缘 → 输入送到对侧；**任意机可控制任意方向** |
| 发现 | 同网 **UDP 广播 1046**；可配 **组密码** 隔离工位 |
| 数据通道 | **TCP 6555**（剪贴板/拖文件）；键盘鼠标走 LAN |
| 安全 | 组密码开启后 **AES-128 CBC**（官方 Network 设置页） |

与硬件 KVM 的差异：无视频网传，每台仍需接自己的显示器（与 Deskflow 一致）。

## 与 Deskflow 协议已有概念的映射

Deskflow wire 层早已区分两套角色（见 `protocol_reference.md`）：

| ShareMouse（口语） | Deskflow 协议 |
|-------------------|---------------|
| 谁正在拿键鼠操作 | **Primary**（输入控制角色） |
| 被远控注入的一侧 | **Secondary** |
| 谁监听 TCP | **Server**（网络角色） |
| 谁主动拨号 | **Client**（网络角色） |

官方协议说明：**Primary 可以是 Client**，连到作为 Server 的 Secondary——即「网络拓扑」与「谁捕获输入」可解耦。这是 Pro 实现 ShareMouse 式 **双向切换** 的关键杠杆，无需发明新线协议即可先做单组 **双链路 + primary 迁移**。

ShareMouse 的「每台都平等」在实现上更接近：

1. 每台 **本地监听**（接受对端拨入、接收注入）。
2. 每台 **向组内 peer 拨出**（本机捕获越界事件时送到对端）。
3. 维护 **active primary = 光标所在节点**（对标架构 §8 `IInputRouter`）。

Deskflow 当前 GUI 仍只启 **一个** `deskflow-core`（server **或** client），故尚不能复现 ShareMouse；Phase 3b 由 `MeshOrchestrator` 规划 **listen + 多条 outbound**（可先双进程，再收敛单进程双角色）。

## Deskflow-Pro 交付切片（建议）

```mermaid
sequenceDiagram
  participant A as Node A
  participant B as Node B
  Note over A,B: 3b-α 双机：每台 listener(24800) + outbound 到 peer
  A->>B: TCP client（A 捕获越界时送输入）
  B->>A: TCP client（B 捕获越界时送输入）
  Note over A,B: logical hub 暂保留一份 server config 源（最低 screen 名或手动 pin）
  A->>A: IInputRouter：光标在 A → primary=A
  B->>B: IInputRouter：光标在 B → primary=B
```

| 切片 | 内容 | 可验证 |
|------|------|--------|
| **3b-0**（脚手架） | `MeshOrchestrator`、`IMeshConnectionStrategy`、`IInputRouter` 接口 + 单元测试 | `MeshOrchestratorTests` 双节点 plan |
| **3b-α**（已开工） | 主 `CoreProcess` **Server** + `MeshOutboundProcess`（`client --new-instance -s mesh-outbound-client.ini`）；`SymmetricMeshUseCase` | 日志含 `[mesh-out]`；`pairing/symmetricMeshEnabled` 可关 |
| **3b-α 验收** | 双机 Mac+Win 越界双向 | 真机：Win 前键鼠控 Mac |
| **3b-β** | primary 迁移与 hub 选举自动化；与剪贴板 `ClipboardOrchestrator` 并列 | A1–A15 回归 + 双向剪贴板 |
| **3c** | client↔client 文件中继 | `clipboard_lazy_transfer.md` 扩展 |

## 端口与发现（Pro 映射 · 2026-12-30）

| ShareMouse | Deskflow-Pro |
|------------|----------------|
| UDP 1046 发现 | **UDP 24801** + 可选 mDNS；组密钥来自长密钥配对；报文含 **dataPort** |
| TCP 控制（键鼠 + `clbchanged` 等） | **TCP 24800**（Deskflow 二进制，非 CRLF） |
| TCP **6555 数据**（剪贴板/拖文件正文） | **TCP 24802**（默认）数据通道；DCLP/FCHK；详见 [`../CLIPBOARD_AND_DATA_TRANSPORT.md`](../CLIPBOARD_AND_DATA_TRANSPORT.md) |
| 自动加入同网所有安装 | **同组密钥** 才加入 |

## 参考链接

- [ShareMouse 文档 · Introduction](https://www.sharemouse.com/doc/) —「任意方向控制」
- [ShareMouse FAQ · How does it work](https://www.sharemouse.com/faq/)
- [ShareMouse Network settings](https://www.sharemouse.com/doc/settings/network/) — 端口 1046/6555、组密码
- 本仓 `docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md` §8
- 本仓 `docs/design/ui/UI_PLUGIN_ARCHITECTURE.md` §3.5