Skeeto 用户制作 Skill / User creation skill
==========================================

位置：DIY/Agent Skills/skeeto-hit-feedback/
这是给 AI agent 阅读的制作指南，不是游戏模组，安装 Skeeto 不需要把它复制到游戏目录。

使用方法：
1. 在支持 Skills 的 agent 中，按该工具的说明安装整个 skeeto-hit-feedback 文件夹。
   例如 Codex 可放入你的用户目录 .agents/skills/，重新打开会话后调用 $skeeto-hit-feedback。
2. 也可以直接让 agent 阅读文件夹中的 SKILL.md。制作流程与格式参考已合并在文内，
   离线校验脚本位于 scripts/validate_feedback.py。
3. 提供目标、现有素材和已知的 Skeeto 版本。例如：
   “用这个 Skill 制作普感和特感的击杀反馈。图案放在准星右侧，动画约 0.6 秒，
    保持原素材清晰度，交付可安装素材包。”

涵盖：图片与动画设计、透明度处理、预合成、VMT/VTF 转换和定位、音效、粒子、
素材体积优化、JSON 事件配置、离线校验与游戏内验收。无需 Skeeto 源码。
Python 脚本只用于制作校验，游戏播放不依赖 Python。素材制作可能需要额外工具，
由 agent 根据任务选择。只做离线检查不能代替游戏内的画面、声音和粒子确认。

English:
The skill is in DIY/Agent Skills/skeeto-hit-feedback/. It is an agent guide,
not a game mod. Install the complete folder using your agent's skill instructions,
or ask the agent to read the self-contained SKILL.md. The offline validator is
scripts/validate_feedback.py. Provide the desired result, source assets and
Skeeto version if known. Skeeto source code is not required.
It covers images, animation, VMT/VTF, audio, particles, asset optimization,
JSON configuration and validation. Python is only needed for the optional checker;
offline checks do not replace in-game visual and audio verification.

可选的离线检查 / Optional offline check
--------------------------------------

先解包自己的素材。在 DIY\Agent Skills\skeeto-hit-feedback\ 中打开终端，
把下面的 MyPack 路径换成自己的素材根目录。该目录下应能直接看到 skeeto\，
以及素材用到的 materials\、sound\ 等文件夹。不要传单个 JSON 或 VPK 文件。

Open a terminal in DIY\Agent Skills\skeeto-hit-feedback\. Replace the example
path with the unpacked folder containing skeeto\ and the asset directories.

  python -X utf8 scripts/validate_feedback.py "D:\MyPack"

有外部依赖时可追加 --dependency-root "D:\SharedPack"。如果游戏里已将
JSON 数量上限调为 128，可追加 --style-limit 128，默认按 64 套检查。
Use --dependency-root for another unpacked pack. Match --style-limit to the
in-game JSON limit if you changed it. The default is 64.
