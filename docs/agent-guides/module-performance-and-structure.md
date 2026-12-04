# Module, performance, and code-structure rules

When adding/changing modules, hot paths, checks, fallbacks, or lifecycle, read the shared boundaries first, then locate related sections from the module map. Read concrete budgets and historical verification via links as needed; source and live measurement beat records. Do not split a module first merely because a file is large.

## Performance and stability

- Accept optimizations over the full same-condition target interval, including setup, hit/miss, maintenance, sync, IO, and cleanup; separate first load from warm cache. Diagnostics must be off or their disturbance quantified; moving cost until after map enter does not count as gain. When the difference does not exceed test noise, record it as no detected net gain and withdraw or simplify mechanisms with no gain.
- Paint/FSN/CreateMove/Event/recv scans, Trace, loops, queue consumption, and resource creation have budgets and ceilings. Reuse already-valid data; non-per-frame needs update by event or throttle; do not sacrifice interaction precision. Without evidence, do not add threads, locks, caches, or state machines for tiny gains.
- Source/L4D2 internal interfaces are called only on known-safe game/Paint threads; workers do not call engine, cvar, command, or entity APIs. Event/recv only publish light state / bounded queues and do not Trace, create particles, or do disk IO directly.
- `IN_KeyEvent` does not repeatedly reinstall VMTs and does not call `SaveSettings` / `ClientCmd`; when the original function is invalid, it must not swallow all keys. `HudVguiSearch` obeys budget/depth; fonts/textures and similar are reused by lifecycle—changing release policy first checks engine ownership and cache references.
- Hot paths must not add blocking work such as Steam, disk, MessageBox, or saving settings. Existing features that must use engine commands keep their verified paths; new command calls state throttle, thread, and reset clearly, and do not tear down normal behavior for a literal rule.

## Memory readability checks (VirtualQuery red line)

- `VirtualQuery` can reach about 100–200µs in large continuously committed regions; P0 was once triggered by stacking roughly 430 per-field queries. Hot paths must not use it directly.
- Game memory reads use `core/bus/helpers/skeeto_memread.h` uniformly: entity fields via `EntRead` / `EntReadBlock` / `EntWrite` / `EntLive` / `EntFieldOk`, ordinary pointers via `Probe` / `Copy` / `CopyCStr` / `SpanProbe`. `PtrCommitted`, `EntReadable`, `IsExec`, and `IfaceAlive` are already centralized; this only lowers access-fault risk and does not prove identity, liveness, type, or ABI. Entities are still validated by handle/serial, userid, or existing generation.
- `Executable` still uses forward per-page cached page lookup; `ReadableRange` is only for non-high-frequency paths that truly need whole-span judgment. Cold queries prefer counting `skmem::Query(p, &mbi, (uintptr_t)_ReturnAddress())`. Address-space scan/crash paths that truly cannot go through skmem must register direct queries in `ALLOWED` of `tools/check_memory_probes.py` by file+function with reason and call ceiling—not whole-file exemptions.
- For code changes involving memory access, Hooks, or query registration, run `python tools/check_memory_probes.py`. Diagnostic `skeeto_memprobe` shows page-query counts, protected-read faults, and top call sites; RVAs are matched against the same-origin MAP. Readable prechecks cannot replace use-site protection and cannot eliminate invalidation between check and use.

## Basis, cost, and bounds for defensive checks

For added/changed checks, verify four things; no separate proof file is required:

1. **Failure scenario:** Which reachable boundary, external input, or supported contract does it correspond to? An incident need not have happened first, but "might be useful later" alone is not enough.
2. **Who already guarantees it:** Within the same object and same valid lifetime, has an upper layer already guaranteed it? After cross-callback, async, or generation change, re-judge—do not mechanically check only once.
3. **Frequency × cost:** Does it include syscalls, allocation, locks, formatting, or state growth? Simple compares are usually cheap; SEH normal-read and fault costs differ—use counters/profiler for magnitude.
4. **Behavior after failure:** Does it stop safely so callers can recognize failure? Do not return fake defaults/fake success, and do not treat user-off or explicit empty config as errors.

- Keep necessary boundaries: Hook/vtable/interface acquisition and slots, index/handle-to-entity and generation, ini/file/ConVar string/network input, cross-thread, objects after map change/disconnect/unload, and memory modified by third parties.
- Delete layer/field probes proven redundant; cheap extra cold-path checks may be noted, but do not delete protection recklessly for neatness. When failure paths truly need observation, reuse existing state or fault counters; ordinary null checks, no-target, off state, and side-effect-free pure functions do not require new counters/logs.
- When a symptom comes from old design, state root cause, change scope, and normal behavior, then fix at the root within authorization; out-of-scope refactors need separate confirmation. For performance issues, locate with counters/profiler first, then decide delete, move, cache, or keep—do not stack state by feel.

## Game small-update hardening and feature-equivalence verification

- Write clearly "entry → failure condition → dangerous call/write → impact". Without a required dependency, do not publish ready or start consumers; missing optional dependencies do not expand into whole-module disable; write-permission failure must not fall back to bare writes.
- First fix the normal path: parameters/returns, field strings, call order, native upstream, coexistence chain, permissions, settings and save timing. Prefer changing only clear failure branches; when helper return semantics change, check all callers. Evaluate existing doubts item by item; do not rewrite normal bindings or globally lock based on speculated future ABI.
- Against the clear pre-fix content, choose source, extracted production-function differential fixtures, binary, or same-condition live evidence by risk; check integers/decimals, boundaries, already-saved-on state, and evidenced coexistence paths. Compare state and side effects; do not only write asserts shaped like the new implementation, and do not count an entire dirty workspace diff as this change.
- Inject this change's matching missing-interface, write-denied, and similar conditions; check no wrong call/write, no fake ready/fake success, and effective cleanup. For multi-step writes, separately check partial results after later failure and page-permission restore; without rollback, do not call it an atomic transaction.
- Binding and admission live on init/enable/existing lifecycle edges; do not add per-frame hashes, page queries, scans, unknown-slot trial calls, or baseless version whitelists. Runtime that cannot keep user settings and intent must not pass tests by resetting config, and must not early-return around still-valid cleanup.
- Update the current conclusions of the original review report; separately list reproduced/fixed items, intentionally retained regression risks, and live gaps. Source equivalence, offline tests, build, game feature/quit, and performance data are stated separately; do not claim safety against arbitrary future updates.

