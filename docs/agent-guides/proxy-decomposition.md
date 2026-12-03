# skeeto_proxy.cpp 拆分方案

目标：降低单文件维护成本与增量编译税，**不改变用户可见行为**。

约束见 `AGENTS.md` 与 `module-performance-and-structure.md`：禁止只为行数按前缀零切；迁出必须带着状态、缓存、调用方与生命周期；总线保留挂接、Paint 分发、菜单总入口、ini 登记与事件总路由。

成熟工程总规划（真 TU / 按域目录 / Settings 登记表）见本文件「成熟结构」节；度量脚本：`python tools/measure_proxy_tu.py`。

## 度量（物理 vs 展开）

| 指标 | 含义 | 当前 | 目标 |
| --- | --- | --- | --- |
| `proxy_physical` | `skeeto_proxy.cpp` 行数 | **5**（DllMain → `ClientRuntimeDllMain`） | 总线入口保持极薄 |
| `expanded_tu` | proxy + 直接或嵌套的 `skeeto_*.inc` 展开（度量脚本口径） | **5** | 入口薄度的回归指标 |
| `feature_incs` | 被 proxy 吸入的功能 `.inc` 数 | **0** | 0（生成物除外） |
| `bus_physical` / `bus_expanded_tu` | `skeeto_client_runtime.cpp` 物理行数 / 按同一口径展开 | **48,925 / 48,925** | 主度量，随完整模块迁出降至 ≤12k 级 |
| `bridge` | `skeeto_proxy_bridge.h` | 引擎与 Surface 各有契约头。已清理无外部消费者的声明及模块头中的重复声明，菜单与部分共享状态仍经桥接 | 只留跨 TU 内核符号 |

检查结构进度时，以 `bus_expanded_tu` 为主，并记录每次迁出的状态、入口、清理及设置归属。基线 `1afbe27` 的 proxy 为 71,156 个物理行，核心 DLL 编译源从 12 个增至 92 个。度量脚本展开匹配的 `.inc`。主菜单首页绘制和动作分发已独立编译。按该脚本口径，主运行文件的功能 `.inc` 已全部迁出。`build.bat` 通过 MSBuild 追踪编译和链接输入，核心源清单在 `Skeeto.Core.vcxproj`。

**Menu+late 三切结论（续）**：锚点可行（约 26k/22k/23k）。NativeUi/`CmdArg`/`g_surf` 出头后仍未绿编。根因升级为**跨切面共享态过密**：菜单表/枚举、`XhairT`、函数指针 typedef、`g_*` 两千级同文件耦合。尝试过（1）按需 `extern` 手术抬升；（2）激进 `selectany` 共享头——均卡在错误类型推断或坏声明，已回 `finish_bak` 绿编。下一步不要再整段三切；应先做**共享态单 TU**（或按功能卫星：状态与实现同迁），再压 bus。`tools/_phase2_*.py` 为一次性失败留档，不作为日常维护脚本。

## 原则

1. **整坨迁出**：同一功能的数据、Paint/事件入口、清理边一起走；禁止菜单辅助函数碰巧夹在功能块里一起搬走。
2. **窄桥接**：桥只留引擎/Surf/Cvar/Ent/日志级跨 TU 内核；业务 `g_opt*` 进模块 `*_externs.h` 或域头；**不向 `skeeto_host.h` 堆业务**。
3. **proxy 变薄入口**：当前仅 DllMain 转发；Hook/Paint/Save/事件等在 `client_runtime`。
4. **一次一块**：每阶段 `build.bat` 通过再下一块；禁止「先剪切再修依赖」的大爆炸。
5. **停止条件**：剩余代码是真共享调度，或下一块会拆碎 SaveSettings/MenuPaint 且无法整生命周期带走——记入「暂缓」，不强拆。
6. **同 TU `.inc` 边界**：过渡期按功能横幅切；终点是真 `.cpp`。禁止「下一横幅」盲切超大空洞。
7. **先契约、后迁出**：缺类型/FCVAR/Trace/武器枚举时，先出共享头或窄 API，再切功能。

