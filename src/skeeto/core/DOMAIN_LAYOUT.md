# Domain layout（Phase G + 2026-12-04 根收窄 + Mature-6 P1 二级目录）

Phase G 已完成 `ui_main/`、`ui_esc/`、`navigation/`、`bus/` 等域迁入；2026-12-04 将 `core/` 根上剩余的章节统计、平台 runtime 与跨域薄头收进 `chapstats/`、`platform/`、`shared/`。**P1（2026-12-04）** 在 `menu/`、`clientux/`、`hud/`、`bus/` 内按功能簇增加二级子目录。**P2（2026-12-04）** 收口 include 契约：MSBuild 仅暴露 `core`（Skeeto.Core / WinInet 另含 `plugin_sdk\include`；WinInet 另含生成目录），源码统一 `#include "<域[/子域]/…>"`（相对 `core/` 的路径）。

示例：`#include "menu/pages/skeeto_elim_menu.h"`、`#include "bus/helpers/skeeto_engine_helpers.h"`、`#include "navigation/skeeto_navigation/render.h"`。禁止再依赖多个域目录撞进 `AdditionalIncludeDirectories` 做扁平 `#include "skeeto_foo.h"`（生成头 `skeeto_version.generated.h` 仍躺在 `core/` 根；Plugin SDK 的 `skeeto_plugin_api.h` 走 `plugin_sdk/include`）。`build.bat` 仍走 MSVC `cl`。`Skeeto.Core.vcxproj` 的 `ClCompile` 由 `tools/generate_core_sources.py` 按磁盘 `core/**/*.cpp` 生成。含 `.cpp` 的一级目录和二级目录必须在下面的表里有条目；本文件不维护文件名清单。

## 一级域目录

| Dir | 内容 |
| --- | --- |
| `settings/` | 全部 `*_settings.cpp/.h`、`skeeto_settings_registry.*`、设置文件读写、 `skeeto_nativeui_settings.h` |
| `view/` | viewmodel、TPS aim、freecam FPB、xhair 运行体 |
| `killfeed/` | `killfeed_types.h`、`killfeed_cs2*`、`killfeed_mod.*` |
| `tab/` | `tab_input`、`tab_board_state`、`tab_board`、`tab_avatar`、`panel_style`、`panel_draw` |
| `nativeui/` | `nativeui_{commands,state,runtime}.*`、`nativeui_{config,menu,game_menu}.h` |
| `ui_main/` | `skeeto_mainui_*`、`skeeto_ui_main_menu.*` |
| `ui_esc/` | `skeeto_escui_*`、`skeeto_ui_esc_menu.*` |
| `navigation/` | `skeeto_navigation.cpp/.h`、`skeeto_navigation/` 数据 TU |
| `chapstats/` | `skeeto_chapstats_*` runtime 簇 + `skeeto_checkpoint_stats.h` |
| `platform/` | plugins、workshop、career、background、cache_offload、elim_persist、音乐、native/load_chat、player_resource、vgui_panel、source_keys、style |
| `shared/` | 跨域薄头与轻基础设施；不含业务 `.cpp` |

## 二级域子目录（P1）

### `menu/`

| Subdir | 内容 |
| --- | --- |
| `menu/shell/` | `skeeto_menu_layout.*`、`skeeto_menu_pages.h`、`skeeto_menu_catalog.generated.inc`、`skeeto_menu_discovery*`（含 `*_runtime.cpp` / host 绘制模板头）、`skeeto_menu_return.*`、`skeeto_menu_input_runtime.*`、`skeeto_menu_paint_engine.*`、`skeeto_menu_params.h`、`skeeto_menu_shell_pages.*`、`skeeto_menu_shell_externs.h`、`skeeto_menu_page.h` |
| `menu/pages/` | 全部 feature `*_menu.*`（含 `*_menu_externs.h`、`*_menu_paint.inl`） |

### `clientux/`

