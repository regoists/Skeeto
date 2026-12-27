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

## 下载与安装 / Get started

[**核心包 · Latest release**](https://github.com/regoists/Skeeto/releases/latest)　·　[**核心工坊 · Workshop**](https://steamcommunity.com/sharedfiles/filedetails/?id=3787239937)　·　[**可选预设素材 · Presets**](https://steamcommunity.com/sharedfiles/filedetails/?id=3782512354)

1. **下载核心包。** 在发布页选 Skeeto ZIP。使用工坊时，等下载完成，把 `left4dead2/addons/workshop/3787239937.vpk` 复制到游戏目录外，将副本扩展名改为 `.zip`。其他素材 VPK 保持原样。<br>
   **Get the core ZIP** from Releases, or copy the downloaded Workshop core file above outside the game folder and rename the copy to `.zip`. Leave asset VPKs as they are.
2. **完全退出游戏。** 在游戏目录外完整解压，双击 `Skeeto Setup.exe`，选择「安装 / 修复」，核对包含 `left4dead2.exe` 的目录，再从 Steam 启动。通过工坊首次安装也要做这一步。<br>
   **Exit the game.** Extract the entire archive outside the game folder. Run `Skeeto Setup.exe`, choose **Install / Repair**, confirm the folder containing `left4dead2.exe` and launch from Steam. Workshop subscribers also need this first install.
3. **按 `[` 打开菜单，按 `2` 搜索。** 试试输入「HUD套件」或「击杀统计」。按 Enter 查看结果，再按对应数字跳转。<br>
   **Press `[`, then `2` to search.** Try “HUD suites” or “kill counter”. Press Enter and choose a result by number.

> 仓库文档与开发版同步。正式版内容以对应 [Release](https://github.com/regoists/Skeeto/releases) 为准。Skeeto 使用客户端 Hook 和内存补丁，联机前请确认服务器规则。<br>
> These guides follow development. Check the release notes for your installed build. Skeeto uses client hooks and memory patches. Check server rules before joining.

## 玩家指南 / Player guides

| 想做什么 / Task | 从这里开始 / Start here |
| --- | --- |
| 安装、迁移、选择 HUD、排错 / Install, migrate, choose a HUD, troubleshoot | [使用说明 · Player guide](packages/Skeeto-dev/Skeeto/README.txt) · [指令速查 · Commands](packages/Skeeto-dev/Skeeto/Commands.txt) |
| 调整菜单 / Customize menus | [主菜单 · Main menu](packages/Skeeto-dev/Skeeto/DIY/Menu_主菜单UI.txt) · [ESC](packages/Skeeto-dev/Skeeto/DIY/ESCMenu_ESC菜单UI.txt) · [背景 · Backgrounds](packages/Skeeto-dev/Skeeto/DIY/Background_主菜单背景.txt) |
| 自制素材 / Create assets | [命中反馈 · Hit feedback](packages/Skeeto-dev/Skeeto/DIY/HitFeedback_命中反馈.txt) · [贴图准星 · Crosshairs](packages/Skeeto-dev/Skeeto/DIY/Crosshair_贴图准星.txt) · [预设仓库 · Preset repository](https://github.com/regoists/Skeeto-Assets) |
| 使用或编写插件 / Use or write plugins | [安装 · Installation](packages/Skeeto-dev/Skeeto/DIY/Plugins_插件平台.txt) · [Plugin SDK](packages/Skeeto-dev/Skeeto/PluginSDK/README.md) |

[报告问题 / Report an issue](https://github.com/regoists/Skeeto/issues) · [中英更新日志 / Changelog](packages/Skeeto-dev/Skeeto_更新日志.txt)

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

### 谢谢你的支持

Skeeto 一路走来，我独自完成了绝大部分开发与维护工作。

由于我是一个对细节有着近乎偏执追求的完美主义者，总觉得还可以做得更好。小到一个图标、一次动画，大到一整套功能的设计与实现，我都愿意花上许多时间去反复打磨。

这份对极致的追求，也让我在 Skeeto 上投入了大量的时间成本和金钱成本。

如果 Skeeto 让你玩得更开心，<br>
欢迎请我喝杯咖啡，帮我缓解一些开发开销，<br>
也让屏幕这头的我，感受到来自你的那份温暖。

*—— regoists*

**Skeeto 将始终保持免费、开源。赞助完全自愿，所有玩家都享有同样完整的功能。**

### Thanks, survivor.

I've handled most of Skeeto's development and maintenance on my own.

I'm a perfectionist with an almost obsessive eye for detail. I always think I can do better. From a single icon or animation to a whole set of features, I'll happily spend hours refining the design and the code.

That pursuit of perfection has cost me a lot of time and money.

If Skeeto makes your runs more fun,<br>
you're welcome to buy me a coffee. It'll help cover development costs<br>
and send a little warmth my way, too.

*— regoists*

**Skeeto will always be free and open source. Support is entirely optional. Everyone gets the same full set of features.**

| 微信支付 / WeChat Pay | 支付宝 / Alipay | [爱发电 / Afdian](https://ifdian.net/a/regoists) |
| :---: | :---: | :---: |
| <a href="packages/Skeeto-dev/Skeeto/Sponsor/wechat.png"><img src="packages/Skeeto-dev/Skeeto/Sponsor/wechat.png" width="205" alt="微信收款码 / WeChat Pay QR code"></a> | <a href="packages/Skeeto-dev/Skeeto/Sponsor/alipay.png"><img src="packages/Skeeto-dev/Skeeto/Sponsor/alipay.png" width="205" alt="支付宝收款码 / Alipay QR code"></a> | <a href="https://ifdian.net/a/regoists"><img src="packages/Skeeto-dev/Skeeto/Sponsor/afdian.png" width="225" alt="爱发电二维码 / Afdian QR code"></a> |