## 禁止

- `proxy_a.cpp`…按字母切文件
- 为拆分引入框架/反射/插件菜单内核 / 不为结构换 CMake
- 同一 PR 又加功能又大搬迁（结构轮次仅结构）
- 扩大 `skeeto_host.h` 的 Extract scar 区
- 未解耦共享符号/类型时强行升 KillFeed/TAB/菜单巨石真 TU（已验证会炸）

## 阶段（结构债）

| 阶段 | 内容 | 状态 |
| --- | --- | --- |
| P0 | bridge + 度量脚本 + 本文件指标 | **完成** |
| P1 | `script_extras` / `freecam_fpb` 真 TU | 二者已链接。Jockey 音效与采样分支已恢复到基线，FPB 的发布基线实机对照待验 |
| Mature-0 | 物理 vs 展开度量与验收红线 | **完成** |
| Mature-1 | `killfeed_types` + `vgui_panel` 解耦 | KillFeed 共用类型已拆出。VGUI 访问、面板身份和停放恢复已独立编译。原生 HUD 模块持有搜索预算、停放集合、故障恢复和七个设置键。总线保留 Paint 和生命周期的调用点 |
| Mature-2 | TAB/KillFeed/TPS/ClientUx 升真 TU | KillFeed、多项 ClientUx、NetGraph、Clock 和 Memory HUD 等已独立链接。TAB 的双绑定、显示状态和原生面板切换已独立，TAB 与章节结算的 Steam 头像缓存已独立。TAB 独立持有显示设置、击杀账本、玩家行采样和绘制缓存。总线保留菜单预览、Paint 绘制顺序和事件接线。PlayerResource 字段解析和索引缓存已独立，供 TAB、SiPresence 和残局音乐共用。LaserRound 已独立持有 Recv 接线、限量扫描、HUD 和设置。TPS 仍在总线。 |
| Mature-3 | menu bundle / MainUi/EscUi；editor.h 去实现 | 两个编辑器均已独立编译。ESC 模块持有布局、草稿和原生面板恢复；主菜单编辑器持有草稿、输入和编辑绘制，首页默认布局、尺寸约束及动作参数校验已独立。已应用布局和方案编解码也已独立。首页绘制、动作分发和快捷键绑定管理已独立。宿主保留菜单焦点与动作请求调度。 |
| Mature-4 | `core/` 按域目录；artwork 出头文件 | **骨架完成，域文件未迁**。`DOMAIN_LAYOUT.md` 记录目标，工作区域目录只有 README 占位。`classic_hud_artwork.cpp` 已从头文件抽出并独立编译。 |
| Mature-5 | 设置登记表与菜单描述表 | **进行中**。NetGraph、Clock 和 RouteProgress 等已接入设置登记表。坦克与尸潮提示模块统一持有九个设置键，保留布局键的原始逐行解析规则。TAB 和章节统计的五个设置页共用绘制、输入与目录描述表。无消费者的旧菜单登记表已移除。快速加载模块统一持有 18 个保存项和异步旧键的原有加载优先级。章节统计模块持有默认值及 26 个 INI 保存项，保留样式前缀和原有逐行解析。计分权重文件的默认值、读取、重载和旧版本重写已独立。被控 HUD 的 12 个键及布局字号回退归同一模块维护。独立窗口 HUD 的 20 个设置键归同一模块维护，三页共用页面描述中的选项、设置字段与尺寸范围。 |
| 暂缓强拆 | MenuPaintEngine 与 SaveSettings 整体迁移 | 总线内剩余菜单与设置继续按实际所有权迁移。读取模块保留原有固定长度读取和重复键规则。设置保存事务独立管理临时流、备注保留和原子替换，宿主按原顺序序列化。 |

主菜单定向检查使用 `tools/test_mainui_editor.py` 验证独立链接和草稿应用，使用 `tools/test_mainui_preferences.py` 验证快捷键、配置往返和背景页命中区。背景页按滑块的实际高度安排后续控件，测试覆盖四种分辨率及两种字体缩放模式。

