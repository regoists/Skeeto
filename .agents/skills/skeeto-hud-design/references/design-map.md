# Skeeto HUD/UI finished references and source entry points

This index finds verifiable Skeeto finished pieces and the current implementation. It does not make any design proposal or research report the standard answer for HUDs. The user's current request always wins.

## Design-reference priority

1. **This round's explicit requirements and target images from the user.** Direct basis for product and visual judgment this round; when the engine constrains implementation, state the difference and offer a feasible presentation.
2. **Previously designed and shipped Skeeto HUD pieces plus user feedback on them.** From real implementations, available screenshots, and concrete feedback, extract useful hierarchy, layout detail, color semantics, brand recognition, and interaction. Positive comments help continuity; explicit negatives are pitfalls. Extract principles before migrating—do not copy coordinates, sizes, or whole styles.
3. **Other Skeeto HUDs still in use.** Use them to understand existing fonts, color, borders, spacing, and interaction habits. Their goals and density may differ; code existence alone does not mean the user accepted them or that they should be copied.
4. **Proposals, learning reports, Git history, and external mods.** Not default design references, and not required to always exist. Look them up only when the task needs a concrete technical fact, background for a past tradeoff, or the user explicitly asks to compare them. Confirm document status and evidence first, then return to current source and user feedback.

If neither context nor the workspace preserved concrete feedback, do not invent which style was once approved. Check current effects of previously shipped HUDs for Skeeto continuity, and mark aesthetic choices as this round's proposal for real-screen verification—do not promote temporary doc proposals into design standards.

## Current implementation entry points (distinguish modules first)

- Module ownership, HUD call entries, and stable search clues follow `docs/agent-guides/module-performance-and-structure.md`; source of truth is `src/skeeto/`. Search the current map and source for the concrete feature first, then verify the full chain through Paint calls, producers, Wanted gating, menus, and caches.
- **HUD suites.** The [suite guide](hud-suites.md) covers art direction, state transitions and pixel checks. All suites share [composition and dispatch](../../../../src/skeeto/core/hud/suites/common/skeeto_suite_paint.cpp) and [atlas generation](../../../../src/skeeto/core/hud/suites/common/skeeto_suite_atlas.cpp); layout and art live in [one directory per suite](../../../../src/skeeto/core/hud/suites/skeeto_hud_suite_registry.cpp). Follow [suite selection and components](../../../../src/skeeto/core/menu/pages/skeeto_custom_hud_hub_menu.h) into [settings](../../../../src/skeeto/core/settings/skeeto_hud_gate_settings.cpp).
- **Custom in-game HUD:** `core/hud/satellite/skeeto_hud.cpp` and matching headers under `hud/` / `navigation/`; locate TAB, chapter stats, memory, etc. from the module map. Follow producers, Wanted, Paint, and screen settings—do not copy the main-menu editor.
- **World HUD:** From `WorldNotice*`, `TeamWorldNames*`, `NativeWorldNamesWanted`, `TeamWorldNamesWanted`, and world-nav consumers, check world anchors, projection, distance, and visibility. They often share the satellite HUD nest with screen HUDs; file ownership alone does not decide the module.
- **Independent overlay HUD:** `HudLayer*` / overlay presentation under `core/hud/ammo/skeeto_overlay_*.cpp`; host Paint dispatch remains in `core/bus/skeeto_client_runtime.cpp`; shared declarations in `core/bus/skeeto_host.h`. Follow Paint snapshot → UI-thread present → window hide/destroy. Do not explain independent-window effects with Surface coordinates, fonts, or batching.
- **Main-menu UI:** `MainUi*` under `core/ui_main/` (`skeeto_mainui_layout` / editor / widgets / config / hub / services) with host wiring in `skeeto_client_runtime.cpp`. Inspect layout/params/parenting, paint/hit-test, config apply/save, native entry, and file/network services separately; sharing Surface still does not reuse in-game HUD schemes.
- **ESC-menu UI.** Start at [EscUiContext and the editor](../../../../src/skeeto/core/ui_esc/skeeto_escui_editor.cpp). Check in-map state, native pause layer, focus and input release separately from the main menu.
- **Shared style and resources.** Trace actual consumers to [PanelStyle](../../../../src/skeeto/core/tab/skeeto_panel_draw.h), [Surface helpers](../../../../src/skeeto/core/bus/helpers/skeeto_surf_helpers.cpp), a module-specific renderer or the independent GDI+/DIB window. `skeeto_style.cpp` owns combat feedback styles. Check its catalog only for that domain.
- Menu numbering, position/switch persistence, localization, and off-state behavior follow matching topics in `AGENTS.md`.

## Reusable checks distilled from past feedback

These checks help evaluate a screen. They do not mean any existing style is approved, and they do not require new HUDs to reuse a particular look.

- Allocate space from the component's real width/height; avoid crushing everything to one side; keep related labels and values close; keep numeric alignment stable.
- Rows and blocks inside one HUD need coherent hierarchy and visual language. Whitespace, lines, underlays, or small brand marks can relate them; every HUD need not use the same card, border, or layout.
- Keep established, user-accepted color semantics such as threshold colors for existing metrics; keep neutral measurements neutral. Add state color for new metrics only when threshold meaning is clear, and also encode state with text or shape.
- For dense UIs, sort primary/secondary and reading order before choosing horizontal layout, grouping, or paging. Do not crush current content just to reuse another page's format.
- Code review cannot replace looking at the picture. Inspect final results at real resolutions, text, data, and common HUD combinations. Turn concrete problems from negative feedback into reusable checks; do not keep rejected old looks as exemplars.

Technical reports are secondary evidence only for concrete mechanism questions. Discovery and evidence rules for reference projects follow `AGENTS.md`; machine-local reference notes under ignored `docs/` or `reference/` are optional and may be absent. When related reports are missing, return to current source, game resources, or reproducible live tests—do not cite assumed paths.

## Reusable judgments from past issues

- Transparent flyout submenus stacked on the home page: the issue is front/back paint and hit isolation, not palette. Covering mistakes with an opaque background is not correct layering—test full transparency.
- Reload glyphs losing bullet recognition, or native crosshair-hide behavior lost: keep functional meaning and silhouette first, then denser decoration. Moving Surface to overlay does not authorize dropping state coupling.
- "Up/down/left/right" only rotating an arc at the old offset: first state center, radius, crosshair anchor, and position offset; distinguish compass direction from rotation angle. Verify extreme positions, not only the default right side.
- Main-menu actions that look similar but are scattered, with unclear parameters: action grouping and parameter hints are interaction design; keep similar items together and give parameterized ops full syntax plus workable examples.
- IME, character display, and painted text are different capabilities: native Unicode input windows open manually when needed; whether the game font supports a symbol still needs a real-screen check.
- Improving default presets must not overwrite user edits; keys/behaviors discarded in development are not a permanent compatibility burden. Formal-release user-data protection follows project rules.

These conclusions come from concrete feedback. Do not freeze one temporary implementation, screenshot size, or resource budget as the answer for every later UI. When future modules change, maintain the matching branch and entry points—do not copy the whole module map or depend on machine-local temporary plan files.
