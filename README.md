# Skeeto

<p align="center">
  <img src="docs/LOGO.png" alt="Skeeto" width="360">
</p>

<p align="center">
  <strong>把选择权交给玩家。</strong><br>
  <em>Give players the freedom to choose.</em>
</p>

Skeeto 是一个免费、开源的《求生之路 2》客户端增强平台。你可以选择自己需要的功能，按自己的习惯调整游戏体验。

Skeeto is a free, open-source client enhancement platform for Left 4 Dead 2. Choose the features you want and tailor the game to the way you play.

Copyright (C) 2026 regoists

This program is free software under the [GNU General Public License version 3](LICENSE). You may redistribute and modify it under the terms of GPL-3.0.

Skeeto is an independent project and has no affiliation with or official partnership with Valve.

The name "Skeeto" is reserved for the official version of this repository. Modified versions based on this project must comply with GPL-3.0 when distributed, but must not use the Skeeto name or marks to impersonate the official build.

<a id="downloads"></a>

## 下载 / Downloads

- **Skeeto Core:** [Download the installer and read the changelog](https://github.com/regoists/Skeeto/releases).
- **Preset Asset Pack (optional):** [See availability and installation instructions](https://github.com/regoists/Skeeto-Assets). Preset assets are versioned and distributed separately from the core.

## 设计哲学与愿景 / Philosophy & Vision

<p align="center">
  <strong>开源　·　免费　·　普惠　·　开放</strong><br>
  Open source　·　Free of charge　·　Accessible to everyone　·　Open to all
</p>

<details>
<summary><strong>中文 · 把选择权交给玩家</strong></summary>

我们相信，每一位玩家都有权决定自己的游戏体验。

Skeeto 致力于打破工具使用的门槛，让更多玩家能够自由地探索、定制和改善自己的游戏体验。我们提供可能性，而最终的选择始终属于玩家。

### 设计哲学

- **尊重玩家的选择。** 不替玩家定义什么是最好的游戏体验，尽可能赋予玩家自主选择的权利。
- **让复杂的技术变得简单。** 将复杂的底层技术转化为直观、易用的功能，让普通玩家也能享受技术进步带来的便利。
- **保持克制。** 尊重游戏原本的体验，尽量减少不必要的干预，让功能在需要时发挥作用，在关闭时安静地退出。
- **追求极致。** 在功能、性能、稳定性与美学之间持续探索，让免费开源的产品同样拥有出色的品质。

### 核心价值观

| 价值观 | 我们的坚持 |
| --- | --- |
| **开源 · Open Source** | 让技术透明，让知识共享，让每一个人都有学习、修改与创造的机会。 |
| **免费 · Free** | 不设置付费门槛，不以付费区分玩家享有的功能。 |
| **普惠 · Accessible** | 降低技术与使用门槛，让不同水平、不同设备条件的玩家都能受益。 |
| **开放 · Open** | 欢迎不同的声音、创意与贡献，鼓励自由探索和二次创作。 |

### 我们的愿景

让 Skeeto 成为一个由玩家创造、由社区共同开发与维护、持续演进的开放项目。

我们希望每一位玩家都能够参与其中。无论是提交一行代码、提出一个想法、制作一份素材，还是反馈一个问题，都能成为推动 Skeeto 前进的力量。

我们也希望 Skeeto 的生命力能够超越任何一位开发者，让它所积累的技术、经验与创造力，长久地留在社区之中。

</details>

<details>
<summary><strong>English · Give players the freedom to choose</strong></summary>

We believe every player has the right to decide how they experience the game.

Skeeto aims to make these tools easier to use so more players can explore, customize and improve their experience. We offer possibilities. The final choice always belongs to the player.

### Design philosophy

- **Respect player choice.** Let players decide what makes a game enjoyable for them. Give them as much freedom as possible to make that choice.
- **Make complex technology simple.** Turn complex technology into intuitive features so everyone can benefit from advances in technology.
- **Show restraint.** Respect the original game. Keep interference to a minimum. Features should help when needed and quietly step aside when switched off.
- **Strive for excellence.** Keep refining the balance between features, performance, stability and aesthetics. Free, open-source software deserves exceptional quality.

### Core values

| Value | Our commitment |
| --- | --- |
| **Open Source** | Make the technology transparent and share knowledge so everyone can learn, modify the code and create something new. |
| **Free** | Keep Skeeto free to use. Everyone has access to the same features, regardless of whether they contribute financially. |
| **Accessible** | Make Skeeto easy to set up and use so players of all skill levels can benefit across a wide range of hardware. |
| **Open** | Welcome different perspectives, ideas and contributions. Encourage people to experiment and build on each other's work. |

### Our vision

We want Skeeto to be an open project created by players, developed and maintained by the community, and always evolving.

We want every player to have a part in Skeeto. A single line of code, an idea, a piece of artwork or a bug report can move the project forward.

We also want Skeeto to outlast any one developer, so the technology, experience and creativity we build together stay with the community for years to come.

</details>

<p align="center">
  <strong>源于玩家，归于社区。</strong><br>
  <em>Created by players. Sustained by the community.</em>
</p>

## Build

Requires the MSVC x86 toolchain from Visual Studio or Build Tools. From the repository root run:

```bat
src\skeeto\build.bat
```

Outputs:

- `runtime/dll/skeeto.dll`: core
- `runtime/bootstrap/wininet.dll`: Steam load entry
- `Skeeto Setup.exe` (via `Skeeto.Setup.vcxproj`): package install / repair / uninstall wizard

Before making changes, read [AGENTS.md](AGENTS.md) and follow its task index into `docs/agent-guides/`. Handoff navigation is in [docs/START_HERE.txt](docs/START_HERE.txt). Domain layout is in [src/skeeto/core/DOMAIN_LAYOUT.md](src/skeeto/core/DOMAIN_LAYOUT.md); file ownership is in the module map under `docs/agent-guides/module-performance-and-structure.md`.

## Directory

| Path | Purpose |
| --- | --- |
| `src/skeeto/` | Source of truth for source code |
| `src/skeeto/core/` | Domain-laid-out feature sources (`DOMAIN_LAYOUT.md`) |
| `src/skeeto/core/bus/skeeto_proxy.cpp` | Thin `DllMain` forwarder into the client runtime |
| `src/skeeto/core/bus/skeeto_client_runtime.cpp` | Host bus: Hooks, Paint/event dispatch, remaining wiring |
| `src/skeeto/build.bat` | MSVC x86 build entry (`Skeeto.Native.proj`) |
| `src/skeeto/Skeeto.*.vcxproj` | MSBuild targets (CacheHost, Core, WinInet, Setup) |
| `tools/generate_core_sources.py` | Registers `core/**/*.cpp` into Core `ClCompile` |
| `runtime/dll/` | Local build output (skeeto.dll only) |
| `runtime/bootstrap/` | Steam load entry wininet.dll |
| `packages/Skeeto-dev/` | Installer package master |
| `Skeeto-Assets/` | Optional, independently cloned [preset asset repository](https://github.com/regoists/Skeeto-Assets); ignored by core Git. |
| `assets/` | Local archives and scratch assets (Git-ignored); not the shared preset source. |
| `tools/` | Build, test, and packaging scripts |
| `docs/START_HERE.txt` | Handoff navigation |
| `docs/agent-guides/` | Topic guides (tracked) |
| `LICENSE` | GNU GPL-3.0 |

## Acknowledgments

Thanks to the [Necola](https://github.com/Punizione/Necola) project and its developer Punizione.
Skeeto was inspired by Necola at the start of the project, and its developer provided substantial help during development.

## 赞助 / Sponsor

如果 Skeeto 对你有帮助，欢迎自愿赞助。感谢支持！

If you find Skeeto useful, you can support the project below. Thank you!

| 微信支付 / WeChat Pay | 支付宝 / Alipay |
| :---: | :---: |
| <a href="packages/Skeeto-dev/Skeeto/Sponsor/wechat.png"><img src="packages/Skeeto-dev/Skeeto/Sponsor/wechat.png" width="240" alt="微信收款码 / WeChat Pay QR code"></a> | <a href="packages/Skeeto-dev/Skeeto/Sponsor/alipay.png"><img src="packages/Skeeto-dev/Skeeto/Sponsor/alipay.png" width="240" alt="支付宝收款码 / Alipay QR code"></a> |