## 当前文件地图（proxy / bus）

| 文件 | 角色 |
| --- | --- |
| `skeeto_proxy.cpp` | **极薄入口**：DllMain → `ClientRuntimeDllMain` |
| `skeeto_client_runtime.cpp` | **总线体**：Hook、Paint 分发、Save/Load、事件、未迁出功能 |
| `skeeto_client_runtime.h` | `ClientRuntimeDllMain` 声明 |
| `skeeto_dsp_lock.cpp/.h` | **已链接**真 TU：听声辨位 DSP 锁定 |
| `skeeto_mainui_editor.cpp` + 薄 `.h` | **已链接**，持有主菜单编辑草稿、编辑输入和绘制。定向验证为 `tools/test_mainui_editor.py` |
| `skeeto_mainui_layout_model.cpp` / `skeeto_mainui_layout_types.h` | **已链接**，首页和编辑器共用默认布局、尺寸约束与动作参数校验 |
| `skeeto_mainui_layout.cpp/.h` | **已链接**，持有已应用布局、方案编解码和导入暂存，校验通过后提交布局 |
| `skeeto_mainui_sliders.cpp/.h` | **已链接**，持有背景回放的拖动预览和 Cvar 滑块缓存、写入节流及滑轨绘制 |
| `skeeto_mainui_slot_paint.cpp/.h` | **已链接**，绘制首页和子菜单单个按钮，复用滑块绘制并缓存附件状态提示文字宽度 |
| `skeeto_source_keys.cpp/.h` | **已链接**，集中定义 Source 绑定键名与 Win32 虚拟键的转换，供快捷键和输入模块共用。 |
| `skeeto_mainui_shortcuts.cpp/.h` | **已链接**，管理固定键、引擎绑定缓存、改绑捕获及按键名称。宿主保留切换请求与输入调度。 |
| `skeeto_mainui_home_view.cpp/.h` | **已链接**，调度首页布局绘制、命中登记、子菜单导航与动作分发，通过类型化接口使用宿主的 Paint 状态 |
| `skeeto_escui_editor.cpp` + 薄 `.h` | **已链接**，持有 ESC 菜单绘制、输入、草稿、原生面板恢复和布局文件任务。会话钉由总线负责。定向验证为 `tools/test_escui.py` |
| `skeeto_proxy_bridge.h` | 卫星 TU 窄桥（内核符号；业务 opt 不进此头） |
| `skeeto_engine_helpers.h` / `skeeto_surf_helpers.h` | 引擎读写 / Surf 绘制契约声明（定义仍在 bus） |
| `skeeto_vgui_panel.h` / `skeeto_killfeed_types.h` | 面板接口与 KillFeed 共用类型。`skeeto_vgui_panel.cpp` 持有 VGUI 访问、停放快照和恢复操作 |
| `skeeto_stock_hud.cpp/.h` | **已链接**，持有原生 HUD 面板搜索、停放集合、故障恢复与设置。定向验证为 `tools/test_p0_hud_lifecycle.py` 和 `tools/test_hud_settings_roundtrip.py` |
| `skeeto_settings_registry.*` | 模块设置登记表 |
| `skeeto_overlay_frame.cpp/.h` | **已链接**，负责独立窗口 HUD 的帧组装、快照交接和动画通知节流。宿主采样引擎状态并唤醒 UI 线程。 |
| `skeeto_overlay_render.cpp/.h` | **已链接**，负责独立窗口 HUD 的位图绘制、边界、渲染差异和字体缓存。 |
| `skeeto_panel_style.cpp` / `skeeto_panel_draw.cpp/.h` | TAB 与章节统计共用的样式解析、配色、矩形与文本绘制 |
| `skeeto_laser_round.cpp/.h` | **已链接**，持有红点局提示扫描、Recv 回调、显示与设置。激光描边复用类别和模型识别 |
| `skeeto_native_chat.cpp/.h` | **已链接**，定位并校验原生聊天入口，供加载计时和聊天外观共用 |
| `skeeto_load_chat.cpp/.h` | **已链接**，持有基于加载画面的计时状态和有限重试 |
| `skeeto_fast_load_settings.cpp/.h` | **已链接**，持有快速加载设置默认值、解析和保存，菜单与 Paint 控制器共用设置 |
| `skeeto_safe_music.cpp/.h` | **已链接**，持有安全屋音乐的设置、原生音效识别、章节触发和预览 |
| `skeeto_last_music.cpp/.h` | **已链接**，持有残局音乐配置、回合触发与提示绘制。音频工作线程和资源准备由 `skeeto_background.cpp` 管理 |
| `skeeto_player_resource.cpp/.h` | **已链接**，持有字段布局、限量实体查找及索引缓存。TAB、SiPresence、残局音乐共用读取边界 |
| `skeeto_memory_hud.cpp/.h` | **已链接**，持有内存 HUD 采样、worker、绘制、datacache 清理泵与 `MemoryHudReadDc`（CrashGuard 复用）。设置键在 `skeeto_memory_si_settings.cpp` 并通过登记表加载；总线保留 Paint 调度、菜单与 `client_auto_clear_datacache` |
| `skeeto_si_presence_hud.cpp/.h` | **已链接**，持有 SiPresence 的采样快照、重置与绘制，通过 `skeeto_player_resource.h` 复用 TAB 的 PlayerResource 读取 |
| `skeeto_tab_avatar.cpp/.h` | **已链接**，持有 TAB 与章节结算共享的 Steam 头像轮询、缓存和纹理上传。定向验证为 `tools/test_tab_avatar.py` |
| `skeeto_tab_board.cpp/.h` | **已链接**，持有 TAB 玩家行采样、行缓存、字体和绘制；向 Steam 头像模块提供当前面板的账号顺序 |
| `skeeto_tab_board_state.cpp/.h` | **已链接**，持有 TAB 显示配置、事件击杀和章节采样账本 |
| `skeeto_tab_input.cpp/.h` | **已链接**，持有 TAB 开关、双击设置及两组绑定状态，按现有游戏线程路径切换 Skeeto 面板和原生计分板。定向验证为 `tools/test_tab_input.py` |
| `skeeto_chapstats_settings.cpp/.h` | **已链接**，持有章节统计选项、默认值、INI 解析和序列化 |
| `skeeto_chapstats_score_config.cpp/.h` | **已链接**，持有计分权重和独立 INI 文件，沿用现有重载入口 |
| `skeeto_chapstats_model.cpp/.h` | **已链接**，持有章节统计记录与结算快照，负责槽位、同名处理、快照合并、冻结请求、章节标识和计分。总线保留事件接线、Paint 补采集和原生面板释放顺序 |
| `skeeto_chapstats_native.cpp/.h` | **已链接**，持有原生章节结算主体的发现、停放和恢复状态。定向验证为 `tools/test_chapstats_native.py` |
| `skeeto_chapstats_events.cpp/.h` | **已链接**，负责事件分发、计数与计分提示写入。宿主按现有游戏线程路径提供身份、检查点和缓存快照接口 |
| `skeeto_chapstats_event_state.cpp/.h` | **已链接**，持有坦克事件去重、普通感染者误计数撤销和定长计分提示队列；事件与 Paint 调度仍由总线负责 |
| `skeeto_chapstats_display.cpp/.h` | **已链接**，持有按住、名单刷新节流和手动分页状态。总线保留命令门控、快照生命周期与 Paint 顺序。 |
| `skeeto_chapstats_score_hud.cpp/.h` | **已链接**，持有计分提示 HUD 的字体、绘制和位置调整。总线沿用 Paint 顺序与延迟保存。 |
| `skeeto_chapstats_panel_assets.cpp/.h` | **已链接**，持有结算字体与备用头像缓存，处理预热、Surface 代际变化和加载时复用。 |
| `skeeto_chapstats_lifecycle.cpp/.h` | **已链接**，负责事件冻结、Paint 补采集、原生面板切换与恢复，宿主保留共享队列、战报和分辨率读取。 |
| `skeeto_chapstats_roster.cpp/.h` | **已链接**，负责玩家身份、名单刷新和 TAB 共用的检查点采样。宿主提供已解析字段的读取。 |
| `skeeto_chapstats_paint.cpp/.h` | **已链接**，负责手动查看、菜单预览与结算快照的绘制门控、章节标题及布局参数。名单通过章节采集模块刷新。 |
| `skeeto_chapstats_panel.cpp/.h` | **已链接**，负责章节页签、行排序和五种自定义布局。绘制入口提供已筛选视图参数及资源访问接口。定向验证为 `tools/test_chapstats_pages.py` |
| `skeeto_tex_xhair.h` | VTF 准星 per-mat 调参类型 |
| `skeeto_overlay_window.cpp/.h` | **已链接**，持有共享 GDI+ 会话，管理独立 HUD 的窗口、位图提交和失败重试 |
| `skeeto_xhair_window.cpp/.h` | **已链接**，持有原生准星窗口和提交缓存，处理 Win32 消息、位图提交和销毁 |
| `skeeto_overlay_ui.cpp/.h` | **已链接**，管理准星与独立窗口 HUD 共用的 UI 线程、同步消息与退出。宿主提供显示决策和游戏窗口。 |
| `skeeto_xhair_engine.cpp/.h` | **已链接**，管理原生准星 Cvar 的初始读取、临时覆盖、重新应用与恢复。宿主保留 Paint 线程检查和生命周期接线。 |
| `skeeto_xhair_style.cpp/.h` | **已链接**，持有准星配置、样式预设和材质调参，处理 INI 读写、校验和 GDI 样式绘制 |
| `skeeto_xhair_surface.cpp/.h` | **已链接**，持有静态准星的 Surface 烘焙缓存、纹理 ID 和简化几何路径。总线仍负责显示门控、材质准星、引擎恢复与共享 UI 线程调度 |
| `skeeto_nativeui_state.cpp` + `skeeto_nativeui_settings.h` | NativeUi 配置与状态发布 |
| `skeeto_nativeui_runtime.cpp` | **已链接**，在 Paint 持有原生控件绑定、字体缓存与恢复快照，总线提供地图进入时间戳 |
| `skeeto_idle_flashlight.cpp/.h` + `skeeto_idle_externs.h` | **已链接**闲置手电/视角/人称/武器恢复真 TU |
| `skeeto_acid_outline.cpp/.h` + `skeeto_acid_externs.h` | **已链接**酸液范围描边真 TU |
| `skeeto_throw_land.cpp/.h` + `skeeto_throw_land_externs.h` | **已链接**投掷落点预览真 TU（多段切割） |
| `skeeto_tank_predict.cpp/.h` + `skeeto_tank_predict_externs.h` | **已链接**世界 HUD Tank 行为预测真 TU |
| `skeeto_no_corpse.cpp/.h` + `skeeto_no_corpse_externs.h` | **已链接**清尸/溶解/force-cvar/director/viewroll/perf pump（菜单脚步调节已退回 bus） |
| `skeeto_screenfade.cpp/.h` + `skeeto_screenfade_externs.h` | **已链接**屏幕淡入淡出/血量提示/延迟音效/低弹药 |
| `skeeto_script_extras.cpp/.h` + `skeeto_script_extras_externs.h` | **已链接** parry/ladder/jockey leap/gun reverb；头文件仅 API |
| `skeeto_tongue_cut.cpp/.h` + `skeeto_tongue_cut_externs.h` | **已链接**砍舌提示 HUD；`MenuAdjustTongueCut` 留 bus；settings 已登记 |
| `skeeto_hold_to_fire.cpp/.h` + `skeeto_hold_to_fire_externs.h` | **已链接**按住连发 + 霰弹自动装填；settings 已登记 |
| `skeeto_stagger_hud.cpp/.h` + `skeeto_stagger_hud_externs.h` | **已链接**特感踉跄 HUD；菜单留 bus；`StaggerHudResolveActivityFn` 仍共享 |
| `skeeto_tps_aim.cpp/.h` + `skeeto_tps_aim_externs.h` | **已链接**第三人称弹道修正真 TU；settings 已登记；`g_tpsAim*` 供 FreeCam 链接 |
| `skeeto_freecam_fpb.cpp/.h` | **已链接**自由镜头 + FPB；菜单留 bus；与 TPS 共享 ClientMode 指纹（`g_tpsAim*` / `TpsAimResolve`） |
| `skeeto_killfeed_mod.cpp/.h` + `_externs.h` | **已链接**击杀播报运行体；菜单留 bus；settings 已登记；勿与未入链 `skeeto_killfeed.cpp` 双链 |
| `skeeto_mate_alert.cpp/.h` + `_externs.h` | **已链接**队友警报（末命/低血/救援）；菜单留 bus；settings 已登记；`MatePlace`/`g_matePlace`/`g_optMate*` 在模块 |
| `skeeto_voice_hud.cpp/.h` + `_externs.h` | **已链接**开麦提示 HUD；模块持有配置、解析、校验与保存；菜单留 bus |
| `skeeto_tank_notice_hud.cpp/.h` + `_externs.h` | **已链接**坦克/尸潮出现提示；菜单留 bus；全部 settings（含 `tanknoticehud_*`）经登记表加载 |
| `skeeto_memory_si_settings.cpp/.h` | 内存 HUD 和在场特感 HUD 配置，含默认值、解析、校验、保存与登记表加载；采样和绘制仍在 bus |
| `skeeto_route_progress_hud.cpp/.h` + `_externs.h` | **已链接**战役完成度 HUD；菜单留 bus；settings 已登记 |
| `skeeto_director_phase_hud.cpp/.h` + `_externs.h` | **已链接**导演阶段提示；菜单留 bus；settings 已登记；`DirectorTempoRead`/`FindPat` |
| `skeeto_killstreak_hud.cpp/.h` + `_externs.h` | **已链接**连杀 HUD；菜单留 bus；运行时状态、`KillStreakSound*` 扫描与 settings 在模块 |
| `skeeto_netgraph_hud.cpp/.h` + `_externs.h` | **已链接**网络状态 HUD，采样与绘制随模块，设置已登记，菜单与关停时的采样清理调用留在总线 |
| `skeeto_clock_hud.cpp/.h` + `_externs.h` | **已链接**世界时钟 HUD，绘制和字体缓存随模块，设置已登记，菜单留在总线 |
| `skeeto_trace_types.h` | CONTENTS_* + TraceRay/TraceResult POD |
| `skeeto_fcvar_bits.h` / `skeeto_client_perf_types.h` / `skeeto_render_effects.h` | FCVAR / glow-perf 组 / EF_NODRAW 与 dissolve 时长 |
| `skeeto_menu_catalog.generated.inc` / `skeeto_ui_en.inc` | 生成物 / 文案，允许保留 `.inc` |
| `skeeto_navigation/supply_radar/classic_hud_artwork.cpp` | **已链接** artwork 数据真 TU |