| Subdir | 内容 |
| --- | --- |
| `clientux/combat/` | `hit_feedback*`、`si_health*`、`damage_events*`、`client_dmg_num*`、`throw_notice*`、`stagger*` |
| `clientux/scan/` | `clientux_scan*`、`acid_outline*`（扫描/轮廓体） |
| `clientux/listen/` | `listen_local*`、`listen_director*`、`silent_si*` |
| `clientux/system/` | 其余 clientux runtime：`crash_guard`、`memprobe`、`fastload`、`cfg_override`、`skt_cvar`、`sound_volume`、`catalog_precache`、`netvars`、`game_events`、`local_play`、`bot_names`、`throw_land`、`tank_predict`、`hold_to_fire`、`laser_round`、`spotlight` 等及对应 `*_bus_externs.h` |

### `hud/`

| Subdir | 内容 |
| --- | --- |
| `hud/team/` | `team_hud*`、`mate_*` |
| `hud/world/` | `world_notice*`、`map_hud*`、`finale*`、`route_progress*`、`director_phase*`、`tank_notice*` |
| `hud/ammo/` | `ammo_map_hud_*`、`skeeto_overlay_*`（独立弹药 overlay 线程壳） |
| `hud/satellite/` | 其余 HUD：`satellite_*`、`hud_nest_paint`、`voice_hud`、`clock_hud`、`netgraph_hud`、`killstreak_hud`、`elim_hud`、`haz_hud`、`fire_gate_hud`、`cache_offload_hud`、`adren_shove_hud`、`stock_hud`、`si_presence_hud`、`supply_scan_hud`、`chapstats_score_hud`、`skeeto_hud.*` 等 |

### `bus/`

| Subdir | 内容 |
| --- | --- |
| `bus/helpers/` | `skeeto_engine_helpers.*`、`skeeto_surf_helpers.*`、`skeeto_memread.h` |
| `bus/commands/` | `skeeto_skcmd_*`、`skeeto_kb_*`、`skeeto_skcmd_register.cpp`（菜单 ConCommand / 默认绑定登记） |
| `bus/`（根） | `skeeto_proxy.cpp`、`skeeto_client_runtime.*`（调用 `MenuPaintEngine`；设置保存等尚未整块迁出）、`skeeto_ui_reload.*`、`skeeto_proxy_bridge.h`、`skeeto_host.h`、`skeeto_paint_boundary.h`、`skeeto_level_init*`、`skeeto_survivor_glow_bus.h`、`skeeto_hub_menu_externs.h`、根级 `*_bus_externs.h` 窄桥 |

## 有意保留在 `core/` 根

| 文件 | 说明 |
| --- | --- |
| `DOMAIN_LAYOUT.md` | 本索引 |
| `skeeto_version.generated.h` | 构建生成版本头 |

一次性成熟化 wave 提取脚本已迁至 `archive/tools/maturity-wave-scripts/`；日常工具仍留在 `tools/`（如 `skeeto_core_paths.py`、`generate_menu_discovery.py`、`generate_core_sources.py`）。离线工具用 `skeeto_core_paths.locate(basename)` 或 `core_include_path()` 解析物理文件；夹具编译仅 `/I core`。

## `*_bus_externs.h`（P4）

- **仅总线调度**：`bus/`、`skeeto_client_runtime.cpp`、以及与 `bus/commands/*` 配对的 `skcmd_*.cpp` 可 `#include` 对应 `*_bus_externs.h`；各 feature runtime 的 **实现 TU** 可 include **本模块自有** 的 `*_bus_externs.h`（与定义同 TU）。
- **禁止**：其它域业务代码互拉 `*_bus_externs.h`（例如 `ui_main/`、`hud/`、`view/` 跨 include `clientux/..._bus_externs.h` 或 `bus/..._bus_externs.h`）。需要符号时改用 owning 域的公开头，例如 `clientux/system/skeeto_netvars.h`、`ui_main/skeeto_mainui_paint_state.h`、`ui_main/skeeto_mainui_shell_state.h`、`view/skeeto_xhair_runtime_state.h`、`ui_main/skeeto_mainui_services.h`（服务器快照锁）、`ui_main/skeeto_mainui_services.h`（战役归档/服务器快照/对战状态字段）。
- **过渡桥**：仍在 owning 域旁的 `*_bus_externs.h` 可保留为 **一行 `#include` 到公开头** 的窄桥，供总线 include 列表收敛；新功能不得再新增「给总线用的巨型 extern 清单」。