# Domain layout (Phase G)

Phase G wave 3：`clientux/` 迁入客户端 UX runtime 与支撑 TU（含 `stagger_hud`、扫描/听觉、伤害与事件管线、`cfg_override`/`skt_cvar`/`fastload` pump、`memprobe`/`crash_guard`/`sound_volume`/`catalog_precache` 等）；`view/` 迁入 viewmodel、TPS aim、freecam FPB 与 xhair 运行体；顺带迁入 `killfeed/`、`tab/`、`nativeui/` 小型域。wave 2 已完成 `hud/` + `menu/` feature 页；`bus/`、`client_runtime` 留给 wave 4。

MSBuild 通过 `AdditionalIncludeDirectories` 暴露 `core`、`core/settings`、`core/menu`、`core/hud`、`core/clientux`、`core/view`、`core/killfeed`、`core/tab`、`core/nativeui`，因此 `#include "skeeto_foo.h"` 无需改路径。`build.bat` 仍为 MSVC `cl` + 显式 `ClCompile` 列表。

## 已迁入域目录

| Dir | 内容 |
| --- | --- |
| `settings/` | 全部 `*_settings.cpp/.h`、`skeeto_settings_registry.*`、`skeeto_settings_file_read.*`、`skeeto_settings_file_save.*`、`skeeto_nativeui_settings.h` |
| `menu/` | 编号菜单壳层 + feature 菜单 TU（**未迁**：`ui_main_menu`/`ui_esc_menu` 仍在 `core/` 平铺；`skcmd_menu`、各 `nativeui_*_menu` 等待 `ui_*` 波次） |
| `hud/` | HUD runtime/paint、overlay 壳与各 HUD `*_externs.h` |
| `clientux/` | `dsp_lock`、`idle_flashlight`、`acid_outline`、`throw_land`、`tank_predict`、`no_corpse`、`screenfade`、`script_extras`、`tongue_cut`、`hold_to_fire`、`stagger_hud`、`throw_notice`、`client_dmg_num`、`laser_round`、`spotlight`；`clientux_scan*`、`listen_local*`、`silent_si`、`listen_director`；`hit_feedback*`、`si_health`、`damage_events*`、`local_play`、`bot_names`、`game_events*`、`netvars`；`cfg_override_impl*`、`skt_cvar*`、`fastload_game_pump*`；`memprobe`、`reload_progress`、`crash_guard_runtime*`、`sound_volume_runtime*`、`catalog_precache*` 及对应 `*_bus_externs.h` |
| `view/` | `viewmodel_{io,profile_codec,runtime}.*`、`tps_aim*`、`freecam_fpb.*`、`xhair_{runtime,engine,style,surface,window}.*`、`xhair_palette.h`、`xhair_runtime_bus_externs.h` |
| `killfeed/` | `killfeed_types.h`、`killfeed_cs2*`、`killfeed_mod.*` |
| `tab/` | `tab_input`、`tab_board_state`、`tab_board`、`tab_avatar`、`panel_style`、`panel_draw` |
| `nativeui/` | `nativeui_{commands,state,runtime}.*`、`nativeui_{config,menu,game_menu}.h`（设置仍在 `settings/`） |

## 仍平铺待迁（按目标域）

| Dir | Current flat owners（摘要） |
| --- | --- |
| `bus/` | `skeeto_proxy.cpp`、`skeeto_client_runtime.*`、`skeeto_engine_helpers.*`、`skeeto_surf_helpers.*`、`skeeto_host.h`、`skeeto_memread.h`；`skeeto_skcmd_*` 与 `*_bus_externs.h` 窄桥；features/runtime 接线仍大量在此 |
| `ui_main/` | `skeeto_mainui_*`、`skeeto_ui_main_menu.*` |
| `ui_esc/` | `skeeto_escui_*`、`skeeto_ui_esc_menu.*` |
| `navigation/` | `skeeto_navigation.cpp`、`skeeto_navigation/` 数据 TU；`navigation_menu` 已在 `menu/` |

共享类型头（非域迁出）：`skeeto_trace_types.h`、`skeeto_fcvar_bits.h`、`skeeto_client_perf_types.h`、`skeeto_render_effects.h`、`skeeto_bus_types.h`、`skeeto_bus_constants.h`。

## Phase G 后续波次顺序

1. ~~`hud/`~~ — wave 2
2. ~~`clientux/`~~、~~`view/`~~ — **wave 3**（含 `killfeed/`、`tab/`、`nativeui/` 小迁）
3. `bus/` — wave 4：`proxy` + `client_runtime` 与剩余窄桥
4. `ui_main/`、`ui_esc/`、残余 `nativeui` 菜单接线（可按依赖穿插）