## 成熟结构目标

- 功能默认真 `.cpp` + 窄 `.h`；`.inc` 仅生成物
- 入口 proxy 极薄；总线体继续按域真 TU 下降
- 日后目录：`bus/` `menu/` `hud/` `view/` `clientux/` `tab/` `killfeed/` `ui_main/` `ui_esc/` `nativeui/` `navigation/`（真 TU 稳定后再 git mv）
- 大实现禁止长期躺在被多方 include 的 `.h`；artwork 出头文件

## 验收

每阶段：`cmd /c src\skeeto\build.bat` 成功；`python tools/measure_proxy_tu.py` 记录指标；相关开关默认关时无额外热路径；模块图更新入口符号。

### 当前结构检查点

- Jockey 跳跃音效和采样分支已恢复到 `1afbe27`，定向源码对比通过。格挡和连杀音效的设置读取恢复为基线的有界读取，使用实际回调验证 CRLF、LF、末行无换行的输入。
- `skeeto_globals.h/.cpp` 为未跟踪草稿，编译清单和有效包含链均未接入。`g_offTankEyeAngles`、`g_offTankAngRotation` 由总线定义。草稿留在本地。
- 2026-11-28 23:02 的 MSVC x86 构建与部署成功。本地核心和启动 DLL 与游戏目录副本的 SHA-256 分别相同。
- 用户发现选项曾关闭，开启后在正式 2.2.23 运行正常。此前的现象未证实为重构回归。源码核对覆盖 FPB、闲置恢复、自动连射和弹反的主要入口、初值、设置与 Paint／事件分发。已确认的弹反门控修复仍保留，重构 DLL 的同条件实机对照尚未完成。
- 设置登记回调的离线对照覆盖 41 个配置键的默认值、合法值、边界与音效路径。迁出的登记回调接受旧版忽略的大写键。原先观察到的开关变化来源尚未确定。

