# Core domain layout

This is the directory map for `src/skeeto/core/`. For specific owners and entry points, see the [module map](../../../docs/agent-guides/module-performance-and-structure.md). The [project rules](../../../AGENTS.md) define the ownership and verification requirements.

## Where code belongs

| Path | Responsibility |
| --- | --- |
| `bus/` | Host composition: engine hook wiring, lifecycle, event and Paint dispatch, and launch/shutdown order. Feature state and policy belong to their owners. |
| `bus/commands/` | Engine command registration and command adapters. |
| `bus/engine/` | Client RecvProp resolution, class dispatch, shared entity field contracts and engine hook adapters. The key event adapter owns the client hook and routes input to the menu, macros, predecessor and challenge mode in order. |
| `bus/helpers/` | Engine, memory-read and Surface adapters may depend on Bus, Platform and Shared. Include the service you use directly. For example, `EngWorldToScreen` returns screen coordinates and optional depth. The HUD chooses whether to scale. Entity access, generation-checked handles, player info, receive tables, events, view projection, traces, commands, network channels and cvars have distinct contracts. |
| `chapstats/` | Chapter records, score, checkpoint reads, panel data, and settlement. |
| `clientux/` | Client-side features; subdomains below own their behavior and runtime state. |
| `clientux/combat/` | Damage events and feedback (including its asset catalog and selection), damage numbers, special-infected health, and throw feedback. `skeeto_attack_attribution` owns Hunter, Jockey and Charger movement evidence. `skeeto_player_death` orders chapter stats and kill feed reads before consuming a local hit and notifying TAB. Only copied victim IDs enter the damage confirmation queue. |
| `clientux/listen/` | Listen-server runtime, director features, and the AI Smoker spawn gate. |
| `clientux/loading/` | Fast Load controllers, experiments, game-thread pump and load timing. Menu and settings use their owner-facing interfaces. |
| `clientux/music/` | Gameplay music policy, including saferoom and last-survivor triggers and presentation. |
| `clientux/scan/` | Client-side entity discovery and world outlines. |
| `clientux/system/` | Legacy client runtime, including audio, event wiring, and gameplay options. Do not treat it as the default home for unrelated new features. |
| `macro/` | Game-only input bindings, timeline playback and recording, user macro library, editor and its artwork. |
| `hud/` | In-game presentation and its display-specific state. |
| `hud/ammo/` | Ammo/map HUD settings consumers and the separate overlay window and renderer. |
| `hud/satellite/` | HUD host and small HUDs, including elimination counters and persistence, clock, NetGraph, and Cache Offload HUD. |
| `hud/interaction/` | Shared screen and world progress rendering. Holds the two texture caches and the live crop, marker and countdown logic. |
| `hud/suites/` | Selectable survivor HUD suites: the registry and narrow public interface at the root, the shared runtime in `common/`, and one directory per suite. See [HUD suites](#hud-suites). |
| `hud/team/` | Teammate cards, mate alerts and equipment icons. The roster publishes survivor status, the identity module resolves characters and the gear module owns bounded inventory samples. Weapon classification lives in `shared/skeeto_weapon_kind.h`. Model and weapon entity reads live in `bus/helpers/`. |
| `hud/world/` | Map, route, director, boss, and world notices. The world notice owner handles marker creation, expiry, disable cleanup and drawing in `skeeto_world_notice.cpp`. Preset materials are tracked in Skeeto-Assets under `assets/materials/skeeto/world_notice/`. |
| `killfeed/` | Kill feed events, presentation, and configuration normalization. |
| `menu/` | Settings menu shell and feature pages. |
| `menu/pages/` | Feature pages and their action handlers. |
| `menu/shell/` | Route dispatch owns page history, input runtime owns paired binding releases, bracket fallback and physical key state, and layout owns menu geometry and font invalidation. Classic and themed renderers consume the same typed rows. |
| `nativeui/` | Adaptation and management of the game's native UI. |
| `navigation/` | Minimap, route and supply radar orchestration. Under `navigation/skeeto_navigation/`, `enemy_scan.cpp` owns rolling discovery, `entity_properties.h` defines the per-map receive cache shared with player and item reads, and `minimap_scene.h` defines projection and marker snapshots shared with the rasterizer. |
| `platform/` | Source/Windows adapters and shared infrastructure for GAME/VPK files, media playback, plugins, Steam services, cache IPC and shared text input. The native inline EDIT and its Surface presentation share one input reservation with modal dialogs. Keep feature policy and feature-only state in the owning domain. |
| `settings/` | Settings registry and field tables, registered module persistence, INI read/write, and deferred-save scheduling. Each key has one owner, which declares it and its default; the host only orders reset, load and cross-module finalizers. Modules own their actual behavior and state. |
| `shared/` | Thin cross-domain types and light infrastructure; no feature implementation. |
| `panels/` | Shared TAB and chapter visual themes. `panels/art/` owns the illustrations. Paint prepares one bounded sheet per requested theme, including before a quiet chapter transition. |
| `tab/` | Enhanced TAB board, input, avatar cache, and panel presentation. |
| `ui_esc/` | Custom ESC menu and editor. `skeeto_escui_controls` owns control bounds, hit testing and control painting. The editor owns the draft and interactions. |
| `ui_esc/art/` | ESC menu skin artwork, icons and texture atlas. |
| `ui_main/` | Main menu, editor, and companion services. |
| `ui_main/art/` | Custom main menu illustrations, wordmarks, symbols and theme atlas. |
| `view/` | Viewmodel, TPS aim, first-person body/freecam, and crosshair runtime. |

New features may need a new domain or a different boundary. Keep code with the module that owns its state and cleanup, not whichever directory has similar-looking files. Update this table when a first-level domain or a second-level directory with C++ implementations is added or moved.

## HUD suites

- `hud/suites/skeeto_hud_suites.h` is the host-facing lifecycle (`HudSuitesBegin`, `HudSuitesPaint`, `HudSuitesReset` and the takeover queries). The append-only suite list supplies the persisted IDs, settings prefixes and definition dispatch.
- `common/` owns everything that does not differ by suite: gating and frame state (`skeeto_suite_host.cpp`), data reads and the fixed paint order (`skeeto_suite_paint.cpp`), design-unit drawing (`skeeto_suite_canvas.*`), the atlas cache (`skeeto_suite_atlas.*`), shared mask painting (`skeeto_suite_glyphs.*`), reusable plate drawing primitives (`skeeto_suite_plates.h`) and layout widgets (`skeeto_suite_widgets.h`). It does not test for a particular suite.
- Each suite directory owns its layout, palette, animation and artwork. It fills the `Suite` and `SuiteArt` descriptors declared in `common/`; suite-private atlas ids and per-frame layout state stay inside it.

To add a suite:

1. Append `SKEETO_HUD_SUITE(Example, example)` to `hud/suites/skeeto_hud_suite_list.inl`. Never reorder rows or rename stems. The row determines the ID and the `hud_example` settings prefix.
2. Add `hud/suites/example/` with the suite header, layout and artwork. Implement `hud_suite::example_suite::Definition()` and run `python tools/generate_core_sources.py`.
   Supply both phases of the `SuiteArt::voice` icon and use `survivorLabel` on the personal and teammate rows, including compact layouts. Each suite inherits a default-on `_voice` component that follows suite activation.
   Define `Interaction()` with individual screen and overhead compositions. Both can also be selected as standalone progress styles. Add the short name to `skeeto_interaction_style_menu.h`. The per-suite `_interaction` and `_world_interaction` switches start on under the suite master switch and leave the independent style keys intact.
3. Add localized menu metadata in `kHudSuites` and the component rows, page IDs and routes. Page counts and the components link come from the row tables. Run `python tools/generate_menu_discovery.py`.
4. Extend the independent fixtures in `tools/tests/test_hud_suite_draws.py`, `test_hud_suites.py` and `test_hud_settings_roundtrip.py`. Review the new draw cells before accepting them with `--update`. Existing cells must not change.

## Includes and build registration

- Use paths relative to `core/`, for example `#include "menu/pages/skeeto_elim_menu.h"`. Do not add individual domain directories to the compiler include search path.
- Exceptions: the Plugin SDK header is resolved from `plugin_sdk/include/`; the generated version header stays at the `core/` root; WinINet also has a generated include directory.
- Regenerate or check the `ClCompile` list with `python tools/generate_core_sources.py [--check]`. It follows `core/**/*.cpp`; do not edit its generated project block by hand. The package source mirror is curated separately and is not the compile list.
- Offline fixtures use the single `core/` include root. See [offline tests](../../../tools/OFFLINE_TESTS.md) for verification entry points; use `skeeto_core_paths` to resolve actual owners in existing fixtures.

## `*_bus_externs.h`

- Host/command adapters may include their matching bridge. A feature implementation TU may include its own bridge when it defines the declarations.
- Business code must not import another domain's bridge. Use the owning module's narrow public header. A colocated transitional bridge may forward to that header with one `#include`; do not add broad extern lists for new features.
- Run `python tools/check_core_dependencies.py --check` to enforce Core-relative paths, the bridge rule, Shared/Platform dependency direction, and unconditional literal include cycles. Conditional cycle candidates are advisory.