## P0 retrospective: general lessons

- Shared helpers must be read for implementation to spot hidden syscalls, locks, allocation, and IO; judge call volume and per-call cost. When runtime attribution is truly needed, reuse diagnostics—do not force instrumentation on every helper.
- Cost may grow with memory region, entity count, chapter count, session length, and resource accumulation. Caches/queues/lists/handles/maps/threads state ceilings and cleanup edges; related performance acceptance covers continuous map changes, long sessions, or max state—not only just-after-launch.
- Mitigations such as turning HUD off or resetting display may only change call volume or memory layout; "cold path / default off / rarely triggered" needs matching counters or runtime evidence. Without evidence, record as a clue, not as root cause fixed; default-off also does not prove cheap when on.
- For hard-to-reproduce issues, first make the next reproduction attributable: bounded counters, rate-limited logs, or existing profiler; diagnostics themselves count toward cost. New infrastructure checks actual callers and valid offline tests; effectiveness conclusions that involve game behavior need matching runtime evidence.
- Check hidden cost by change: game-thread locks/waits, exception-retry storms, per-frame allocation/resource creation, state that only grows, disk and logs, unbounded scans, and unexpected DLLs. Paint must not block waiting for workers; try-lock failure must not busy-retry. Time/deadline covering high bits and wrap: see `tools/test_memread.cpp`.
- When hot paths, shared layers, or resident resources are involved, delivery briefly states thread, frequency/workload, growth ceiling, and cleanup; report measured cost/gain only with measurement, otherwise state evidence bounds—do not invent nanosecond numbers.

## Exit and module unload

- Distinguish owned threads/handles, game Hook slots, and engine/entity objects. `g_run`, DLL still mapped, and non-null pointers do not prove the target module is valid.
- On disable/map change/disconnect, at existing game/Paint safe points restore still-valid owned changes and clear state; do not delete runtime cleanup while fixing exit. Process termination leaves address-space reclaim to the system; do not risk late writes into game modules.
- After a worker exits because the module disappeared, a window was destroyed, or an interface invalidated, only handle resources still owned; atomic pointer writes likewise require the target to be valid and ownership to hold. A core pinned until process end does not add logic for a nonexistent hot-unload; if hot-unload is truly required, first stop callbacks, restore Hooks, and finish concurrent teardown.
- The `DLL_PROCESS_DETACH` terminate branch does not wait for threads, walk entities, call Source, or write modules back; `lpReserved==nullptr` also does not guarantee other modules are valid. Do not mask timing issues with per-frame module probes, whole-block prechecks, global exception swallowing, or closing L4N dialogs.
- Waits on owned UI/input threads must be wakeable by exit and must not depend on later Paint; window/Hook/drawing resources are released by their owning thread. Timeout does not mean the thread has ended; do not destroy shared GDI+ early. Synthetic keys record ownership only after actual successful send, and handle exit races during send.
- When Hooks/workers/exit cleanup are involved, under current live authorization accept normal quit from main menu, in-map, and after disconnect-back-to-menu, plus related enable/disable/map-change and Hook not-fired/mounted/restored states; use the actual Necola/L4N coexistence environment. Force-kill, green build, and no dialog do not replace exit evidence; when forbidden or unable to live-test, list gaps and do not start the game on your own.
- Historical basis: `docs/troubleshooting/投掷提示、红点局与团灭计数_2026-10-15.md`; the 2.1.0 core once late-restored RecvProp after client unload and caused access faults; later addresses must be rematched to the actual DLL.

## Module isolation and new-feature wiring

- New player-facing active features complete the applicable items: switch and missing-key default, config read/write, menu/command entry, demand gating, enable/disable and map-change/disconnect/exit cleanup; paint and input stay in sync. Shared wiring is usually in proxy; state stays in the owning module. Do not force every item to add `g_opt*`, a menu, or INI. Internal helpers, SDK capabilities, and fixes to existing features wire by actual consumers.
- The master feature defaults off; internal parameters may have reasonable defaults, applied only for missing keys, while keeping existing user config. In a stable off state there is no dedicated picture/sound/engine impact, scan, Trace, load, or state update; edges allow necessary bounded restore/save/cancel; shared work is kept for other consumers' needs.
- Reuse existing `Wanted()` and clean by source; must not mis-clear shared caches, leave replayable stale tasks, or put one-shot cleanup into every frame. Elim still reads `g_optElim` and does not invent another aggregate.
- Driver-style modules that truly must run before the early return in `kPaintInGamePanels` may follow `ListenPump`/`XhairTick`/`SpotlightVisionNeedsTick`: a few O(1) gates, state edge cleanup; periodic reads are throttled, bounded, and self-terminating, with reasons at call sites.
- Fallback is judged by feature contract: user off, explicit empty config, missing resource, and execution failure are handled separately and do not cross the user's explicit channel or source choice. Behaviors with real purpose such as same-package inheritance or send-path degradation must be confirmed along the call chain and kept.

## Hot paths and module map

This table is the single maintained place for file responsibilities and search entry points. First look up source by file/prefix and the search-entry symbols in the third column. Keep this table in sync when adding/moving/merging modules; README and handoff keep only navigation. Locations such as `core/` below are relative to `src/skeeto/`. 目录真源 `core/DOMAIN_LAYOUT.md`；ClCompile 由 `tools/generate_core_sources.py` 登记；本表管职责/符号入口，不复刻全文件清单。

