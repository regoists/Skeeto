# Domain layout target (Phase 4)

Mature-4 骨架完成，域文件未迁。待迁模块仍平铺在 `src/skeeto/core/`。
本地域目录只有 README 占位，域迁移待主要模块的 TU 边界和状态归属稳定后另行处理。

| Dir | Current flat owners |
| --- | --- |
| bus/ | `skeeto_proxy.cpp`（DllMain 转发）、`skeeto_client_runtime.*`、窄桥 `skeeto_proxy_bridge.h`、`skeeto_engine_helpers.h`、`skeeto_surf_helpers.h`、host/runtime/memread |
| menu/ | `skeeto_menu_pages.h`、`skeeto_menu_page_registry.*`；editor：`skeeto_mainui_editor.cpp` + 薄 `.h`、`skeeto_escui_editor.cpp` + 薄 `.h` |
| settings/ | `skeeto_settings_registry.*`；`skeeto_memory_si_settings.cpp`（memory/si_presence 键） |
| clientux/ | **已链真 TU**：`skeeto_dsp_lock.*`、`skeeto_idle_flashlight.*`、`skeeto_acid_outline.*`、`skeeto_throw_land.*`、`skeeto_tank_predict.*`、`skeeto_no_corpse.*`、`skeeto_screenfade.*`、`skeeto_script_extras.*`、`skeeto_tongue_cut.*`、`skeeto_hold_to_fire.*`、`skeeto_stagger_hud.*`、`skeeto_freecam_fpb.*` |
| killfeed/ | `skeeto_killfeed_types.h`；**已链** `skeeto_killfeed_mod.*`；`skeeto_killfeed.cpp` **未入链**（防双定义） |
| tab/ | `skeeto_tab_chap.h`、`skeeto_panel_style.h`；运行体仍在 bus；`skeeto_tab_chap.cpp` **未入链** |
| view/ | freecam/tps；`skeeto_freecam_fpb.*` **已链**；TPS 运行体仍在 bus |
| hud/ | `skeeto_hud.cpp`（含 witch/upgradeammo/bwself settings）；**已链** `skeeto_mate_alert.cpp`、`skeeto_voice_hud.cpp`、`skeeto_tank_notice_hud.cpp`、`skeeto_route_progress_hud.cpp`、`skeeto_director_phase_hud.cpp`、`skeeto_killstreak_hud.cpp`、`skeeto_netgraph_hud.cpp`、`skeeto_clock_hud.cpp` |
| navigation/ | 现有实现位于 `skeeto_navigation/`；`skeeto_navigation/supply_radar/classic_hud_artwork.cpp` 数据 TU 已入 build，头文件仅声明 |

共享类型头（非域迁出）：`skeeto_trace_types.h`、`skeeto_fcvar_bits.h`、`skeeto_client_perf_types.h`、`skeeto_render_effects.h`。

`build.bat` stays MSVC `cl` with explicit sources. Full `git mv` into these dirs waits on bus feature true-TUs and a slim bridge.
