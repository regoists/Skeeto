# Domain layout（Phase G + 2026-12-04 根收窄）

Phase G 已完成 `ui_main/`、`ui_esc/`、`navigation/`、`bus/` 等域迁入；2026-12-04 将 `core/` 根上剩余的章节统计、平台 runtime 与跨域薄头收进 `chapstats/`、`platform/`、`shared/`，并把 FPB / freecam / skviewmodel 头归位 `view/`。

MSBuild 通过 `AdditionalIncludeDirectories` 暴露 `core`、`core/settings`、`core/menu`、`core/hud`、`core/clientux`、`core/view`、`core/killfeed`、`core/tab`、`core/nativeui`、`core/ui_main`、`core/ui_esc`、`core/navigation`、`core/bus`、`core/chapstats`、`core/platform`、`core/shared`，因此 `#include "skeeto_foo.h"` 无需改路径。`build.bat` 仍为 MSVC `cl` + 显式 `ClCompile` 列表（经 `Skeeto.Core.vcxproj`）。

## 已迁入域目录

| Dir | 内容 |
| --- | --- |
| `settings/` | 全部 `*_settings.cpp/.h`、`skeeto_settings_registry.*`、`skeeto_settings_file_read.*`、`skeeto_settings_file_save.*`、`skeeto_nativeui_settings.h` |
| `menu/` | 编号菜单壳层 + feature 菜单 TU + `skeeto_menu_layout.*` |
| `hud/` | HUD runtime/paint、overlay 壳与各 HUD `*_externs.h`（含 `skeeto_chapstats_score_hud`） |
| `clientux/` | 客户端 UX runtime、事件/伤害管线、`cfg_override`/`skt_cvar`/`fastload` pump、`memprobe`/`crash_guard`/`sound_volume`/`catalog_precache` 等及对应 `*_bus_externs.h` |
| `view/` | viewmodel、TPS aim、freecam FPB（`skeeto_fpb*`、`skeeto_freecam.h`）、`skeeto_skviewmodel.h`、xhair 运行体 |
| `killfeed/` | `killfeed_types.h`、`killfeed_cs2*`、`killfeed_mod.*` |
| `tab/` | `tab_input`、`tab_board_state`、`tab_board`、`tab_avatar`、`panel_style`、`panel_draw` |
| `nativeui/` | `nativeui_{commands,state,runtime}.*`、`nativeui_{config,menu,game_menu}.h`（设置仍在 `settings/`） |
| `ui_main/` | `skeeto_mainui_*`、`skeeto_ui_main_menu.*` |
| `ui_esc/` | `skeeto_escui_*`、`skeeto_ui_esc_menu.*` |
| `navigation/` | `skeeto_navigation.cpp/.h`、`skeeto_navigation/` 数据 TU（含 `supply_radar/classic_hud_artwork.cpp`） |
| `bus/` | `skeeto_proxy.cpp`、`skeeto_client_runtime.*`、`skeeto_proxy_bridge.h`、`skeeto_host.h`、`skeeto_engine_helpers.*`、`skeeto_surf_helpers.*`、`skeeto_memread.h`、`skeeto_skcmd_*`、`skeeto_kb_*`、根级 `*_bus_externs.h` 窄桥 |
| `chapstats/` | `skeeto_chapstats_*` runtime 簇 + `skeeto_checkpoint_stats.h`（`chapstats_settings` 在 `settings/`） |
| `platform/` | plugins、workshop、career、background（含 `*_externs`）、`cache_offload`、elim_persist、safe/last_music、native/load_chat、player_resource、vgui_panel、source_keys、style |
| `shared/` | 跨域薄头：`trace_types`、`fcvar_bits`、`client_perf_types`、`render_effects`、`recv_proxy`、`bootstrap_*`、`filesystem`、`ui_text`/`ui_en.inc`、`mission`/`local_draw_gate`、`texture_warmup`、`vpk_experiments`、`fast_load.h`、`cache_protocol.h`、`tex_xhair*`、`survivor_glow_palette`、`acid`/`idle`/`perf_guard` externs、`runtime.h`、`staticprop_groups.h` 等；不含业务 `.cpp` |

## 有意保留在 `core/` 根

| 文件 | 说明 |
| --- | --- |
| `DOMAIN_LAYOUT.md` | 本索引 |
| `skeeto_version.generated.h` | 构建生成版本头 |

一次性成熟化 wave 提取脚本已迁至 `archive/tools/maturity-wave-scripts/`；日常工具仍留在 `tools/`（如 `skeeto_core_paths.py`、`generate_menu_discovery.py`）。