| Responsibility | Source location (relative to `src/skeeto/`) | Search entry / on-demand record |
| --- | --- | --- |
| Numbered menu search | `core/menu/shell/skeeto_menu_discovery.h` (bounded match), `core/menu/shell/skeeto_menu_discovery_host.h` (navigation, text request, and current-page paint), `core/menu/shell/skeeto_menu_discovery_descriptions.h` (purpose metadata when existing description is missing), `core/menu/shell/skeeto_menu_catalog.generated.inc` (compile catalog); generator entry `tools/generate_menu_discovery.py` | `MenuDiscovery*`; compute on confirmed query; Paint only draws current-page cache; return context reuses `MenuReturnFrame` |
| Viewmodel profile codec | `core/view/skeeto_viewmodel_profile_codec.cpp/.h` 负责视角模型配置文档的解析、校验和序列化。姿态与模型标识定义在 `skeeto_skviewmodel.h` | `skviewmodel::Parse` / `skviewmodel::Format` |
| Viewmodel profile IO | `core/view/skeeto_viewmodel_io.cpp/.h` 管理配置路径、后台文件访问和快照交接，宿主更新编辑状态 | `ViewModelIoQueueSave` / `ViewModelIoTakeResult` |
| Viewmodel settings | `core/settings/skeeto_viewmodel_settings.cpp/.h` 管理全局开关、镜像模式及步长读写和菜单调节 | `ViewModelLoadSetting` / `ViewModelSettings::AdjustStep` |
| ClientUx sound / silent-SI / wmodel / hide-back / flashlight-q / boss-hit settings | `core/settings/skeeto_clientux_settings.cpp/.h`（`client_ux` 已登记；运行时与菜单仍留 `client_runtime`） | `ClientUxSettingsClampVolumes` / `SkeetoSettingsLoadDispatch` |
| Viewmodel runtime (hooks, store, mirror/scale pumps, menu adjust) | `core/view/skeeto_viewmodel_runtime.cpp/.h`；菜单页绘制由 `core/menu/shell/skeeto_menu_paint_engine.cpp` 实例化，输入在 `skeeto_menu_input_runtime.cpp` | `ViewModelGamePump` / `ViewModelMenuKey` / `ViewModelMirror*` |
| VPK map-pack and file-filter experiments | `core/shared/skeeto_vpk_experiments.h`; host wiring in `core/shared/skeeto_fast_load.h`, `core/bus/skeeto_client_runtime.cpp` | `skvpkexp::Controller` |
| Load-time texture warmup experiment | `core/shared/skeeto_texture_warmup.h`; `TextureWarmup` wrapper in `core/shared/skeeto_fast_load.h`; menu in `core/bus/skeeto_client_runtime.cpp` | `fast_load_less_texture_warmup` |
| Dispatch, Hook, menu, settings, ConVar, event routing, input, crosshair, Listen, and remaining ClientUx | `core/bus/skeeto_client_runtime.cpp`（薄入口 `core/bus/skeeto_proxy.cpp` → `ClientRuntimeDllMain`；保留 Hook/Paint 调度，并调用 `MenuPaintEngine`）；窄桥 `core/bus/skeeto_proxy_bridge.h`；引擎/绘制契约 `core/bus/helpers/skeeto_engine_helpers.h`、`core/bus/helpers/skeeto_surf_helpers.h`。菜单命令登记 `core/bus/commands/skeeto_skcmd_register.cpp`；菜单输入与窗口 tick `core/menu/shell/skeeto_menu_input_runtime.cpp`；菜单面板测量与绘制 `core/menu/shell/skeeto_menu_paint_engine.cpp`（页面体仍在各 `menu/pages` 头；搜索页模板在 `skeeto_menu_discovery_host.h`）；搜索运行时 `core/menu/shell/skeeto_menu_discovery_runtime.cpp`；界面重载 `core/bus/skeeto_ui_reload.cpp`；计分板击杀/死亡/绘制胶水 `core/tab/skeeto_tab_board.cpp` | `Hooked_EnginePaint` |
| Overlay UI thread | `core/hud/ammo/skeeto_overlay_ui.cpp/.h` 管理准星与独立窗口 HUD 的共用线程、消息与退出。启动和回收串行处理，消息发送使用原子发布的线程 ID，宿主应用显示决策 | `OverlayUiStart` / `OverlayUiPostHudSync` / `OverlayUiShutdown` |
| Overlay HUD frame publication | `core/hud/ammo/skeeto_overlay_frame.cpp/.h` 负责 Paint 帧组装、同步通知节流及 UI 线程的快照读写边界 | `HudLayerBeginFrame` / `HudLayerPublishFrame` / `HudLayerReadFrame` |
| Overlay HUD bitmap renderer | `core/hud/ammo/skeeto_overlay_render.cpp/.h` 根据快照绘制弹药弧、换弹环和开火提示，并管理 UI 线程字体缓存与渲染差异 | `HudLayerRender` / `HudLayerCalcBounds` |
| Overlay HUD window presentation | `core/hud/ammo/skeeto_overlay_window.cpp/.h` 管理共享 GDI+ 会话、独立 HUD 窗口、位图提交和失败重试，由现有 UI 线程创建和释放 | `XhairGdiplusInit` / `HudLayerPresent` / `HudLayerDestroyPresentation` |
| Crosshair native window | `core/view/skeeto_xhair_window.cpp/.h` 管理准星 HWND、转发消息和提交画面；显示策略与引擎恢复由 `client_runtime` 调度 | `XhairEnsureWindow` / `XhairWindowPresent` / `XhairWindowFinish` |
| Native crosshair Cvar state | `core/view/skeeto_xhair_engine.cpp/.h` 管理原生准星设置的快照、覆盖和恢复。宿主保留 Paint 线程与引擎就绪检查 | `XhairEngineSync` / `XhairEngineInvalidate` |
| Crosshair settings and styles | `core/view/skeeto_xhair_style.cpp/.h` 持有准星配置、材质调参和样式表，实现读写、校验与 GDI 绘制 | `XhairLoadSetting` / `XhairSaveStyleSettings` / `XhairDrawAll` |
| Static crosshair on Surface | `core/view/skeeto_xhair_surface.cpp/.h` 持有纹理烘焙缓存和几何回退，由 Paint 调用 | `XhairSurfacePaint` / `XhairSurfaceInvalidate` |
| Throwable trajectory and landing preview | `core/clientux/system/skeeto_throw_land.cpp/.h` + `core/clientux/system/skeeto_throw_land_externs.h` | `ClientUxPaintThrowLand` / `ThrowLand*` |
| Damage-event classification strategy | `core/clientux/combat/skeeto_damage_events.h` | `skeeto_damage::*` |
| Third-person aim correction (Skeetoscript) | `core/view/skeeto_tps_aim.cpp/.h` + `core/view/skeeto_tps_aim_externs.h`、`core/view/skeeto_tps_aim_aac.h` | `TpsAim*` / `SurfDrawTpsAimCenter` |
| Free camera (Combat / Visual) | `core/view/skeeto_freecam_fpb.cpp/.h`（**已链**）、`core/view/skeeto_freecam.h`；菜单留 `client_runtime` | `FreeCam*` |
| First-person body / Lux Advanced (SkeetoScript) | `core/view/skeeto_freecam_fpb.cpp/.h`（**已链**）、`core/view/skeeto_fpb.h`、`core/view/skeeto_fpb_dynamic.h`、`core/view/skeeto_fpb_viewcompat.h`、`core/shared/skeeto_local_draw_gate.h` (DrawModel gate + Studio[25]; dynamic anchor; viewcompat latch; FreeCam world-anchored body; per-MOD profiles; never TerrorPlayer Build / 0x6c0) | `Fpb*` |
| Hold-to-fire for semi-autos (Skeetoscript) | `core/clientux/system/skeeto_hold_to_fire.cpp/.h` + `core/clientux/system/skeeto_hold_to_fire_externs.h` | `ClientUxHoldSemiPump` / `HoldSemi*` |
| SI stagger / shove-window world HUD | `core/clientux/combat/skeeto_stagger_hud.cpp/.h` + `core/clientux/combat/skeeto_stagger_hud_externs.h`（菜单留 `client_runtime`；`StaggerHudResolveActivityFn` 共享解析仍在总线） | `StaggerHud*` |
| DSP lock (hearing) | `core/clientux/system/skeeto_dsp_lock.cpp/.h`、`core/bus/skeeto_proxy_bridge.h` | `DspLock*` |
| Idle flashlight / person / weapon restore | `core/clientux/system/skeeto_idle_flashlight.cpp/.h` + `core/shared/skeeto_idle_externs.h` | `Idle*` / `IdlePersonRestore*` |
| Spitter acid outline | `core/clientux/scan/skeeto_acid_outline.cpp/.h` + `core/shared/skeeto_acid_externs.h` | `Acid*` / `ClientUxPaintAcid` |
| Tank behavior predict (world HUD) | `core/clientux/system/skeeto_tank_predict.cpp/.h` + `core/clientux/system/skeeto_tank_predict_externs.h` | `TankPredict*` |
| No-corpse / dissolve / force-cvar / director / viewroll / perf pump | `core/clientux/system/skeeto_no_corpse.cpp/.h` + `core/clientux/system/skeeto_no_corpse_externs.h`（菜单 `MenuAdjustLocalDebugFootsteps` 留在 `client_runtime`） | `ClientUxNoCorpse*` / `ClientUxApplyForceCvars` / `ClientUxApplyViewRoll` |
| Screen fade / HP tip / delayed SFX / low ammo | `core/clientux/system/skeeto_screenfade.cpp/.h` + `core/clientux/system/skeeto_screenfade_externs.h` | `ScreenFade*` |
| Tongue-cut trainer HUD | `core/clientux/system/skeeto_tongue_cut.cpp/.h` + `core/clientux/system/skeeto_tongue_cut_externs.h`（菜单 `MenuAdjustTongueCut` 留在 `client_runtime`） | `TongueCutHud*` / `ClampTongueCutHud` |
| Stock HUD panel hide / IPanel | `core/bus/skeeto_client_runtime.cpp`（运行体）、`core/platform/skeeto_vgui_panel.h`（面板接口） | `HudHide*` / `HudVgui*` |
| KillFeed shared types | `core/killfeed/skeeto_killfeed_types.h` | `KillFeedVicKind` / `KillFeedDrawGlass` |
| Kill feed HUD | `core/killfeed/skeeto_killfeed_mod.cpp/.h` + `core/killfeed/skeeto_killfeed_mod_externs.h`（菜单留 `client_runtime`） | `KillFeed*` |
| Mate alert HUD | `core/hud/team/skeeto_mate_alert.cpp/.h` + `core/hud/team/skeeto_mate_alert_externs.h`（菜单留 `client_runtime`；`MatePlace`/`g_matePlace`/`g_optMate*` 在模块） | `MateAlert*` / `ClampMateAlert` |
| Voice speaking HUD | `core/hud/satellite/skeeto_voice_hud.cpp/.h` + `core/hud/satellite/skeeto_voice_hud_externs.h`（设置归模块，菜单留 `client_runtime`） | `VoiceHud*` / `ClampVoiceHud` |
| Memory / SI presence HUD | `core/settings/skeeto_memory_si_settings.cpp/.h` 持有设置（`memory_hud`/`si_presence_hud` 均已登记加载），`core/hud/satellite/skeeto_memory_hud.cpp/.h` 持有内存 HUD 采样、worker、绘制与 datacache 泵；`core/hud/satellite/skeeto_si_presence_hud.cpp/.h` 持有 SI 采样、失效与绘制。编号菜单留在 `client_runtime`；SI 通过 `core/platform/skeeto_player_resource.cpp/.h` 复用独立的 PlayerResource 读取 | `MemoryHud*` / `SiPresenceHud*` |
| Tank / horde spawn notice | `core/hud/world/skeeto_tank_notice_hud.cpp/.h`（持有闪现状态、字体和全部 `tanknoticehud_*` 设置加载，菜单走模块接口） | `TankSpawnNoticePaint` / `HordeNoticeTrigger` |
| Campaign route progress HUD | `core/hud/world/skeeto_route_progress_hud.cpp/.h` + `core/hud/world/skeeto_route_progress_hud_externs.h`（菜单留 `client_runtime`） | `RouteProgressHudPaint` |
| Director phase HUD | `core/hud/world/skeeto_director_phase_hud.cpp/.h` + `core/hud/world/skeeto_director_phase_hud_externs.h`（菜单留 `client_runtime`） | `DirectorPhaseHud*` / `DirectorTempoRead` |
| Kill streak HUD | `core/hud/satellite/skeeto_killstreak_hud.cpp/.h` + `core/hud/satellite/skeeto_killstreak_hud_externs.h`（菜单留 `client_runtime`；运行时状态与连杀音效枚举在模块） | `KillStreakHud*` / `KillStreakSound*` |
| 网络状态 HUD | `core/hud/satellite/skeeto_netgraph_hud.cpp/.h` + `core/hud/satellite/skeeto_netgraph_hud_externs.h`（独立编译，设置已登记；原生快照/LoadEnd 已归模块（`NetGraphSettingsLoadEnd` / `NetGraphHudApplyVanilla`），菜单可仍留 bus） | `NetGraphHudPaint` / `NetGraphHudClearSample` |
| 世界时钟 HUD | `core/hud/satellite/skeeto_clock_hud.cpp/.h` + `core/hud/satellite/skeeto_clock_hud_externs.h`（独立编译，设置已登记，菜单留 `client_runtime`） | `ClockPaintHud` |
| Module settings registry | `core/settings/skeeto_settings_registry.*` | `SkeetoSettings*` |
| Supply radar classic artwork data | `core/navigation/skeeto_navigation/supply_radar/classic_hud_artwork.cpp` | `classic_hud_artwork::*` |
| Anti-crash patch integration | `core/bus/skeeto_client_runtime.cpp` | `CrashGuard*` |
| Cache offload and reclaim | `core/platform/skeeto_cache_offload.cpp/.h`, `core/shared/skeeto_cache_protocol.h`, `cache_host/skeeto_cache_host.cpp` | `skeeto_cache::StartWorker / Pump / RequestReclaim / StopWorker` |
| Teammate and world HUD | `core/hud/satellite/skeeto_hud.cpp`, `core/hud/satellite/skeeto_hud.h` | `TeamHud*` |
| Elimination-stat persistence | `core/platform/skeeto_elim_persist.cpp`, `core/platform/skeeto_elim_persist.h` | `ElimPersist*` |
| Elim / speed / timer HUD settings | `core/settings/skeeto_elim_hud_settings.cpp/.h`（`elim_speed_timer_hud` 已登记；Paint/菜单留 `client_runtime`） | `ElimHudSettings*` / `ClampElimHud` |
| Navigation, minimap, routes, chapter distance estimate, and supplies | `core/navigation/skeeto_navigation.cpp`, `core/navigation/skeeto_navigation.h`, `core/navigation/skeeto_navigation/` | `skeeto_nav::Pump` |
| Laser-round notice | `core/clientux/system/skeeto_laser_round.cpp/.h` 持有设置、Recv 回调、限量扫描和绘制，总线保留初始化与线程调度 | `LaserRound*` |
| Teammate throwable notice | `core/clientux/combat/skeeto_throw_notice.cpp/.h` | `ThrowNoticeRecv/ThrowNoticeHudPump/ThrowNoticeConfigure` |
| 加载计时与原生聊天 | `core/platform/skeeto_load_chat.cpp/.h` 持有计时状态及输出重试，`core/platform/skeeto_native_chat.cpp/.h` 为计时与聊天外观提供共用的原生聊天入口校验 | `LoadChatTimePump` / `NativeHudChatFinder` |
| 快速加载设置 | `core/settings/skeeto_fast_load_settings.cpp/.h` 持有默认值、INI 解析和保存，编号菜单与 Paint 控制器共用设置实例 | `FastLoadLoadSetting` / `FastLoadSaveSettings` |
| Load optimization (experimental) | `core/shared/skeeto_fast_load.h`, `core/shared/skeeto_staticprop_groups.h`; menu/commands in `core/bus/skeeto_client_runtime.cpp` | `skload::Configure/SetLoading/SplitPath/NextCandidate/Observe/Detach` |
| Supply radar | `core/navigation/skeeto_navigation/supply_radar/`, `core/navigation/skeeto_navigation.cpp/.h` | `supplyradar::*` |
| 主菜单按钮绘制 | `core/ui_main/skeeto_mainui_slot_paint.cpp/.h` 负责按钮文字、背景、附件状态和滑块绘制调度，总线提供字体、焦点与显示状态 | `MainUiPaintSlot` |
| 主菜单布局规则 | `core/ui_main/skeeto_mainui_layout_model.cpp` / `core/ui_main/skeeto_mainui_layout_types.h` 持有首页和编辑器共用的默认布局、尺寸约束与动作参数校验 | `MainUiLayoutDefault` / `MainUiLayoutClamp` / `MainUiLayoutParamValid` |
| Main-menu background engine and music playback | `core/platform/skeeto_background.cpp/.h` | `SkeetoSafeMusicResourcePump` / `SkeetoLastMusicLifecyclePump` |
| 安全屋音乐 | `core/platform/skeeto_safe_music.cpp/.h` 持有设置、章节触发和目录预览。总线传入连接与音效 Hook 状态，播放后端位于 `core/platform/skeeto_background.cpp` | `SafeMusicPaintPump` / `SafeMusicReplaceStockSample` |
| 残局音乐 | `core/platform/skeeto_last_music.cpp/.h` 持有设置、回合状态、限量玩家采样和提示 HUD，复用现有音频后端 | `LastMusicOnEvent` / `LastMusicPaintPump` |
| Skeeto plugin platform (optional) | `core/platform/skeeto_plugins.cpp/.h` (load/ABI/bounded snapshot), `core/menu/pages/skeeto_plugins_menu.h` (independent menu adapter), `plugin_sdk/` (public C headers and HelloMenu sample); proxy wiring only | `skplugins::*` |
| Native chat box and console style | `core/nativeui/skeeto_nativeui_config.h` (pure config/bounds), `core/settings/skeeto_nativeui_settings.h` (settings snapshot), `core/nativeui/skeeto_nativeui_state.cpp`（配置与状态定义，独立编译）, `core/nativeui/skeeto_nativeui_runtime.cpp`（独立编译，持有原生控件绑定、字体缓存与恢复快照）, `core/nativeui/skeeto_nativeui_menu.h` (shared menu order), `core/nativeui/skeeto_nativeui_commands.h` (precise settings commands), `core/bus/skeeto_client_runtime.cpp`（运行接线） | `NativeUi*` |
| Custom in-game ESC menu UI (multi-level flyout; live acceptance pending) | `core/bus/skeeto_client_runtime.cpp` (settings file / Paint and worker dispatch / ConVar pins), `core/ui_esc/skeeto_escui_layout.h` (128 elements / parent tree / format), `core/ui_esc/skeeto_escui_io.h` (bounded I/O), `core/ui_esc/skeeto_escui_editor.cpp/.h`（独立编译，持有绘制、输入、草稿、原生面板恢复和布局文件任务）, `core/ui_esc/skeeto_escui_geometry.h` (pure layout multi-select / align / snap), `core/ui_esc/skeeto_escui_native.h` (home paint and hit takeover / native active window / native vote), `core/ui_esc/skeeto_escui_extras.h` (read-only info widgets / preset interaction), `core/ui_esc/skeeto_escui_presets.h` (8-slot ConVar value docs / worker storage), `core/menu/shell/skeeto_menu_params.h` (pure slider param rules shared with main menu) | `EscUi*` |
| Custom main-menu UI experimental build | `core/bus/skeeto_client_runtime.cpp` (Paint / native wiring), `core/ui_main/skeeto_mainui_layout.cpp/.h`（持有已应用布局、方案编解码和导入暂存）, `core/ui_main/skeeto_mainui_home_view.cpp/.h`（独立编译，调度首页绘制、命中登记及动作分发），`core/ui_main/skeeto_mainui_sliders.cpp/.h`（独立编译，持有滑块缓存、拖动预览、提交及绘制），`core/ui_main/skeeto_mainui_editor.cpp/.h`（独立编译，持有草稿、编辑输入和绘制） | `MainUi*` |
| Custom home services and main-menu schemes | `core/ui_main/skeeto_mainui_hub.h` (Paint pages and scheme apply), `core/ui_main/skeeto_mainui_config.h` (independent main-menu config capture / validate / save gating), `core/ui_main/skeeto_mainui_services.cpp/.h` (fixed snapshots/tasks, Win32 files and Shell, UDP), `core/ui_main/skeeto_mainui_battle_days.h` (fixed 7 calendar-day totals, atomically saved with history.bin and details), `core/ui_main/skeeto_mainui_report.h` (browser battle report generated on worker only when explicitly viewed; at most 10 detail reports; trends accumulate independently by day; Steam career stats are read once on the click action's Paint thread via CareerArchiveRefresh and copied into the task—worker does not call Steam) | `MainUiHub*` |
| Spotlight night vision | `core/clientux/system/skeeto_spotlight.cpp`, `core/clientux/system/skeeto_spotlight.h` | `SpotlightVision*` |
| Independent overlay HUD | `core/bus/skeeto_client_runtime.cpp`, `core/hud/satellite/skeeto_hud.cpp` | `HudOverlay*` |
| Menu / HUD shared style | `core/tab/skeeto_panel_style.cpp` / `core/tab/skeeto_panel_draw.cpp/.h` | `PanelStyle*` |
| TAB input and display state | `core/tab/skeeto_tab_input.cpp/.h` 管理两组绑定和原生计分板切换。 `core/tab/skeeto_tab_board_state.cpp/.h` 持有显示配置和击杀账本。 `core/tab/skeeto_tab_board.cpp/.h` 持有 TAB 行采集和绘制缓存，总线调度菜单预览和绘制阶段 | `SkCmd_TabDown` / `TabBoardTick` / `TabBoardShowing` |
| VGUI panel access | `core/platform/skeeto_vgui_panel.cpp/.h` 持有面板调用、方法缓存、身份读取和停放恢复 | `HudVguiMethod` / `HudVguiPanelIdentity` |
| 原生 HUD 隐藏 | `core/hud/satellite/skeeto_stock_hud.cpp/.h` 持有开关配置、面板搜索预算、停放集合和故障恢复。总线从 Paint、编号菜单和地图生命周期调用 | `HudHideTick` / `HudHideToggle` / `HudHideInvalidate` |
| TAB / chapter Steam avatars | `core/tab/skeeto_tab_avatar.cpp/.h` 持有共享轮询、缓存和上传，Paint 提供候选账号 | `TabAvatarPrefetch` / `TabAvatarUploadTick` |
| Capture HUD settings | `core/settings/skeeto_cap_hud_settings.cpp/.h` 管理被控 HUD 的默认值、配置、位置和字号回退。字体缓存由 `skeeto_hud.cpp` 持有 | `CapHudLoadSetting` / `CapHudFinishSettings` |
| Overlay HUD settings | `core/settings/skeeto_overlay_hud_settings.cpp/.h` 统一持有弹药弧、换弹环和开火提示的设置、启用条件、范围及旧锚点迁移 | `OverlayHudSettings::AnyEnabled` / `OverlayHudLoadSetting` / `OverlayHudSaveSettings` |
| Settings file reader | `core/settings/skeeto_settings_file_read.cpp/.h` 管理输入流、原有的固定长度读取及重复键检测，宿主决定解析顺序 | `SettingsFileRead` |
| Settings file transaction | `core/settings/skeeto_settings_file_save.cpp/.h` 负责保留备注、临时文件生命周期和原子替换，序列化由宿主及各设置模块调用 | `SettingsFileSave` |
| Source binding keys | `core/platform/skeeto_source_keys.cpp/.h` 提供键名到 Win32 虚拟键的转换和改绑用的规范键名 | `SourceBindingVirtualKey` / `SourceBindingKeyName` |
| Main menu shortcuts | `core/ui_main/skeeto_mainui_shortcuts.cpp/.h` 持有固定键、引擎绑定缓存和改绑捕获。主菜单宿主继续发出切换请求 | `MainUiRefreshBindings` / `MainUiCaptureInput` |
| Chapter statistics records and scoring | `core/chapstats/skeeto_chapstats_model.cpp/.h` 持有固定容量的实时记录与结算快照，管理冻结请求、快照标识与过期，计算合并与分值；宿主负责身份采集和原生面板释放 | `ChapStatsFindLiveRecord` / `ChapStatsFreezeRecords` / `ChapStatsComputeScore` |
| Chapter statistics settings | `core/settings/skeeto_chapstats_settings.cpp/.h` 持有默认值、选项、INI 解析和序列化，复用面板样式解析 | `ChapStatsResetSettings` / `ChapStatsLoadSetting` / `ChapStatsSaveSettings` |
| Chapter statistics score configuration | `core/chapstats/skeeto_chapstats_score_config.cpp/.h` 持有计分权重及独立 INI 文件，负责默认值、读写与重载 | `ChapStatsScoreLoad` / `ChapStatsScoreWeights` |
| Chapter statistics event dispatch | `core/chapstats/skeeto_chapstats_events.cpp/.h` 负责事件分发及计数，按原游戏线程路径调用身份、检查点和快照接口 | `ChapStatsOnEvent` / `ChapStatsBumpDamage` |
| Chapter statistics event state | `core/chapstats/skeeto_chapstats_event_state.cpp/.h` 持有事件去重、普通感染者计数纠正及计分提示队列 | `ChapStatsTankAlreadyCounted` / `ChapStatsRevertCommonKill` / `ChapStatsAppendScoreToast` |
| Chapter statistics display state | `core/chapstats/skeeto_chapstats_display.cpp/.h` 持有按键显示、名单刷新节流与手动分页；总线保留引擎门控与刷新调用 | `ChapStatsBeginHold` / `ChapStatsDisplayReset` / `ChapStatsResolvePage` |
| Chapter statistics score HUD | `core/hud/satellite/skeeto_chapstats_score_hud.cpp/.h` 管理计分提示字体、绘制及位置调整，复用 Surface 代际与总线的延迟保存 | `ChapStatsScoreHudPaint` / `ChapStatsScoreHudNudgeScreen` |
| Chapter statistics panel assets | `core/chapstats/skeeto_chapstats_panel_assets.cpp/.h` 持有结算字体与备用头像缓存，沿用 Paint 预热和加载期间只读复用 | `ChapStatsWarmAfterFreeze` / `ChapStatsAvatarOrFace` |
| Chapter statistics lifecycle | `core/chapstats/skeeto_chapstats_lifecycle.cpp/.h` 调度冻结、快照过期、切换与原生面板恢复。运行时保留共享队列和战报入口 | `ChapStatsTick` / `ChapStatsTransitionPaint` |
| Chapter statistics roster and checkpoints | `core/chapstats/skeeto_chapstats_roster.cpp/.h` 负责身份校验、名单刷新及 TAB 共用的检查点采样，保留原游戏线程与采样频率 | `ChapStatsRefreshPlayers` / `ChapStatsCkptPaintPump` |
| Chapter statistics Paint entry | `core/chapstats/skeeto_chapstats_paint.cpp/.h` 负责手动查看、预览与结算的绘制门控及章节标题，调用章节名单采集接口 | `ChapStatsPaint` / `ChapStatsLiveWanted` / `ChapStatsQuietWanted` |
| Custom chapter stats panel | `core/chapstats/skeeto_chapstats_panel.cpp/.h` 负责页签、行过滤、排序和五种布局绘制，由章节绘制入口提供布局参数与资源接口 | `ChapStatsPageCount` / `ChapStatsDrawPanel` |
| Native chapter transition panel | `core/chapstats/skeeto_chapstats_native.cpp/.h` 管理原生结算主体的查找、停放、身份校验与恢复；总线提供快照状态并沿用原 Paint 调用位置 | `ChapStatsNativeTick` / `ChapStatsNativeInSettlePhase` / `ChapStatsNatRelease` |
| Career archive, workshop entry | `core/platform/skeeto_career.*`, `core/platform/skeeto_workshop.*` | `CareerArchive*` |
| Memory reads and readability checks | `core/bus/helpers/skeeto_memread.h` (`skmem::`, header-only) | `tools/check_memory_probes.py` |
| Shared declarations and light infrastructure | `core/bus/skeeto_host.h`, `core/shared/skeeto_runtime.h`, `core/shared/skeeto_filesystem.h`, `core/shared/skeeto_ui_text.h`, `core/shared/skeeto_ui_en.inc` | `UiText` |
| Steam load entry and coexistence | `src/skeeto/bootstrap/wininet_proxy.cpp`, `core/shared/skeeto_bootstrap_{abi,runtime,common,pe}.h` | `skeeto.dll` |
| Install and transactional maintenance | `tools/bootstrap/lifecycle/`, `tools/package_bootstrap_migration.py` | `skeeto_lifecycle.ps1` |
| Build and sync | `src/skeeto/build.bat`, `src/skeeto/Skeeto.Native.proj` | `runtime/dll` |
| Hit feedback and workshop asset catalog | `core/bus/skeeto_client_runtime.cpp`, `core/platform/skeeto_style.cpp/.h` | `Feedback*` / `AssembleSiFx` / `DlcCatalogRecovery*` |
| Map chapter and names | `core/hud/satellite/skeeto_hud.cpp`, `core/shared/skeeto_mission.h` | `MapHudMission*` / `MapHudChapterCounts` |
| Campaign / interact / supply scan / alarm-car-glow / laser-sight-outline settings | `core/settings/skeeto_scan_outline_settings.cpp/.h`（`scan_outline` 已登记；运行时与菜单仍留 `client_runtime`） | `SkeetoSettingsLoadDispatch` / `CampaignOutline*` / `InteractScan*` |
| SkeetoScript extras (parry / ladder / jockey leap / gun reverb) | `core/clientux/system/skeeto_script_extras.cpp/.h` + `core/clientux/system/skeeto_script_extras_externs.h`（**已链真 TU**）；总线只挂接事件/菜单 | `ScriptExtras*` / `SkeetoOnLocalShotReverb` |
| Attachment hide runtime / supply scan paint | `core/bus/skeeto_client_runtime.cpp`（hide-back INI → `skeeto_clientux_settings.*`；supply_scan INI → `skeeto_scan_outline_settings.*`） | `ClientUxBackItems*` / `SupplyScan*` |
| proxy / bus migration mechanics | `docs/agent-guides/proxy-decomposition.md`（迁出原则/禁止/暂缓；文件职责仍以本表为准） | satellite TUs via narrow bridge + `*_externs.h` |
| Damage numbers, friendly-fire HUD, and chapter stats | `core/bus/skeeto_client_runtime.cpp`, `core/hud/satellite/skeeto_hud.cpp` | `ClientUxPaintDmgNums` / `DrainDamageEventQueue` |
| Jockey skeet | `core/bus/skeeto_client_runtime.cpp` | `VictimWasAirborne` |
| Weapon magazine capacity | `core/bus/skeeto_client_runtime.cpp` | `WeaponClipCapacity` / `WepClipCapResolve` |

## Code layering

- Use the module map above as the sole file-responsibility index. Migration how-to, bans, and deferred cuts live in `proxy-decomposition.md`; do not duplicate long ownership inventories there. New features first reuse the nearest complete module boundary; only split a new module when state, cache, callers, and lifecycle can move together and there is real independent maintenance value.
- `skeeto_client_runtime.cpp` owns shared dispatch and user wiring; `skeeto_proxy.cpp` stays a thin DllMain forwarder. Menu, settings, and event routing must not be split into fragments that are hard to cross-check merely because the bus is large. 新迁出的业务 `g_opt*` 声明放在模块 `*_externs.h`，桥中现存的业务声明随模块归属逐步收窄。
- `skeeto_hud.cpp` keeps the TeamHudSlot nest intact; do not move menu pages, ini, crosshair, Listen, or Spotlight into it.
- `skeeto_host.h` 提供共享内核声明，实现位于 `skeeto_client_runtime.cpp`。Do not pile new modules, HUD, crosshair tables, debug variables, or engine interfaces into it.
- Independent modules follow existing responsibilities in the map above; do not split `.cpp` files only to reduce line count or by function-name prefix zero-cut.
- `skeeto_spotlight.cpp` keeps the SpotlightVision nest intact; `SpotlightClampedOffset` that depends on `EngTrace` stays in `skeeto_client_runtime.cpp`. Spotlight headers export only nest APIs—no `Log`, `SaveSettings`, `g_paint`, or host interfaces.
- Do not zero-cut Paint, menu, `HandleEvent`, Settings, Xhair, TeamHud, Listen, or Spotlight by function-name prefix; if a move is truly needed, move state, cache, callers, and lifecycle together and verify with a build.
- Do not expand the `Extract scar` region of `skeeto_host.h` (Ev/GetIface/VGet/ThrowNotice/LocalPlay/`kXhair*`/`g_dbg*`); avoid referencing it when possible.
- The nest-local prototype area at the top of `skeeto_hud.cpp` holds only necessary internal forward declarations; do not copy them into a public header API.
- Comments state only constraints such as thread, lifecycle, Wanted, and forbidden zones; do not restate the next line. New file headers follow the 3–4 line career/elim banner style.

## Logging

- `Log()` is off by default; when off it does not format, touch FILE, or create `skeeto.log`. New logs are rate-limited and not written per-frame/per-event without budget; expensive arguments stay behind the same guard as the log.
- When introducing temporary diagnostics, state the problem and deletion condition; after the fix and targeted verification, remove the command, request, consume pump, no-consumer dedicated counters, and current command docs together. Keep offline regressions and historical troubleshooting records; long-lived general profiler/fault counters/product state need ongoing purpose and do no dedicated sampling when off.
- `skeeto.log` only appends and has no rotation; when handling long logs, extract only the relevant range; move into ignored `archive/` only when archival is needed and authorized this round. `skeeto-debug.ndjson` currently has no writer; `L4D2-Necola.log` belongs to Necola.
- When tracked docs depend on machine-local `archive/` or `reference/`, keep conclusions, readings, conditions, and necessary hashes sufficient to continue work, and mark that originals are machine-local only—do not leave only inaccessible paths.
