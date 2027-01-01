Skeeto 使用说明 / Player guide
==============================

第一次安装看 1；已经装好，直接看 2 和 3。第 4 节介绍反馈素材，第 5 节处理更新和故障。
Start at 1 for installation, 2 for controls, 3 for HUDs, 4 for feedback assets or 5 for maintenance.

Skeeto 是《求生之路 2》的客户端增强工具。它会使用 Hook 和内存补丁，部分模式和服务器会限制功能。联机前请确认服务器规则。标注为本地服的设置仅供本地主机使用。
Skeeto is a client enhancement for Left 4 Dead 2. It uses hooks and memory patches. Some modes and servers restrict features. Check the server rules before joining. Local-server settings are for the host.

1  安装与迁移 / Installation and migration
-------------------------------------------

核心与素材分开发行。要打开 Skeeto 菜单，先安装核心。更换 HUD 套件无需另装预设素材。
Install the core to open the Skeeto menu. HUD suites work without the optional preset pack.

① 选一种来源 / Choose one source
  GitHub   https://github.com/regoists/Skeeto/releases/latest
  选 Skeeto 发布附件中的 ZIP，跳过名为 Source code 的源码包。
  Download the Skeeto ZIP under Assets. Skip the Source code archives.

  Steam    https://steamcommunity.com/sharedfiles/filedetails/?id=3787239937
  等工坊下载完成，将下面的核心文件复制到游戏目录外，显示文件扩展名，把副本的 .vpk 改为 .zip。
  Wait for the Workshop download. Copy this file outside the game folder, show file extensions and rename the copy from .vpk to .zip.
  Left 4 Dead 2\left4dead2\addons\workshop\3787239937.vpk
  只对核心包做这一步。普通地图和素材 VPK 保持原名。
  This applies only to the core. Leave map and asset VPKs intact.

② 完全退出游戏和旧启动器。在游戏目录外解压整个 ZIP，保留包内目录结构，双击 Skeeto Setup.exe，选择「安装 / 修复」。
  Exit the game and any old launcher. Extract the whole ZIP outside the game folder. Keep the folder structure, run Skeeto Setup.exe and choose Install / Repair.

③ 从 Steam 库浏览游戏本地文件，核对安装器选择的目录。根目录内能看到 left4dead2.exe，里面的 left4dead2 子目录用于放游戏内容。安装完成后用 Steam 启动。
  Browse the local files from your Steam library. Confirm the folder containing left4dead2.exe in Setup. The inner left4dead2 folder holds game content. Launch through Steam after installation.

从 1.x 升级需手动执行一次以上步骤。请勿预先覆盖旧 DLL 或自行删除其他平台文件。安装器会处理可识别的旧入口；还需要的旧启动参数请手动移到 Steam 启动选项。
Upgrading from 1.x requires this one-time migration. Leave existing DLLs and other platforms in place. Setup handles recognized legacy entries. Transfer any launch arguments you still use to Steam.

保留完整解压包以便维护和查阅教程。一般设置位于游戏根目录的 skeeto_setting.ini；主菜单布局、ESC 方案、持枪视角配置等另行保存。换电脑前请一并备份自己的方案和素材。
Keep the extracted package for maintenance and documentation. General settings live in skeeto_setting.ini in the game root. Back up your separate menu layouts, viewmodel profiles and personal assets when changing computers.

2  找到功能 / Find a setting
----------------------------

