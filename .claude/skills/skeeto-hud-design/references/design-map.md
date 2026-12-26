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
- **Independent in-game HUDs.** Follow the switch in `core/menu/pages/skeeto_custom_hud_hub_menu.h` through Paint dispatch in `core/bus/skeeto_client_runtime.cpp`. `core/hud/satellite/skeeto_elim_hud.cpp` contains kill statistics, speed and elapsed time. World time, network and memory have their own painters. Follow [the label, numeral and icon paths](#diagnose-a-soft-readout) separately. TAB and chapter settlement use their own list layouts.
- **Numbered Skeeto menu.** See `core/menu/shell/art/` for the masthead, symbols and theme artwork. Keep these distinct from the two mouse menus in `core/ui_main/art/` and `core/ui_esc/art/`.
- **World HUD:** From `WorldNotice*`, `TeamWorldNames*`, `NativeWorldNamesWanted`, `TeamWorldNamesWanted`, and world-nav consumers, check world anchors, projection, distance, and visibility. They often share the satellite HUD nest with screen HUDs; file ownership alone does not decide the module.
- **Independent overlay HUD:** `HudLayer*` / overlay presentation under `core/hud/ammo/skeeto_overlay_*.cpp`; host Paint dispatch remains in `core/bus/skeeto_client_runtime.cpp`; shared declarations in `core/bus/skeeto_host.h`. Follow Paint snapshot → UI-thread present → window hide/destroy. Do not explain independent-window effects with Surface coordinates, fonts, or batching.
- **Main-menu UI:** `MainUi*` under `core/ui_main/` (`skeeto_mainui_layout` / editor / widgets / config / hub / services) with host wiring in `skeeto_client_runtime.cpp`. Inspect layout/params/parenting, paint/hit-test, config apply/save, native entry, and file/network services separately; sharing Surface still does not reuse in-game HUD schemes.
- **ESC-menu UI.** Start at [EscUiContext and the editor](../../../../src/skeeto/core/ui_esc/skeeto_escui_editor.cpp). Check in-map state, native pause layer, focus and input release separately from the main menu.
- **Shared style and resources.** Trace actual consumers to [PanelStyle](../../../../src/skeeto/core/tab/skeeto_panel_draw.h), [Surface helpers](../../../../src/skeeto/core/bus/helpers/skeeto_surf_helpers.cpp), a module-specific renderer or the independent GDI+/DIB window. `skeeto_style.cpp` owns combat feedback styles. Check its catalog only for that domain.
- Menu numbering, position/switch persistence, localization, and off-state behavior follow matching topics in `AGENTS.md`.

## Diagnose a soft readout

Identify the active branch with the player's actual settings. An instrument skin, an independent counter, an overlay and a suite can all present the same data. In the default round timer alone, the title is Surface text, the time is a row of glyphs and the dial has a separately moving pin. Fix the layer that loses detail.

| Symptom | Inspect at the displayed size |
| --- | --- |
| Only a caption or one language looks fuzzy | Check the selected face, game font remaps, CJK coverage, weight and shadow. Measure the handle that draws the text. For a local change try a feature-owned slot via [Surface helpers](../../../../src/skeeto/core/bus/helpers/skeeto_surf_helpers.cpp). Use its measured line height. Check fallback fonts as well. |
| Digits smear, touch or jump | Find the final glyph height. `HudFontPx` applies resolution scaling and font bounds. `HudScalePx` includes the layout scale. Trace both once. Check `01:51`, `88:88`, a decimal, a minus sign and the widest supported value. Keep narrow punctuation, equal digit advances, open counters and enough room for the text fallback. |
| A tiny icon loses its shape | Compare its source tile and destination bounds. Simplify strokes at small sizes. Use nearby size tiers for familiar shapes or rasterize the exact diameter for a thin ring. Place moving parts separately so changing time or fill only changes position or crop. |
| A custom texture alone is soft or clipped | Inspect the material, source resolution and authored text regions in [the instrument skin](../../../../src/skeeto/core/hud/satellite/skeeto_instrument_skin.h). Preserve the player's artwork. Test with the material available, disabled and missing. |

For [independent HUD glyphs](../../../../src/skeeto/core/hud/shared/skeeto_hud_finish.cpp), check the complete mapping from raster to screen. In this Surface subrect path, UV endpoints map between the outer texel centers. A tile starting at `x` uses `(x - 0.5) / (textureWidth - 1)` at the left edge so pixel centers align at 1:1. Verify the other edges and gutters. Derive sampling separately for other APIs. A larger source or filter flag alone cannot guarantee sharpness.

[The HUD material test](../../../../tools/tests/test_hud_finish.py) exercises the production rasterizer with a recording Surface. Check that adjacent sizes sample the right tile, steady animation reuses uploads, and a failed upload or exhausted pool leaves the value readable. Keep a texture ID's backing dimensions stable. Check invalidation after a Surface or font epoch change.

Inspect the native-size result over bright and dark scenes with the same font, settings and data as the baseline. Magnification is useful for finding the bad pixel. A geometry trace cannot show a muddy edge, and a browser mock-up cannot establish in-game sampling or font substitution. Label what was actually rendered.

## Reusable judgments from past issues

- Transparent flyout submenus stacked on the home page: the issue is front/back paint and hit isolation, not palette. Covering mistakes with an opaque background is not correct layering—test full transparency.
- Reload glyphs losing bullet recognition, or native crosshair-hide behavior lost: keep functional meaning and silhouette first, then denser decoration. Moving Surface to overlay does not authorize dropping state coupling.
- "Up/down/left/right" only rotating an arc at the old offset: first state center, radius, crosshair anchor, and position offset; distinguish compass direction from rotation angle. Verify extreme positions, not only the default right side.
- Main-menu actions that look similar but are scattered, with unclear parameters: action grouping and parameter hints are interaction design; keep similar items together and give parameterized ops full syntax plus workable examples.
- Check composition, selection, paste and glyph coverage separately in the in-game search and editor fields. The ability to accept a character does not guarantee the active font can display it.
- Improving default presets must not overwrite user edits; keys/behaviors discarded in development are not a permanent compatibility burden. Formal-release user-data protection follows project rules.

These conclusions come from concrete feedback. Do not freeze one temporary implementation, screenshot size, or resource budget as the answer for every later UI. When future modules change, maintain the matching branch and entry points—do not copy the whole module map or depend on machine-local temporary plan files.
