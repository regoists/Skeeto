# Domain layout (Phase G)

Phase G wave 2：`hud/` 已迁入 HUD runtime/paint 与 overlay 壳；`menu/` 在 wave 1 壳层基础上再迁入约 104 组 feature 编号页 TU（仍保留 `ui_*_menu`、`skcmd_menu`、`nativeui_*_menu` 等待后续域）。`stagger_hud` 仍平铺（归属 `clientux/` 波次）。`bus/`、`client_runtime` 本轮未动。

MSBuild 通过 `AdditionalIncludeDirectories` 暴露 `core`、`core/settings`、`core/menu`、`core/hud`，因此 `#include "skeeto_foo.h"` 无需改路径。`build.bat` 仍为 MSVC `cl` + 显式 `ClCompile` 列表。

## 已迁入域目录

| Dir | 内容 |
| --- | --- |
| `settings/` | 全部 `*_settings.cpp/.h`、`skeeto_settings_registry.*`、`skeeto_settings_file_read.*`、`skeeto_settings_file_save.*`、`skeeto_nativeui_settings.h`（共 28 组 feature 设置 + 注册表/文件 IO） |
| `menu/` | 编号菜单壳层（wave 1）+ **wave 2** 绝大部分 `skeeto_*_menu.cpp/.h`（含 HUD/elim/satellite/ammo/voice 等 feature 页；**未迁**：`skeeto_ui_main_menu`、`skeeto_ui_esc_menu`、`skeeto_skcmd_menu`、`skeeto_nativeui_*_menu`、`skeeto_hub_menu_externs.h`） |
| `hud/` | `skeeto_hud.*`；`team/map/satellite*/elim/haz/ammo_map` runtime；`world_notice*`；`mate_alert*`；`voice/clock/netgraph/killstreak/route/director/tank_notice/memory/si_presence/stock/chapstats_score` HUD；`fire_gate/supply_scan/finale_rescue/cache_offload/adren_shove` HUD；`hud_nest_paint`；`overlay_{frame,render,ui,window}` 与各 `*_hud*_externs.h` / `satellite_hud_paint.h` 等（**不含** `stagger_hud`） |

## 仍平铺待迁（按目标域）

| Dir | Current flat owners（摘要；非穷举） |
| --- | --- |
| `bus/` | `skeeto_proxy.cpp`（DllMain 转发入口）、`skeeto_client_runtime.*`、`skeeto_proxy_bridge.h`、`skeeto_engine_helpers.*`、`skeeto_surf_helpers.*`、`skeeto_host.h`、`skeeto_memread.h`；`skeeto_skcmd_*` 命令分派与 `*_bus_externs.h` 窄桥；`skeeto_recv_proxy.h`、`skeeto_client_perf_types.h`；features/runtime 接线仍大量在此 |
| `clientux/` | **已链真 TU**：`skeeto_dsp_lock.*`、`skeeto_idle_flashlight.*`、`skeeto_acid_outline.*`、`skeeto_throw_land.*`、`skeeto_tank_predict.*`、`skeeto_no_corpse.*`、`skeeto_screenfade.*`、`skeeto_script_extras.*`、`skeeto_tongue_cut.*`、`skeeto_hold_to_fire.*`、`skeeto_stagger_hud.*`；`skeeto_clientux_scan*`、`skeeto_listen_local.*` 等扫描/听觉 UX 仍在 bus |
| `killfeed/` | `skeeto_killfeed_types.h`、`skeeto_killfeed_cs2*.{h,inl}`；**已链** `skeeto_killfeed_mod.*`；killfeed 菜单 TU 已入 `menu/` |
| `tab/` | `skeeto_tab_input.*`、`skeeto_tab_board_state.*`、`skeeto_tab_board.*`、`skeeto_tab_avatar.*`、`skeeto_panel_style.*`、`skeeto_panel_draw.*`；`skeeto_tab_chap.h` 等声明头 |
| `view/` | `skeeto_freecam_fpb.*`（clientux 与 view 交界）、`skeeto_tps_aim.*`、`skeeto_viewmodel_{io,profile_codec,runtime}.*` |
| `ui_main/` | `skeeto_mainui_*`（layout、editor、services、home_view、shortcuts、slot_paint 等）、`skeeto_ui_main_menu.*`（仍平铺） |
| `ui_esc/` | `skeeto_escui_*`、`skeeto_ui_esc_menu.*`（仍平铺） |
| `nativeui/` | `skeeto_nativeui_{config,state,runtime,commands}.*`、`skeeto_native_chat.*`、`skeeto_nativeui_game_menu.h` 等 |
| `navigation/` | 实现位于 `skeeto_navigation/`（含 `supply_radar/`、`classic_hud_artwork.cpp` 数据 TU）；`skeeto_navigation.cpp`、`skeeto_navigation_menu.*` 已在 `menu/`（wave 2） |

共享类型头（非域迁出）：`skeeto_trace_types.h`、`skeeto_fcvar_bits.h`、`skeeto_client_perf_types.h`、`skeeto_render_effects.h`、`skeeto_bus_types.h`、`skeeto_bus_constants.h`。

## Phase G 后续波次顺序

1. ~~`hud/`~~ — **wave 2 完成**（runtime/paint；feature 菜单大部入 `menu/`）
2. `clientux/` — 已链 clientux 真 TU + `stagger_hud`
3. `view/` — viewmodel / TPS / freecam 运行体
4. `bus/` — 最后迁 `proxy` + `client_runtime` 与剩余窄桥

`tab/`、`killfeed/`、`ui_main/`、`ui_esc/`、`nativeui/` 可在 clientux/view 之间按依赖穿插小波次。