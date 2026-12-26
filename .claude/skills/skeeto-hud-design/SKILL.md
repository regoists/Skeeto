---
name: skeeto-hud-design
description: Design, refine or review Skeeto HUDs, HUD suites, the numbered Skeeto menu, main menu, ESC menu and their editors. Use for visual themes, motion design, blurry numbers or icons, texture atlases, world markers, overlays, readability, interaction and rendering cost.
---

# Skeeto HUD and UI design

Start from the player's intention and the feeling the design should evoke. For an original theme, give your own idea a chance before looking through the examples. A design can begin with a gesture, an unusual composition, the feel of a material, typography, silence or something the project has never tried.

**Keep the creative brief open.** The user sets the direction. Preserve gameplay meaning, working controls, ownership and performance bounds. The visual choices are yours. A familiar layout can be ideal for one task and a radical change can help another. Use the references selectively to solve a problem. Judge the result in use, without requiring a particular style, amount of motion, rendering technique or resemblance to existing work.

## Find the relevant surface

Locate the producer, renderer and input owner. An ammo arc can live in Paint or a separate window. Check which switches, coordinates and resources each path owns.

| Task | Branch | Must distinguish |
| --- | --- | --- |
| In-game status, ammo, memory, TAB, chapter settle | Custom in-game HUD | Combat glance, screen layout, metric semantics, demo preview |
| A soft label, small numeral, dial, icon or arc | [Readout diagnosis](references/design-map.md#diagnose-a-soft-readout) | Font vs glyph texture vs scaled artwork, final pixels, live renderer vs mock-up |
| New theme, a family of styles or an animation | [Art direction and motion](references/theme-motion.md) | Silhouette, timing, interruption and how a visual idea changes between surfaces |
| HUD suites and their artwork | [Suite design and rendering](references/hud-suites.md) | Composition, combat states, component independence, texture color and preview fidelity |
| Ammo arc looks backwards or a marker drifts | [Aim and curved gauges](references/hud-suites.md#aim-and-curved-gauges) | Aim center, side, fill direction, pointer registration and native pixels |
| World names, nav arrows, entity markers | World HUD | World anchors, projection, distance, occlusion, multi-target density |
| Ammo arcs / reload rings in an independent transparent window | Overlay HUD | Paint sampling vs UI paint thread, pixel clarity, snapshot and window lifecycle |
| Numbered Skeeto menu and its themes | [Menu artwork](references/module-profiles.md#menu-artwork) | Keyboard selection, pagination, hints, full-screen placement |
| Custom main menu, buttons, sliders, schemes, editor | Main-menu UI | Mouse interaction, hierarchy and focus, native dialogs, independent schemes and background engine |
| In-map pause/feature menu | ESC-menu UI | Live game and loading state, native actions, editor, focus and input release |

Consult [the relevant module](references/module-profiles.md) or [source entry points](references/design-map.md#current-implementation-entry-points-distinguish-modules-first) as needed. For mixed tasks trace the shared boundary and verify each affected owner. For a new surface, identify the coordinate space, data, thread, input, settings and cleanup it actually needs. Extend or create a domain when that improves cohesion, following the [feature checklist](../../../docs/agent-guides/feature-module-checklist.md).

Pure hit/kill feedback asset work uses `$skeeto-hit-feedback`. When changing only native VGUI/RES, scheme, or game menu resources, follow `AGENTS.md` routing for technical material. Native resource mods, custom main menus and independent overlays have distinct APIs. Use `$skeeto-code-review` for project risk during review.

## Decide what to preserve and what to change

- **Local fix or screenshot.** Recreate the reported state. Compare a native-size crop before zooming. Trace the affected layer and preserve the parts the player already likes.
- **New design.** Explore the idea that interests you. If several options feel alike, vary what the player sees first, how the screen is used, or what happens between two states. Reuse a good interaction even if the visual treatment changes completely. For a requested family resemblance, identify what the user values about the original and reinterpret it for the new setting.
- **Motion.** Decide what starts the effect, what stays still, how it settles and what can interrupt it. Check input on the first frame. See [movement and timing](references/theme-motion.md#give-each-movement-a-cause-and-an-end).
- **Broad refinement.** Compare each component to the last accepted version at the same scale and state. Pick an observable gain such as quicker recognition, a distinctive silhouette or a clearer view. Pair a quiet frame with a demanding transition such as the first headshot taking an empty percentage to 100%, a Director phase change with a full roster or a low-ammo reload. Isolate a shared rendering change if another HUD loses clarity.
- **Delivery.** Match the user's scope. A concept, review, implementation and live acceptance require different evidence. Ask only if the answer materially changes meaning, ownership or layout.

## Visual judgment

- Establish reading order with space, scale, weight and contrast. Align baselines, stabilize numeric columns and keep units close. Measure with the actual scaled font, long Chinese and English labels, names, maximum values and missing data. Reflow or cut low-value detail before shrinking type.
- Use secondary copy for effects the label cannot convey, irreversible actions, required paths or local-only limits. Follow [the menu guide](../../../docs/agent-guides/menu-and-settings.md) for hints and keys.
- Preserve thresholds, team colors and meaning. Pair color with shape, text, position or a change in length. Keep rosters stable. Decide how overflow and several urgent states share space.
- Large in-game HUD backplates must leave the game visible. For large uniform combat HUD fills, keep the existing alpha limit of 110/255. Judge the combined opacity on screen, including each texture’s own alpha. Check overlapping layers on a bright scene. Narrow badges, rails and outlines can be darker. Prefer a local keyline or shadow for difficult text. See [grouped backgrounds](references/hud-suites.md#visual-emphasis).
- Use illustration, materials and repeated motion where they add identity or feedback. Check the busiest frame against the action the player must see. Keep focus, health, aim and the active selection readable even when an effect is absent.

## Rendering cost and visual interference

- Check the actual callback frequency. An overlay, a menu and `EngineVGui::Paint` have different lifetimes. Compare stable off, normal and maximum load. Account for per-entry ceilings, CPU work, Surface submissions, resource use and transparent pixel coverage. Separate sampling from drawing.
- **When drawing through Surface**, preserve clipping, order, color and alpha. Use the [Surface helpers](../../../src/skeeto/core/bus/helpers/skeeto_surf_helpers.cpp) and their flush points. Retail `DrawFilledRectArray` ignores failed clipping. Keep the safe per-item `DrawFilledRect` path. Direct VGUI calls must respect the queue and color cache.
- Check the area covered by layered plates, shadows, glows, sliced textures and repeated effects. Compare frame cost and scene visibility under the same conditions before claiming a gain. Batching alone cannot establish GPU cost or pixel coverage.
- Count repeated measurement, string assembly, sorting, resource lookup and state switches before adding caches or reordering draws. `skeeto_render_probe` and `skeeto_dump_render_state` roughly compare whole `EnginePaint` CPU peaks. They cannot isolate one HUD or measure GPU time. Report live observation, frame-time evidence and draw counts separately.

## Engineering constraints

- Trace each field to its producer, validity, `Wanted()` gate, refresh rate and missing state. A visible consumer may rely on a separately gated sampler. Reuse existing snapshots and events. Preserve independent switches when consumers share data.
- Keep Paint bounded. Avoid blocking I/O, directory scans, unbounded entity walks, expensive sorts and per-frame allocation or recreation of fonts and textures. Check the ceiling for repeated entries. Use slower updates only for data that can tolerate them.
- Follow [the module and performance guide](../../../docs/agent-guides/module-performance-and-structure.md) for thread safety and lifetimes. Use engine interfaces on confirmed safe threads. Event and recv callbacks record lightweight state or enqueue bounded work. Workers must stay clear of engine, cvar, command and entity interfaces. Identify the owner, rate, re-entry and cancellation paths before adding a callback or cross-thread handoff.
- Keep rendering and input geometry in agreement. Check missing resources, clipping and invalidation at scale or font changes. Preserve other consumers when changing shared art. For position previews use an explicit demo snapshot. Large panels such as TAB have separate preview policies.
- Follow project defaults and the current request. Verify settings load, save and localization. A disabled feature does no dedicated painting, sampling or resource work after bounded cleanup. Respect other consumers of shared resources. Test the relevant enable, map, disconnect, round and unload transitions.

## Verification and delivery

Choose cases by risk from the module profile. A change to a shared layout engine warrants broader checks than an isolated text adjustment.

- For layout changes consider the narrowest width, 4:3, 16:9, ultrawide, Chinese and English strings, long names, absent or extreme values and concurrent displays. Test the cases that could expose the failure.
- Check occlusion against the native UI, crosshair, use prompts and neighboring Skeeto panels. For input changes check focus, modal return and release. When the user runs the game, give the smallest useful live check and distinguish it from static evidence.
- Code changes use `cmd /c src\skeeto\build.bat` (MSVC x86). New algorithms or layout helpers may use offline tests aimed at real risks. Report tests, build, deployment, performance measurements and live observations separately. Docs/Skill-only changes do not need a build.
- When hot paths change, compare workload and frame-time spikes, especially max lists, widest text, multiple HUDs on, and off state; also check batch submits and pixel coverage. Without performance evidence, do not introduce threads, locks, or a general framework for tiny gains.
- Explain material tradeoffs and identify what was verified. For example, a layout fixture can prove that a label fits the measured bounds while contrast on moving scenery remains untested.