### 后续拆分的离线基线

`python tools/verify_refactor.py --ref 1afbe27 --ref feddd4c` 在系统临时目录分别构建并检查两份源码。`python tools/verify_refactor.py` 检查当前工作树，启动失败路径测试读取当前工作树已构建的 DLL。`--list` 列出检查项，可重复使用 `--check` 选择定向检查。

| 版本 | MSVC x86 | 离线结果 |
| --- | --- | --- |
| 正式 2.2.23，`1afbe27` | 通过 | 13/15。菜单导航夹具缺少 `g_soundVolumeAuxSel`，HUD 生命周期夹具缺少两个伤害字体函数 |
| 结构检查点 `feddd4c` | 通过 | 14/15。菜单导航夹具缺少 `g_soundVolumeAuxSel` |

默认验收包含 `ui-text`，检查本地化表、格式参数和中文文案。历史版本使用各自的文案和检查规则。默认验收也包含 `payload`，核对核心与启动 DLL 的运行产物、开发包及清单 SHA-256。`--installed-root` 加上 `--installed-ref 1afbe27` 可核对现有游戏目录是否仍是发布基线。验收候选安装时省略 `--installed-ref`，使用本地开发包清单。

发布基线 `1afbe27` 和结构检查点 `feddd4c` 均已用 `--check payload --check startup` 重新构建并通过同一组产物与启动检查。重新构建的 SHA-256 用于识别各自的本地产物。日常游戏目录仍以发布提交中的清单为准。

