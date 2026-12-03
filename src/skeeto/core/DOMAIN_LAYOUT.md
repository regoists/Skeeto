# Domain layout (Phase G)

Phase G wave 1：`settings/` 与 `menu/`（壳层）已 `git mv`；其余域仍平铺在 `core/`。`navigation/` 沿用既有 `skeeto_navigation/` 子树，不另建顶层 `navigation/` 目录。

MSBuild 通过 `AdditionalIncludeDirectories` 暴露 `core`、`core/settings`、`core/menu`，因此 `#include "skeeto_foo.h"` 无需改路径。`build.bat` 仍为 MSVC `cl` + 显式 `ClCompile` 列表。

## 已迁入域目录

| Dir | 内容 |
| --- | --- |
| `settings/` | 全部 `*_settings.cpp/.h`、`skeeto_settings_registry.*`、`skeeto_settings_file_read.*`、`skeeto_settings_file_save.*`、`skeeto_nativeui_settings.h`（共 28 组 feature 设置 + 注册表/文件 IO） |
| `menu/` | 编号菜单壳层：`skeeto_menu_layout.*`、`skeeto_menu_page.h`、`skeeto_menu_pages.h`、`skeeto_menu_shell_pages.*`、`skeeto_menu_shell_externs.h`、`skeeto_menu_discovery*.h`、`skeeto_menu_params.h`、`skeeto_menu_catalog.generated.inc` |

## 仍平铺待迁（按目标域）

| Dir | Current flat owners（摘要；非穷举） |
| --- | --- |
| `bus/` | `skeeto_proxy.cpp`（DllMain 转发入口）、`skeeto_client_runtime.*`、`skeeto_proxy_bridge.h`、`skeeto_engine_helpers.*`、`skeeto_surf_helpers.*`、`skeeto_host.h`、`skeeto_memread.h`；`skeeto_skcmd_*` 命令分派与 `*_bus_externs.h` 窄桥；`skeeto_recv_proxy.h`、`skeeto_client_perf_types.h`；features/runtime 接线仍大量在此 |
| `menu/`（余量） | **约 105** 个 `skeeto_*_menu.cpp/.h` 仍在 `core/` 根（各 feature 编号页与 paint 表） |
| `clientux/` | **已链真 TU**：`skeeto_dsp_lock.*`、`skeeto_idle_flashlight.*`、`skeeto_acid_outline.*`、`skeeto_throw_land.*`、`skeeto_tank_predict.*`、`skeeto_no_corpse.*`、`skeeto_screenfade.*`、`skeeto_script_extras.*`、`skeeto_tongue_cut.*`、`skeeto_hold_to_fire.*`、`skeeto_stagger_hud.*`；`skeeto_clientux_scan*`、`skeeto_listen_local.*` 等扫描/听觉 UX 仍在 bus |
| `killfeed/` | `skeeto_killfeed_types.h`、`skeeto_killfeed_cs2*.{h,inl}`；**已链** `skeeto_killfeed_mod.*`；`skeeto_killfeed_menu.*` 暂留平铺 |
| `tab/` | `skeeto_tab_input.*`、`skeeto_tab_board_state.*`、`skeeto_tab_board.*`、`skeeto_tab_avatar.*`、`skeeto_panel_style.*`、`skeeto_panel_draw.*`；`skeeto_tab_chap.h` 等声明头；Tab 菜单 TU 仍与 bus 混排 |
| `view/` | `skeeto_freecam_fpb.*`（clientux 与 view 交界）、`skeeto_tps_aim.*`、`skeeto_viewmodel_{io,profile_codec,runtime}.*` 及对应 `*_menu.h` |
| `hud/` | `skeeto_hud.cpp`（witch/upgradeammo 等混杂 settings 键）；**已链** `skeeto_mate_alert`、`skeeto_voice_hud`、`skeeto_tank_notice_hud`、`skeeto_route_progress_hud`、`skeeto_director_phase_hud`、`skeeto_killstreak_hud`、`skeeto_netgraph_hud`、`skeeto_clock_hud`、`skeeto_team_hud`、`skeeto_map_hud`、`skeeto_memory_hud`、`skeeto_si_presence_hud`、`skeeto_elim_hud`、`skeeto_satellite_hud*`、`skeeto_overlay_*`（渲染壳）、`skeeto_world_notice`、`skeeto_stock_hud`、chapstats score HUD 等 |
| `ui_main/` | `skeeto_mainui_*`（layout、editor、services、home_view、shortcuts、slot_paint 等）、`skeeto_ui_main_menu.*` |
| `ui_esc/` | `skeeto_escui_*`、`skeeto_ui_esc_menu.*` |
| `nativeui/` | `skeeto_nativeui_{config,state,runtime,commands}.*`、`skeeto_nativeui_menu.h`、`skeeto_native_chat.*`、`skeeto_nativeui_game_menu.h` |
| `navigation/` | 实现位于 `skeeto_navigation/`（含 `supply_radar/`、`classic_hud_artwork.cpp` 数据 TU）；`skeeto_navigation.cpp`、`skeeto_navigation_menu.*` 仍在 `core/` 根 |

共享类型头（非域迁出）：`skeeto_trace_types.h`、`skeeto_fcvar_bits.h`、`skeeto_client_perf_types.h`、`skeeto_render_effects.h`、`skeeto_bus_types.h`、`skeeto_bus_constants.h`。

## Phase G 后续波次顺序

1. `hud/` — HUD paint/runtime TU 成簇
2. `clientux/` — 已链 clientux 真 TU
3. `view/` — viewmodel / TPS / freecam 运行体
4. `bus/` — 最后迁 `proxy` + `client_runtime` 与剩余窄桥

`tab/`、`killfeed/`、`ui_main/`、`ui_esc/`、`nativeui/` 可在 hud/clientux 之间按依赖穿插小波次。