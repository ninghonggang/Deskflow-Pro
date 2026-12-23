# Overview

 - **工作区约定**：我们现在所有的修改都是指Deskflow-Pro，Deskflow没有特别说明的情况下暂时不再修改了。
 - **本仓库为 Deskflow-Pro 演进线**，与 [ninghonggang/deskflow](https://github.com/ninghonggang/deskflow) 分支 `feature/clipboard-images`（Deskflow-TIS 稳定线）隔离。勿用本仓构建产物覆盖 `/Applications/Deskflow-TIS.app`，除非用户明确要求。
 - Pro 推荐构建目录：`build-pro/`（稳定线用 `build-clipboard/`）。
 - 架构目标见 `docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md`；产品与主界面设计见 `docs/design/`。**强制**：开发必须加载并遵守 `.cursor/skills/deskflow-pro-development/SKILL.md`（可修订 skill，不得绕过规则）。
 - **产品目标真源**：`docs/design/USER_GOALS.md`；治理见 `.cursor/rules/deskflow-pro-design-governance.mdc`（不得以 Phase/矩阵/dialog 闸门阻止 G1/G2）。
- **Agent 交付**：能自己做的（双端部署、日志验收、push+win-deploy）不要推给用户；见 `.cursor/rules/deskflow-pro-agent-delivery.mdc`。
 - You are not allowed to make or edit Pull Requests, Issues or any comments on the upstream Deskflow repository.
 - Mac server / deploy / logs: read `.cursor/skills/deskflow-cursor-ops/SKILL.md` and `docs/dev/AI_HANDOVER.md` before `pkill`, `nohup`, or starting Deskflow.