# HUD suites and custom artwork

For a new suite, start with composition. For a visual pass on an accepted layout, start with [visual emphasis](#visual-emphasis). For a reported mismatch, compare [the displayed values](#component-ownership-and-player-state) or [the rendered pixels](#check-the-preview-against-the-renderer) as appropriate.

## Find a distinct composition

Start with a gameplay frame. Mark where the player aims, where the weapon and use prompts intrude, and where a teammate in trouble must be easy to find. Decide what the player should notice in peripheral vision, what needs an exact number, and what can wait for a deliberate glance.

Find your own organizing idea. A suite may change the way the eye moves, the way a value is represented or the way the scene itself frames the controls. Keep placements that help the player. If you want to compare alternatives, try them over the same scene with the busiest roster and the quietest layout. Use [existing compositions](#optional-composition-studies) when a particular problem needs an example.

## Give related components different jobs

Family resemblance can come from how components move, use space or handle type. A recurring motif is another option. Vary the reading order to suit the task. Preserve shared meanings such as victim colors, threat states and the point of aim. Treat the examples below as prompts for testing, not mandatory motifs.

| Component | What the player needs | Useful stress case |
| --- | --- | --- |
| Kill feed | Scan who used which weapon against whom | Mix self and teammate kills, long names, melee and missing weapons. Check alignment across four rows with and without headshots. |
| Personal announcement | Recognize the victim and the outcome in one glance | Let a newer teammate event precede the local kill. Replay rapid replacement, Witch and missing portraits. Keep the subject readable while secondary details move. |
| Crosshair and ammo gauge | Keep a precise aim point and judge remaining shots peripherally | Compare empty, one shot, full, temporary extra rounds and unknown capacity. Check odd screen dimensions, overlapping independent sights and an unobstructed center. |
| Roster and counters | Locate a teammate or threat without searching again | Pair the busiest roster with a corner map, then hide teammates or one component. Check the released space and surrounding labels. |

For motion, compare first visible, settled, last visible and expired frames at actual scale. Include the full path of moving artwork in the layout budget. A panel can fit at rest and collide on entry. Use the event age for a short self-contained effect. Keep any borrowed label or portrait binding inside its valid paint lifetime. Verify that animation does not trigger an atlas upload every frame.

## Aim and curved gauges

Start with the sight, the player's preferred side and the space around the weapon. Position, curvature and direction of depletion are independent. For a gauge intended to hug the sight, its concave side should face the aim point. Moving a left arc to the right without changing its curvature can make it face away. A different visual idea can use a horizontal meter, a free curve or another form entirely.

In [BLOOM](../../../../src/skeeto/core/hud/suites/bloom/skeeto_bloom_art.cpp), `stem` takes the right branch of a circle about the sight. In design units, `x = sqrt(r² − y²) − gaugeOffset` converts the circle to the local mask column. The middle sits farther right than both ends. [verticalGauge](../../../../src/skeeto/core/hud/suites/common/skeeto_suite_canvas.cpp) uses the same curve at the rounded crop row so the star follows the vein, including the minimum visible last round. A mirrored design needs to account for the trim and pointer offset as well.

At native size, compare full, half, one shot and empty on an odd viewport and at fractional scale. Watch the tip and fill boundary together as the weapon fires. Check that the actual sight stays clear and that the gauge can stand alone when the suite crosshair is off.

## Visual emphasis

- **Choose a recognizable element.** A gauge, illustration, type treatment or distinctive use of empty space can carry the theme. Echo it selectively in secondary details. Check whether a repeated effect around every portrait pulls attention away from the one teammate who needs help.
- **Judge the quiet and urgent versions together.** Compare full health and a full magazine with recent damage, low ammo and a teammate being revived. Keep the live value immediate. Let a short trail show only the loss. Give urgency a second cue such as a shorter arc, a changed outline or a status label. Check the return to calm after healing or reloading.
- **Refine at play size.** If the layout works, first try adjusting type weight, spacing, silhouette and contrast. For a glowing health rail, dim the halo and check that the fill edge, temporary segment and remaining track still read against both sky and shadow. Give the active item a clear shape or position even when the icon is missing.
- **Make crowding reversible.** `PaintFrame` calls `squad` first even with zero teammates. Establish shared positions there before any early return. VESPER uses `widgets::corners` to convert the minimap bounds to layout units. When even the tightest roster cannot fit, the whole chapter block moves above the feed. Shrink the map again and check that both groups reclaim the gap.
- **Avoid dark seams on bright maps.** Two 40% black layers overlap at 64% effective opacity. Give the visible group one backdrop or shape the masks so the edges meet cleanly. RELAY sizes a single header by enabled rows so a wrapped title leaves the outer edges still. For stacked readouts, `widgets::cornerShade` paints once on the first visible line. Toggle each row alone, together and off, then check the death camera without personal vitals.

## Choose a medium for each element

| Visual need | Technique to consider | What to check |
| --- | --- | --- |
| Recognizable portrait or detailed illustration | Reuse an existing game texture or author a raster asset. Consider embedding fixed artwork in the DLL when it simplifies distribution. | Availability, ownership, aspect ratio, transparent edges, decode cost and a missing-art state |
| Distinctive numbers, emblems or short fixed legends | Draw outlines once at display size. Give digits a stable advance and leave holes open at the smallest scale. | Compare 1, 8, 00 and the widest value. Check tiny icons by silhouette in one color. |
| Names, translated text and workshop titles | Keep text live. Measure with the actual font and available pixels. | Reflow or page long titles without splitting surrogate pairs. Invalidate cached breaks on text, font or width changes. |
| Moving fills, glints or damage trails | Animate a crop, tint, opacity or position over cached art. Reserve a changing pixel buffer for effects that need it. | Check empty, partial and full states, interruption, identity change and reset. Bound upload and draw costs. |

## Using the shared suite atlas

Keep a suite's layout and art in `src/skeeto/core/hud/suites/<name>/`. See [adding a suite](../../../../src/skeeto/core/DOMAIN_LAYOUT.md#hud-suites) and `hud/suites/common/` for the shared atlas, drawing and paint order. Standalone HUD readouts have a separate renderer in `hud/shared/skeeto_hud_finish.cpp`.

- **Crisp edges.** In this procedural path, point sampling can undo the benefits of a high-resolution source. Derive physical sizes from the viewport, pack sharp assets at those sizes with gutters and draw them 1:1. Stretch soft gradients separately. In `blit`, the half-texel correction belongs to this UV mapping. Check another renderer's sampling before carrying it over. Round the crop and screen displacement together as in `stamp`.
- **Mask quality.** `Figures` averages supersampled alpha. `Finishes` computes coverage directly. Keep white RGB even under transparent pixels in tintable masks. Use source-over for overlapping solids and source-copy for transparent cutouts.
- **Full-color stamps.** In `skeeto_suite_plates.h`, `Plate::at` fits and clips each drawing to its own atlas region and restores source-over. `plates::pigment` already accounts for GDI+ writing BGRA into the RGBA buffer. Check a saturated red and blue detail together for swapped channels or bleed into adjacent stamps.
- **Resource lifetime.** Follow `Pack`, `Bake`, `Upload` and `Acquire`. The shared atlas depends on the active suite, Surface identity, UI epoch and scale. Texture IDs cannot grow after upload, so each storage size has its own ID. Switch suites at the same resolution to catch stale regions. After adding art, sweep the supported scales. Rounding can break packing between common resolutions. Measure rebuilds separately from steady drawing.
- **Shared artwork.** Trace each stamp to all consumers before redesigning it. An infection counter and a kill announcement may need different silhouettes even when both refer to Witch. Preserve unrelated portraits, thresholds and animation.

## Component ownership and player state

Use the existing suites to check coverage. Trace selection through `HudSuite`, `HudSuiteMask` and `HudSuitePartEnabled`. Switch A → B → A with different component settings, then save and reload. The special infected kill streak, chapter statistics and TAB retain their own presentation. Keep both standalone interaction style selections intact when changing suites.

**Interaction progress.** What can the player read while aiming, and what can they recognize over a moving teammate at a distance? Give the two views their own composition. Try a gesture that naturally measures progress in this world. A clock can orbit, a drink can fill, a flower can travel along a branch. Invent another approach if it reads better. Let the actual interaction drive completion and cancellation. A decorative animation should never suggest that an interrupted action finished.

The existing pairs live in each suite’s `*_interaction.cpp` with the shared drawing path in `hud/interaction/`. Check the independent `HudPartInteraction` and `HudPartWorldInteraction` switches, including when only one overrides a standalone HUD. Test the first and last moments, a two-digit timer, a moving marker passing under the digits, and two nearby teammates with nameplates. Inspect both bright and dark scenes at the actual display size.

Design a speaking indicator for every suite. Use `survivorLabel` on the local survivor and teammates, including compact and idle layouts. Give `SuiteArt::voice` an original silhouette in two 30 × 22 design-unit frames. A small change in the wings, stamp, rays or signal can express activity while the microphone stays easy to identify. Check the negative space at 720p. Keep the name anchored when it fits, reserve the icon inside the name budget and leave health, items and status clear.

The independent `HudPartVoice` flag defaults on under the suite switch. Use the shared Paint snapshot and the verified idle owner. Do not require the standalone voice HUD or sample microphone input. Check silence, push-to-talk, automatic voice threshold expiry, several speakers, an idle owner, a recycled slot, self-only, disabled and suite changes. Silence must restore the full name width. Talking must never rebuild the atlas.

Trace `HudSuitesWanted`, `HudSuitesBegin`, `HudSuitesPaint`, `HudSuitesReplacingStock`, `HudSuitesReplacingWeapon` and `HudSuitesReset` through the host and stock HUD. Only suppress matching stock information when the replacement can present it.

- **Subject changes.** On survivor death the local slot can disappear. Drop personal vitals and loadout while retaining the roster, mission and enabled statistics. Test the transition back to play. Check an idle owner's bot, takeover, ordinary spectators, post-mission quiet, missing textures and map changes separately. Reset damage trails when a slot changes owner or health capacity.
- **Consistent values.** Compare the digits, filled region, temporary segment, pill indicator, overhead display and TAB for the same survivor. Follow `TeamHudSampleHealthBuffer` in [the team HUD](../../../../src/skeeto/core/hud/team/skeeto_team_hud.cpp). A full heal can leave temporary health behind. With 100 solid and 28 temporary, a known maximum of 100 gives 100 and a maximum of 140 gives 128. Preserve solid health above 100. An unknown maximum cannot justify discarding temporary health. Keep this policy in the shared snapshot.

For optional components, follow `HudSuitePartEnabled` in `settings/skeeto_hud_gate_settings.h` to each producer. For example, `HudSuitesNeedKillFeed` keeps events available for either the list or the announcement. Test each alone, both and neither, including any other consumer outside the suite. Reuse data without coupling visibility.

## Check the preview against the renderer

1. **Match the reported state.** Recreate the relevant names, health split, inventory, scale and optional panels. If a screenshot shows colored numbers and black bars, inspect the shared bar textures before changing the palette.
2. **Separate geometry from color.** [The recording Surface test](../../../../tools/tests/test_hud_suites.py) checks layout, switches and selected atlas pixels. An unchanged draw stream can still render black bars if a white mask contains only alpha over black RGB. Check visible texels including antialiased edges. Use `python tools/tests/test_hud_suite_draws.py --capture DIR` before and after on the same machine to compare calls and atlas hashes. The golden covers calls, while font and GDI+ differences can affect atlas hashes. Use `--update` only after reviewing intended changes and checking unaffected suites.
3. **Replay the actual blend.** Multiply uploaded RGB by the draw tint and combine texture alpha with draw opacity. Replacing RGB with a flat preview color hides the black-mask failure. Preserve crop, mirroring, sampling and draw order. Inspect at 1:1 on light and dark backgrounds. Label mock scenes, substitute fonts, portraits and icons.
4. **Report what was verified.** Run `python tools/tests/test_hud_suites.py` and `test_hud_suite_draws.py` for suite rendering, `python tools/tests/test_temp_health.py` for health semantics and `python tools/tests/test_hud_settings_roundtrip.py` for persistence as relevant. Distinguish a concept, an offline replay and an in-game capture. Only live observation can establish readability in motion and interference with other active HUDs.

## Optional composition studies

Each row shows a particular layout problem and one solution. A new suite can take a completely different direction. For timing and interaction see [art direction and motion](theme-motion.md).

| Existing suite | What organizes the screen | What to learn from it |
| --- | --- | --- |
| SIGNAL | Health and squad on the lower left, weapon information on the lower right | Two stable groups let the player learn where to glance for each task. |
| DEAD PRINT | A roster along the top, health and ammo flanking a moth, equipment fanned into a hand | An illustration can separate readings. The lift of a selected card makes the active slot legible even without color. |
| ORBIT | Paired health arcs overhead, ammo dial at lower left, teammates down the right | A changing arc gives a quick estimate. The number inside gives precision. Both should report the same state. |
| KOI | A ripple at the upper left, an equipment scroll on the right and a low horizontal roster | Keep a clear space for temporary messages above the actual roster, including when the player hides it. |
| VESPER | Two wings grow outward from a central health reading | Crop each health segment in physical pixels before mirroring. Both wings should advance equally even at fractional scale. |
| SODA | A mascot and hearts at top left, keycaps along the bottom | Let the roster wrap from one row to two. Place the announcement above the current rows and return it to the lower edge when the roster disappears. |
| RELAY | Two scopes and five switches share a console | A bright moving crop over a dim, fixed ECG trace suggests a live instrument. Wrap the tail across the seam and keep the reading still. |
| REGALIA | A peacock fan at lower left, squad gallery in the middle, stepped inventory on the right | Animate the sheen across the feathers while the health digits stay still. Reserve space for both corners before choosing how many cards fit in the gallery. |
| RUSH | Health inside a racing dial, a numbered team column and a low gear strip | Convert health to an angle before cropping the semicircle. Check both endpoints and the boundary between permanent and temporary health. |
| BLOOM | A central flower separates health from ammo, with teammates and gear at opposite edges | Reuse a small set of full-color petals and branches at their native size. If a large minimap crowds the equipment, stagger the sockets and verify all five selected positions. |