隔离检出 `bb67a4ef` 的增量验证也已通过。该次测量为干净构建 51.75 秒、无改动重建 3.68 秒、单个 C++ 文件改动 4.58 秒。共享头只重编预期消费者，缓存助手资源变更只触发所需目标。两份 x86 DLL、WinINet 导出、嵌入资源与隔离部署哈希均通过检查。 游戏运行期间可使用 `python tools/test_incremental_build.py --index --skip-deploy` 执行编译依赖、产物和源码镜像检查，部署仍使用维护脚本的退出门槛。

当前夹具已补齐导航用的变量，原断言继续使用。各版本的启动测试统一使用当前夹具，其中临时配置关闭工坊更新，避免离线测试弹出 Steam 迁移提示。FPB、闲置恢复、弹反、自动连射、NetGraph 和时钟的同配置实机对照待做。

当前工作树默认执行 `hud-settings`、`memory-hud`、`overlay-hud` 和 `crosshair`。它们分别覆盖真实设置读写和保存失败、内存 HUD 旧键优先级与生命周期、独立窗口 HUD 的帧与菜单绑定、准星的样式与 Cvar 恢复。`viewmodel-io` 验证后台工作线程、配置快照、Unicode 路径和原子替换。`viewmodel-profile` 验证独立配置编解码与姿态数学。Batch 4 将持枪视角 Hook、配置库、脏标记保存调度、镜像/缩放泵与菜单调节迁入 `skeeto_viewmodel_runtime.cpp/.h`，总线仅保留菜单页绘制与 Paint/输入转发。
