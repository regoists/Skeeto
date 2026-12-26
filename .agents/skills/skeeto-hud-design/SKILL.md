---
name: skeeto-hud-design
description: Use when designing, reviewing or changing Skeeto in-game HUDs, blurry game text or icons, HUD suites, custom glyphs and texture atlases, world markers, overlay windows, the main menu, the ESC menu or related editors. Includes layout, readability, focus, rendering cost and lifecycle.
---

# Skeeto HUD and UI design

Make the interface answer what the player must observe, operate, or decide first, then organize that answer into a clear, distinctive picture that can be implemented reliably in the current engine. Performance bounds shape implementation; they do not mandate one art style. Do not turn one existing HUD's palette, cards, coordinates, or column count into a template for every UI.

## Identify the module, then choose rules

Start with what the player needs to see or do. Locate the actual producer, renderer and input owner. An arc can be drawn in Paint or in a separate window. Sharing Surface or a data source does not transfer ownership of switches, settings or input.

| Task | Branch | Must distinguish |
| --- | --- | --- |
| In-game status, ammo, memory, TAB, chapter settle | Custom in-game HUD | Combat glance, screen layout, metric semantics, demo preview |
| A soft label, small numeral, dial, icon or arc | [Readout diagnosis](references/design-map.md#diagnose-a-soft-readout) | Font vs glyph texture vs scaled artwork, final pixels, live renderer vs mock-up |
| HUD suites and their artwork | [Suite design and rendering](references/hud-suites.md) | Distinct compositions, combat states, component independence, texture color and preview fidelity |
| World names, nav arrows, entity markers | World HUD | World anchors, projection, distance, occlusion, multi-target density |
| Ammo arcs / reload rings in an independent transparent window | Overlay HUD | Paint sampling vs UI paint thread, pixel clarity, snapshot and window lifecycle |
| Numbered Skeeto menu and its themes | [Menu artwork](references/module-profiles.md#menu-artwork) | Keyboard selection, pagination, hints, full-screen placement |
| Custom main menu, buttons, sliders, schemes, editor | Main-menu UI | Mouse interaction, hierarchy and focus, native dialogs, independent schemes and background engine |
| In-map pause/feature menu | ESC-menu UI | Live game and loading state, native actions, editor, focus and input release |

Use [module profiles](references/module-profiles.md) for the affected branch and [design examples and source entry points](references/design-map.md) to locate the implementation. For mixed tasks trace the shared boundary and verify each affected owner. For a new surface, identify the coordinate space, data, thread, input, settings and cleanup it actually needs. Extend or create a domain when that improves cohesion, following the [feature checklist](../../../docs/agent-guides/feature-module-checklist.md). These examples are open to extension.

Pure hit/kill feedback asset work uses `$skeeto-hit-feedback`. When changing only native VGUI/RES, scheme, or game menu resources, also follow `AGENTS.md` routing for technical material; native resource mods, custom main menus, and independent overlays are different implementations and do not share APIs. For code review, add project risk with `$skeeto-code-review`.

## Scale the design work to the request

- **Local fix or screenshot review.** Reproduce the visible problem with the relevant input, geometry or state. Check the nearest affected layout and keep working behavior intact. Compare a native-size crop before zooming in. For softness, trace each affected layer through [the renderer](references/design-map.md#diagnose-a-soft-readout).
- **New layout or substantial redesign.** Identify the primary signal, reading order, available space and interactions. Use the user's references and accepted examples to inform the design. Choose the composition and visual language that best serve this case. Use a sketch or short brief if it resolves a real tradeoff.
- **New suite or visual refinement.** For feeds, announcements, sights and gauges, use the [component comparisons](references/hud-suites.md#give-related-components-different-jobs) to test visual identity and motion. For a distinct theme, compare the silhouettes and reading order of plausible layouts before choosing a palette. For a design the user already likes, preserve the parts they value and refine the specific weak spots. See [the suite guide](references/hud-suites.md) for examples and ways to test a direction.
- **Implementation.** Trace the current data, refresh rate, rendering, hit testing and config. Define what remains visible when data is absent, stale, clipped, or a texture fails. Verify bounds with real text and the densest supported content. Keep layout, input and preview geometry consistent.
- **Scope.** A concept, review, code change and live acceptance are distinct deliverables. Work from the facts available. Ask only when the answer would materially change meaning, ownership or layout.

## Judge an improvement against the current HUD

Pick an observable gain per component. Ask what the player can now read faster, which state was easy to miss, or which part of the game becomes visible again. A new silhouette can also give a suite a distinct identity. Preserve an effective existing design if the alternative loses information or clarity.

For a broad pass, compare each component against the last accepted version under the same conditions. Check both a quiet frame and the transition that stresses it. Try a first headshot that changes an empty percentage to 100%, a Director phase change with a full roster, or a reload at low ammo. Keep the improvements independently. If a shared drawing change regresses one accepted HUD, isolate that consumer or retain its original rendering.

## Visual decisions

- Cut low-value information before shrinking type or adding decoration. Use grouping, spacing, column alignment, and short labels; keep related labels and values close; keep numeric columns stable; make units and state meaning clear.
- Avoid unnecessary secondary labels and descriptions. Let the layout do the explaining. Titles, grouping, alignment, typography, and short control names should make state and action readable; do not stack a helper sentence under every control or HUD field that already has a clear label. Reserve secondary copy for non-obvious effects, irreversible actions, required file paths, or local-server-only limits. Menu hint details are in `docs/agent-guides/menu-and-settings.md`.
- Priority must be readable in a short glance. Color has consistent meaning but is not the only encoding; also use text, graphics, position, or shape when needed. Keep established thresholds and team semantics; do not rewrite product rules for visual preference.
- Align baselines and spacing per row; measure real text under longest Chinese, English fallback, long player names, max values, and missing data. Layout with the project's text-measure and scale functions—do not guess width from character counts.
- Choose calm, tactical, light, arcade, or another style by purpose. Even without a style ask, make a clear design judgment; do not force dark mega-panels, grid cards, neon, gradients, glass, a fixed teal-orange palette, or one commercial game's look.
- Large in-game HUD backplates must show the game through them. Fill alpha at most 110 (~43%). Forbid whole-panel backgrounds at alpha 180+; teammate throwable notices once used ~220—that opacity must not return. Top bars, badges, and thin outlines may be darker; keep text readable with outline or shadow, not by thickening the plate.
- Decoration, icons, animation, and color count need reading payoff. Short state changes can strengthen feedback; constant blink, repeated motion, and low-contrast underlays steal attention. Prefer existing cached glyphs and icons.
- For multi-player or long lists, decide whether sort is stable, how overflow presents, and how concurrent states show. Do not reshuffle row order every frame to highlight urgency; separate an urgent event summary from a stable roster when needed.
- Blur, glow, shadow, gradients, or complex materials in concept art need evaluation against the matching render branch and target budget; do not promise cost without measurement. Lightweight attempts are fine if a readable fallback based on verified resources/primitives is also provided.

## Shared lightweight principles and visual interference

HUD design aims for recognition on a lightweight implementation. Beauty comes first from information hierarchy, alignment, whitespace, type, restrained color, and a few meaningful geometric details—not from stacking effects or covering more screen.

- Check real call frequency per module; do not equate overlay UI update rate with game FPS, and do not assume the main menu still samples after entering a map. Treat `EngineVGui::Paint` as a per-frame hot path. For each HUD, check stable off, on, and max visible load: per-frame CPU work, Surface submissions, visible entry count, texture/font use, and approximate transparent pixel coverage. List/teammate/world-marker costs multiply by their explicit ceilings; evaluate sampling and paint separately.
- **Surface only.** Preserve clipping, draw order, color and alpha. Use the [Surface helpers](../../../src/skeeto/core/bus/helpers/skeeto_surf_helpers.cpp) for bounded fills and flush points. The retail `DrawFilledRectArray` path ignores failed clipping. Keep the safe per-item `DrawFilledRect` path. When a direct VGUI call is necessary, account for the queue and color cache. Batching alone proves neither lower pixel coverage nor fewer GPU submissions.
- Evaluate pixel coverage and overdraw from large translucent plates, repeated shadows/outlines, sliced textures, fullscreen tint layers, and per-entry decoration. Avoid multi-layer translucency without information payoff, fake blur/glow, fullscreen scanlines, and constant blink/motion; large or persistent effects need a clear product reason and verified frame cost plus game-view occlusion/interference on the target machine. Do not sacrifice necessary text readability for an abstract "less is more."
- On hot paths, avoid repeated text measure, string assembly, sorts, resource lookups, and font/texture state switches; confirm real cost, caching, and call ceilings of existing interfaces before caching or reordering—do not add complex state for tiny theoretical gains.
- Performance conclusions use repeatable same-scene comparisons. Existing `skeeto_render_probe` / `skeeto_dump_render_state` only roughly compare whole `EnginePaint` CPU peaks; they cannot attribute a single HUD or measure GPU time/overdraw, so they alone do not prove batching or interference improvements. Report in-game observation, frame-time evidence, and static draw counts separately.

## Shared implementation bounds (apply per module)

- Most Skeeto in-game HUDs use the existing `EngineVGui::Paint` and Surface paint path; menu/HUD ownership, shared fonts/styles, and thread rules follow `AGENTS.md` and `docs/agent-guides/module-performance-and-structure.md`. Locate via the current module map; do not split or add Hooks merely because a main file is large.
- Verify each data item's source, validity conditions, update time, consumer gating, and missing semantics. Distinguish HUD paint switches, producer fill Wanted, and sampling throttle—they may be different conditions. An existing structure or cache does not mean a new HUD fills it when enabled; extend the correct Wanted/sampling gate and reuse existing data when needed—do not start another per-frame entity walk. Similar field names are not semantic proof. When reviewing or reusing several dynamic metrics, a short table of "display field → producer/gate → update rate or lifetime → missing/stale presentation" helps.
- Paint does bounded drawing and light reads only—no blocking IO, full-directory scans, unbounded entity walks, per-frame allocation, repeated font/texture creation, or complex sorts. High-frequency loop entry counts have explicit ceilings. Data that does not change fast reuses snapshots, event state, or throttled updates; dynamic data must stay timely enough for correct interaction.
- Engine interfaces without thread-safety evidence stay on game/Paint threads the project already confirmed safe. Event/recv callbacks only record light state or write bounded queues; workers do not call engine, cvar, command, or entity interfaces. New Paint, Hooks, workers, or cross-thread data must state thread, frequency, ownership, re-entrancy, and cancel.
- Inside the module, reuse existing fonts, textures, measure, scale, clip, color, and position controls; Surface PanelStyle does not apply to independent windows, and numbered-menu style does not auto-apply to a mouse main menu. Create/invalidate fonts and resources by lifecycle; size from real post-scale text measure. When changing shared style, check impact on other HUDs; do not create resident expensive resources for one picture.
- Defaults and isolation follow project rules and the user request: HUD/UI modules usually default off; internal options may differ. Stable off does not paint, scan, load dedicated resources, or update dedicated state; off edges allow necessary bounded restore/cancel/save. Check ini missing-key defaults, save/load, localization, `Wanted()` wiring, and disable/re-enable/load/map-change/disconnect/round-reset/unload edges. Clear shared caches only when no other consumer remains.
- **In-game HUD branch:** Layout preview uses an explicit demo snapshot and does not depend on a live match happening to hold a player state. Oversized panels may opt out of automatic position preview by product experience; check position adjust, menu copy, and overlap policy with older HUDs.

## Verification and delivery

Choose cases by risk from the module profile. A change to a shared layout engine warrants broader checks than an isolated text adjustment.

- For layout changes consider the narrowest width, 4:3, 16:9, ultrawide, Chinese and English strings, long names, absent or extreme values and concurrent displays. Test the cases that could expose the failure.
- Check occlusion against the native UI, crosshair, use prompts and neighboring Skeeto panels. For input changes check focus, modal return and release. When the user runs the game, give the smallest useful live check and distinguish it from static evidence.
- Code changes use `cmd /c src\skeeto\build.bat` (MSVC x86). New algorithms or layout helpers may use offline tests aimed at real risks. Report tests, build, performance measures, and in-game screenshots separately—they do not substitute for each other. Docs/Skill-only changes do not need a build.
- When hot paths change, compare workload and frame-time spikes, especially max lists, widest text, multiple HUDs on, and off state; also check batch submits and pixel coverage. Without performance evidence, do not introduce threads, locks, or a general framework for tiny gains.
- Explain material tradeoffs and identify what was verified. For example, a layout fixture can prove that a label fits the measured bounds while contrast on moving scenery remains untested.

## Design freedom

The process and engine rules above ensure a plan can be read, built, and maintained; they do not require every HUD to look the same. As long as meaning is correct, priority is clear, adaptation bounds are stated, and implementation cost is bounded, try new grids, horizontal layouts, dynamic emphasis, graphic metaphors, or palettes. Give the design rationale first, then verify with real text, screen ratios, and engine capability.
