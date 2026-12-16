# Overview

 - **本仓库为 Deskflow-Pro 演进线**，与 [ninghonggang/deskflow](https://github.com/ninghonggang/deskflow) 分支 `feature/clipboard-images`（Deskflow-TIS 稳定线）隔离。勿用本仓构建产物覆盖 `/Applications/Deskflow-TIS.app`，除非用户明确要求。
 - Pro 推荐构建目录：`build-pro/`（稳定线用 `build-clipboard/`）。
 - 架构目标见 `docs/architecture/DESKFLOW_PRO_ARCHITECTURE.md`。
 - You are not allowed to make or edit Pull Requests, Issues or any comments on the upstream Deskflow repository.
 - Mac server / deploy / logs: read `.cursor/skills/deskflow-cursor-ops/SKILL.md` and `docs/dev/AI_HANDOVER.md` before `pkill`, `nohup`, or starting Deskflow.