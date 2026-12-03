# Domain layout（Phase G complete）

Phase G wave 4 完成：`ui_main/`、`ui_esc/`、`navigation/`、`bus/` 迁入；wave 3 已完成 `clientux/`、`view/`、`killfeed/`、`tab/`、`nativeui/`；wave 2 已完成 `hud/`、`menu/` feature 页。

MSBuild 通过 `AdditionalIncludeDirectories` 暴露 `core`、`core/settings`、`core/menu`、`core/hud`、`core/clientux`、`core/view`、`core/killfeed`、`core/tab`、`core/nativeui`、`core/ui_main`、`core/ui_esc`、`core/navigation`、`core/bus`，因此 `#include "skeeto_foo.h"` 无需改路径。`build.bat` 仍为 MSVC `cl` + 显式 `ClCompile` 列表（经 `Skeeto.Core.vcxproj`）。

## 已迁入域目录

| Dir | 内容 |
| --- | --- |
| `settings/` | 全部 `*_settings.cpp/.h`、`skeeto_settings_registry.*`、`skeeto_settings_file_read.*`、`skeeto_settings_file_save.*`、`skeeto_nativeui_settings.h` |
| `menu/` | 编号菜单壳层 + feature 菜单 TU + `skeeto_menu_layout.*` |
| `hud/` | HUD runtime/paint、overlay 壳与各 HUD `*_externs.h` |
| `clientux/` | 客户端 UX runtime、事件/伤害管线、`cfg_override`/`skt_cvar`/`fastload` pump、`memprobe`/`crash_guard`/`sound_volume`/`catalog_precache` 等及对应 `*_bus_externs.h` |
| `view/` | viewmodel、TPS aim、freecam FPB、xhair 运行体 |
| `killfeed/` | `killfeed_types.h`、`killfeed_cs2*`、`killfeed_mod.*` |
| `tab/` | `tab_input`、`tab_board_state`、`tab_board`、`tab_avatar`、`panel_style`、`panel_draw` |
| `nativeui/` | `nativeui_{commands,state,runtime}.*`、`nativeui_{config,menu,game_menu}.h`（设置仍在 `settings/`） |
| `ui_main/` | `skeeto_mainui_*`、`skeeto_ui_main_menu.*` |
| `ui_esc/` | `skeeto_escui_*`、`skeeto_ui_esc_menu.*` |
| `navigation/` | `skeeto_navigation.cpp/.h`、`skeeto_navigation/` 数据 TU（含 `supply_radar/classic_hud_artwork.cpp`） |
| `bus/` | `skeeto_proxy.cpp`、`skeeto_client_runtime.*`、`skeeto_proxy_bridge.h`、`skeeto_host.h`、`skeeto_engine_helpers.*`、`skeeto_surf_helpers.*`、`skeeto_memread.h`、`skeeto_skcmd_*`、`skeeto_kb_*`、根级 `*_bus_externs.h` 窄桥（`level_init`、`hub_menu`、`survivor_glow` 等） |

## 有意保留在 `core/` 根（Phase H 后仍留在根）

| 类别 | 文件（摘要） |
| --- | --- |
| 共享总线类型 | `skeeto_bus_types.h`、`skeeto_bus_constants.h`、`skeeto_trace_types.h`、`skeeto_fcvar_bits.h`、`skeeto_client_perf_types.h`、`skeeto_render_effects.h` |
| 章节统计 runtime | `skeeto_chapstats_*`（设置已在 `settings/`；score HUD 在 `hud/`） |
| 平台/杂项 runtime | `skeeto_plugins.*`、`skeeto_background.*`、`skeeto_style.*`、`skeeto_career.*`、`skeeto_workshop.*`、`skeeto_cache_offload.*`、`skeeto_elim_persist.*`、`skeeto_safe_music.*`、`skeeto_last_music.*`、`skeeto_native_chat.*`、`skeeto_load_chat.*`、`skeeto_player_resource.*`、`skeeto_vgui_panel.*`、`skeeto_source_keys.*` |
| 引导/纹理 | `skeeto_bootstrap_*`、`skeeto_fast_load.h`、`skeeto_texture_warmup.h`、`skeeto_vpk_experiments.h` 等仅头文件支撑 |
| UI 文案 | `skeeto_ui_text.h`、`skeeto_ui_en.inc` |
| 跨域薄头 | `skeeto_tex_xhair*`、`skeeto_perf_guard_externs.h`、`skeeto_background_externs.h` 等 |

Phase H 入口：在 `bus/` 域目录已就位的前提下继续 proxy/client_runtime 变薄与 feature 接线外移；上表「章节统计」「平台杂项」等可单独开域或挂入已有域，不阻塞 Phase H 的 bus 分解。