按 [ 打开数字菜单。首页 [1] 是「设计哲学与愿景」，[2] 是「支持作者」，[3] 是「搜索功能」。若已改绑，使用自己的按键，也可以在控制台输入 skeeto_menu。
Press [ to open the menu. [1] opens Philosophy and Vision, [2] opens Support the creator and [3] opens Search features. If you changed the binding, use your assigned key or type skeeto_menu in the console.

· 搜索支持中文、英文、常用别名和多个关键词。试试“击杀统计”“viewmodel 镜像”或“聊天 字号”。输入时会预览结果，Enter 确认，Esc 取消输入。留空按 Enter 可浏览全部收录条目。
  Search by name, alias or several keywords in English or Chinese. Try “HUD suites” or “viewmodel”. Results update as you type. Enter confirms, Esc cancels editing. Submit a blank query to browse the full index.
· 确认后按结果编号跳转；定位不会改变开关。按 [0] 回到原来的查询和页码。第三方插件内部选项和素材包名称不在索引里。
  Choose a result by number to open its page without changing it. Press [0] to return to your query and page. The index excludes plugin submenus and asset pack names.
· 数字键切换普通开关。带橙色 − / + 的选项先按数字选中，再按减号或加号调整。左右方向键翻页；进入移动模式后按方向键挪动，按住 Shift 加速。特殊页面以屏幕提示为准。
  Use number keys for switches. For orange − / + controls, press the number to select, then adjust with minus or plus. Left/right turn pages. In move mode the arrows reposition the item and Shift speeds up movement. Follow the hints on specialized pages.

3  先选布局，再选信息 / Choose your HUD
----------------------------------------

整套更换血条、队伍和武器栏，进「HUD套件」。只要击杀统计、速度或计时器，进「战斗信息可视化」。要把提示放在游戏角色或场景上，进「世界 HUD」。
Open HUD suites for a complete health, squad and weapon layout. Use Combat information for individual counters, speed or timers. World HUD places markers on characters and in the scene.

HUD 套件一次启用一套。进入套件后打开总开关，再进组件设置。各套独立记住选择；关闭当前套件可恢复原版布局。只想看自己的状态，可打开「仅显示自己（隐藏队友栏）」。
Enable one suite at a time, then open its components. Each suite remembers its own choices. Turn the active suite off to restore the stock layout. Use Self only to hide teammate panels.

  SIGNAL       关卡和战斗信息一览              Chapter and combat readouts
  DEAD PRINT   队友在上方，血量与弹药分列下方  Squad above, health and ammo below
  ORBIT        顶部生命弧，右侧队伍            Health arc above, squad on the right
  KOI          左上水纹，底部队伍              Ripples at upper left, squad below
  VESPER       月轮血条，左侧队伍              Lunar gauge, squad on the left
  SODA         猫咪与心形血条                  Cat and heart motif
  RELAY        底部集中显示生命、弹药和装备    Lower console for health, ammo and gear
  REGALIA      左下孔雀扇，右侧阶梯武器栏      Peacock fan and stepped inventory
  RUSH         右下赛车仪表，左侧队伍与装备    Racing gauges at lower right
  BLOOM        樱枝血条，队伍与装备分列两侧    Cherry boughs with split side panels
  MW4          倾斜血条与橙色武器高光          Slanted health bars and amber highlights
  BF6          绿色血条与双排武器栏            Green health bars and two weapon rows

· 第二页依次为 BLOOM、MW4、BF6。所有 HUD 套件均已内置完整素材，无需另装预设素材包。使用 MW4 或 BF6 时，请停用旧版 tactical_hud_overlay.vpk，以免重复显示。
  Page two lists BLOOM, MW4 and BF6. All HUD suites include their artwork and work without the preset pack. Disable the old tactical_hud_overlay.vpk when using MW4 or BF6 to avoid duplicate displays.
· 组件页也能翻页。十二套 HUD 的击杀列表、个人击杀广播、套件准星和语音图标等组件默认随套件开启，可分别开关。每套独立保存，已有设置不变。
  Use the arrow keys to browse components. The kill feed, personal kill banner, suite crosshair and voice icons start enabled with each suite. Each suite saves your switches separately and keeps your existing settings.
· 「自身互动进度 HUD」和「队友互动进度 · 世界 HUD」默认随套件开启，可分别关闭。不用整套 HUD 时，也可在「战斗信息可视化」和「世界 HUD」中分别选择进度条样式。
  Personal and overhead teammate progress bars start enabled with each suite and have separate switches. Without a suite, choose their styles separately in Combat information and World HUD.
· 套件能显示自身互动进度时才自动隐藏原版进度条。计时按钮和脚本机关会显示套件进度条及可读取的地图提示。如需自动切换，请将「隐藏原版 HUD」中的「进度条」保持关闭。
  A suite hides the stock progress bar only when it can show your progress. Timed buttons and scripted interactions use the suite bar and show map prompts when available. For automatic switching, leave Progress bars off under Hide stock HUD.
· 「战斗信息可视化」的特殊弹药 HUD 可分别开关高爆弹、燃烧弹和激光瞄准器。TAB 计分面板设置第二页可分别开关主武器（含弹药）和副武器。五项默认显示，总开关仍有效。
  In Combat information, select explosive ammo, incendiary ammo and the laser sight separately. Page 2 of the TAB board settings controls the primary weapon with its ammo and the secondary weapon independently. All five options default to visible under their master switches.
· 画面上有两份相同信息时，先对照「战斗信息可视化」中的独立开关。看到多个准星时，检查套件准星、静态准星、动态散布圈、贴图准星和其他 MOD。
  For duplicate counters, check individual Combat information switches. For overlapping sights, check the suite crosshair, static sight, spread ring, texture sight and other mods.
· 「菜单样式」只改变 Skeeto 数字菜单。新配置默认使用 RUSH；自定义主菜单默认 REGALIA，ESC 菜单默认 BLOOM。三处外观和 HUD 套件可分别选择。换主题不会自动打开自定义菜单，也不会覆盖已保存的其他主题选择。
  Menu appearance changes the numbered Skeeto menu. Fresh settings use RUSH there, REGALIA for the custom main menu and BLOOM for ESC. The three menus and your HUD suite are independent. Selecting a theme leaves the other menus and their on/off switches alone.

4  命中反馈与素材 / Hit feedback and assets
------------------------------------------

可选预设素材包 / Optional presets
https://steamcommunity.com/sharedfiles/filedetails/?id=3782512354
https://github.com/regoists/Skeeto-Assets/releases

先在游戏附加内容中确认素材已启用。进「命中反馈」，按需打开总画面、总音效，检查反馈音量，再进「自由组合」分别选择普感和特感的图标、击杀配音。
Enable the pack in Add-ons. Open Hit feedback, enable the visual or sound channels you want, check the volume and use Free Mix to pick Common and Special Infected images and kill sounds separately.

列表为空时，先等工坊下载和挂载完成，再回主菜单检查。反复遇到挂载过晚，可以开启「工坊素材延迟加载补救」。仍有问题，可把素材 VPK 放在 left4dead2\addons\ 本地加载，避免同时启用重复副本。核心包和素材包更新相互独立。
If the list is empty, allow Workshop downloads and mounting to finish, then check again at the main menu. Try Workshop recovery for late mounts. If needed, install the asset VPK under left4dead2\addons\ and avoid enabling duplicate copies. Core and preset updates are independent.

只想换伤害数字的显示方式，搜索“3D 伤害”查看累计、内容和目标过滤。世界 HUD 的伤害数字另有设置。两个位置同时开启会出现两组数字。
Search for “3D damage” to change accumulation, content and target filters. World HUD damage numbers have separate settings. Enabling both can produce duplicate readouts.

5  更新、卸载与排错 / Maintenance and troubleshooting
------------------------------------------------------

更新 / Update
保持订阅核心工坊项目。看到更新准备完成的提示后，完全退出游戏，等更新结束再启动。若文件被占用，退出占用程序后重试。也可下载最新完整包，按第 1 节运行「安装 / 修复」。
Stay subscribed to the core Workshop item. When an update is ready, exit the game fully and let it finish before launching again. If files are locked, close the program using them and retry. You can also run Install / Repair from the latest complete package.

清理和卸载 / Clean up or uninstall
退出游戏，运行 Skeeto Setup.exe。「清理」保留已安装的核心并移除可识别的旧残留。「卸载」移除 Skeeto 核心和加载入口，保留个人设置、自定义资源及其他平台。停用后可取消订阅核心工坊项目。
Exit the game and run Skeeto Setup.exe. Clean up removes recognized leftovers while keeping Skeeto installed. Uninstall removes the core and its loader, preserving settings, personal assets and other platforms. Unsubscribe from the core Workshop item if you no longer use it.

按 [ 没反应 / The menu does not open
在控制台试 skeeto_menu。能打开就检查按键绑定。若提示未知指令，核对 Steam 实际启动的目录中是否有 skeeto.dll 和 bin\wininet.dll，检查安全软件的拦截记录。遇到未知代理文件冲突，先查明文件来源，不要强行覆盖。只在特定服务器失效时请先确认服务器限制。
Try skeeto_menu in the console. If it works, check the key binding. If the command is unknown, check for skeeto.dll and bin\wininet.dll in the installation Steam actually launches and review quarantine notices. Identify any conflicting proxy before replacing it. If the issue is server-specific, check its restrictions.

游玩中帧率突然降低，稍后又恢复 / Intermittent slowdowns
进图后执行 skeeto_render_probe watch。遇到掉帧后执行 skeeto_dump_render_state，把 probe 和 slowest gameplay second 两行连同地图、分辨率、当时开启的 HUD 一起保留。最长观察 30 分钟，期间不必一直开控制台。下一次采样会覆盖结果。各项含义见 Commands.txt。
Run skeeto_render_probe watch after joining a map. Close the console and play. After the slowdown, run skeeto_dump_render_state. Keep the probe and slowest gameplay second lines, map, resolution and active HUDs. Monitoring lasts up to 30 minutes. Starting another sample resets the result. See Commands.txt for details.

报告问题 / Report an issue
https://github.com/regoists/Skeeto/issues
附上版本、游戏模式、本地服或专服、复现步骤、预期和实际结果。显示问题请补充分辨率、缩放、套件和截图。需要日志时，可临时在 Steam 启动项加 -skeeto_debug，复现后退出，查看游戏根目录下 Skeeto_Logs 中对应日期的日志，再移除该启动项。公开分享前遮去个人信息、地址和口令。
Include the version, mode, local or dedicated server, steps, expected result and actual result. For visual issues add resolution, scale, suite and a screenshot. For a diagnostic log, launch once with -skeeto_debug in Steam, reproduce the issue and exit. Open Skeeto_Logs in the game root and select the session date and remove the launch option. Redact personal details, addresses and credentials before sharing.

6  更多设置 / More settings
----------------------------

持枪视角、挂件与快速测试图
------------------------

Skeeto 数字菜单中的“更强大的持枪视角调节”默认关闭。位置 X 为左右、Y 为前后、Z 为上下；数字键选中后用 - / + 调整，Shift 提供细调。可调整角度与旋转原点，支持编辑手持模型和辅助模型。调整与 L4N 位置叠加，不改写 L4N 配置。不同武器 MOD 按模型路径与模型校验值保存到 left4dead2/skeeto/viewmodel/profiles.ini，自动保存，无需手动保存。
Advanced Viewmodel Adjustment is disabled by default. X controls left/right, Y forward/back and Z up/down. Select with number keys, adjust with - / +, and hold Shift for fine adjustments. Angles, pivots, held models and auxiliary models are supported. Changes add to L4N positioning without editing L4N files. Profiles auto-save per model path and checksum to left4dead2/skeeto/viewmodel/profiles.ini.

完整 V 模镜像包含武器和双手。全局镜像与当前模型镜像为互斥控制模式；控制台 skeeto_viewmodel_mirror 0|1|toggle 选择全局模式，也可在游戏键盘 / 鼠标设置中绑定。逐模型模式下，两套共用武器脚本的 V 模如果要求不同镜像状态，会暂停这对模型的镜像，避免骨骼与面剔除不一致。
Full viewmodel mirroring includes weapons and hands. Global and per-model controls are mutually exclusive. skeeto_viewmodel_mirror 0|1|toggle selects global mode and can be bound in Keyboard / Mouse settings. If two viewmodels share weapon script data but request opposite per-model mirror states, mirroring pauses for that pair to keep bones and face culling aligned.

“Vscript功能客户端化”中的“隐藏角色挂件模型”默认总开关及分类开关均关闭，可按需隐藏药品、医疗包 / 电击器、投掷物与 Smoker 舌头挂件。
Hide Items on the Back in Skeetoscript has its master and category switches disabled by default. Choose medicine, medkits / defibrillators, throwables or Smoker tongue accessories as needed.

默认预设的快速测试图入口保留专家难度，出生后自动给予武士刀、消音冲锋枪、医疗包、止痛药、燃烧瓶和冲锋枪激光升级，并开启 sv_cheats。此行为只适用于这些本地测试图入口。
Quick test maps in the default preset retain Expert difficulty, give a katana, silenced SMG, medkit, pills, Molotov and SMG laser sights after spawning, and enable sv_cheats. This behavior applies only to these local test map entries.


菜单编辑器 / Menu editors
------------------

在 Skeeto 菜单的“自定义游戏UI”中，分别设置自定义主菜单 UI 和自定义 ESC 菜单 UI。ESC 模块默认关闭，进入地图后使用；可自定义按钮、文字、滑块、飞出子菜单、服务器/地图信息和时钟，并提供 ConVar 数值预设、原生投票与完整选项入口。默认布局左右两列，中间留空。

编辑器支持中文输入、RGB 文字色、按钮底色与透明度、Ctrl 多选、整体移动、对齐/统一尺寸/等间距和吸附。详细教程：Skeeto\DIY\ESCMenu_ESC菜单UI.txt。ESC 布局、主菜单布局和自定义 HUD 方案互不通用。布局和数值预设保存在 left4dead2\skeeto\escmenu\，不会随安装包替换你的个人设置。

Configure Custom main menu UI and Custom ESC menu UI under Custom game UI. The ESC module is disabled by default and used after entering a map. It supports buttons, text, sliders, flyouts, server/map information, clocks, ConVar value presets, native voting and full settings. The default layout leaves the center clear.

The editor supports RGB text colors, backgrounds/transparency, Ctrl-click selection, group movement, alignment, matching sizes, distribution and snapping. See Skeeto\DIY\ESCMenu_ESC菜单UI.txt. ESC layouts, main-menu layouts and custom HUD profiles are separate. Personal layouts and value presets are stored under left4dead2\skeeto\escmenu\ and are not replaced by this package.


聊天框与控制台 / Chat and console
---------------------------

在“自定义游戏UI”内进入自定义聊天框、控制台面板设置，两项分别开关，默认关闭。聊天框可调整字体、停留时间、颜色、输入时背景、位置和大小；控制台可调整字体、回显与开发输出、背景和标题栏颜色。原生输入、补全、滚动与历史记录继续保留。精确 RGB 等参数见 Skeeto\Commands.txt。
Open the chat and console appearance settings under Custom game UI. Both are independently disabled by default. Chat supports font, lifetime, colors, input-time backgrounds, position and size; console supports font, output, background and title-bar colors. Native input, completion, scrolling and history are retained. See Skeeto\Commands.txt for precise RGB parameters.


Skeeto 插件平台 / Plugin platform
---------------

平台默认关闭。将兼容 Skeeto Plugin API 的 Windows x86 插件入口 DLL 放入 bin\skeeto\plugins\，在 Skeeto插件平台中打开“启动时加载插件”，再完全退出并重启游戏。开关从下次完整启动生效，不会在当前进程强行卸载插件。插件独立管理自己的设置，安装包不附带或自动开启第三方插件。
The platform is disabled by default. Place compatible Windows x86 Skeeto Plugin API entry DLLs in bin\skeeto\plugins\, enable startup loading in Skeeto Plugin Platform, and fully restart the game. The switch applies on the next process start; loaded plugins are not forcibly unloaded. Plugins manage their own settings, and no third-party plugin is bundled or enabled.

玩家安装教程：Skeeto\DIY\Plugins_插件平台.txt。作者开发资料：Skeeto\PluginSDK\，包含公共头文件与 HelloMenu 独立编译示例。普通玩家不需要编译器；L4N、SourceMod 插件和普通代理 DLL 不能直接放进来使用。
Player guide: Skeeto\DIY\Plugins_插件平台.txt. Author SDK: Skeeto\PluginSDK\, including the public header and an independently buildable HelloMenu sample. Players do not need a compiler; L4N/SourceMod plugins and ordinary proxy DLLs are not directly compatible.


7  文件索引 / Package directory
------------------------------

以下路径从解压包中的 Skeeto 文件夹开始。更新日志在它的上一级。
Paths below are relative to the extracted Skeeto folder. The changelog is one level up.

  Commands.txt                         控制台指令与启动项 / Console and launch options
  DIY\Menu_主菜单UI.txt                主菜单和服务器条目 / Main menu and servers
  DIY\ESCMenu_ESC菜单UI.txt            暂停菜单和预设 / Pause menu and presets
  DIY\Background_主菜单背景.txt        图片与视频 / Images and videos
  DIY\Crosshair_贴图准星.txt           VMT 与 VTF / Texture crosshairs
  DIY\HitFeedback_命中反馈.txt         事件与素材 / Feedback events and assets
  DIY\Examples 命中反馈json示例\       JSON 示例 / Sample configurations
  DIY\Agent Skills\README.txt          用助手制作反馈素材 / Assisted asset creation
  DIY\Plugins_插件平台.txt             第三方插件安装 / Third-party plugins
  PluginSDK\README.md                  插件开发 / Plugin development
