# HUD suites and custom artwork

Use SIGNAL as a working example of how to deliver an art direction in Source. Start a new suite by deciding what players should recognize in peripheral vision and what they can read at leisure. Sketch the quiet state and the most crowded moment over gameplay. Choose the layout, type, materials, motion and even the rendering path for that idea. A fixed composition that adapts to the viewport can be a good fit. Independent positioning, a particular palette, angular cuts and a texture atlas are all optional.

## Choose a medium for each element

| Visual need | Technique to consider | What to check |
| --- | --- | --- |
| Recognizable portrait or detailed illustration | Reuse an existing game texture or author a raster asset. Consider embedding fixed artwork in the DLL when it simplifies distribution. | Availability, ownership, aspect ratio, transparent edges, decode cost and a missing-art state |
| Distinctive numbers, emblems or short fixed legends | Draw outlines once at display size. Give digits a stable advance and leave holes open at the smallest scale. | Compare 1, 8, 00 and the widest value. Check tiny icons by silhouette in one color. |
| Names, translated text and workshop titles | Keep text live. Measure with the actual font and available pixels. | Reflow or page long titles without splitting surrogate pairs. Invalidate cached breaks on text, font or width changes. |
| Moving fills, glints or damage trails | Animate a crop, tint, opacity or position over cached art. Reserve a changing pixel buffer for effects that need it. | Check empty, partial and full states, interruption, identity change and reset. Bound upload and draw costs. |

Pick techniques independently. For example, a hand-painted suite could use illustrated plates, live names and cropped masks without adopting SIGNAL's digit face or its layout.

## When using the SIGNAL Surface path

Read `src/skeeto/core/hud/signal/skeeto_signal_art.{h,cpp}` for artwork and `skeeto_signal_hud.cpp` beside it for composition. Surface submits the finished regions. The shapes can come from paths, pixel coverage functions or authored textures.

- **Crisp edges.** In this procedural path, point sampling can undo the benefits of a high-resolution source. Derive physical sizes from the viewport, pack sharp assets at those sizes with gutters and draw them 1:1. Stretch soft gradients separately. In `blit`, the half-texel correction belongs to this UV mapping. Check another renderer's sampling before carrying it over. Round the crop and screen displacement together as in `stamp`.
- **Mask quality.** `Figures` reuses a supersampled tile and averages alpha into the final size. `Finishes` computes edge coverage directly. White RGB beneath transparent pixels keeps tintable masks clean. For overlapping antialiased solids, source-over avoids seams from replacing an opaque pixel with partial alpha. Use source-copy for transparent cutouts and restore the next pass's compositing mode. Check channel order when adding full color to a grayscale path.
- **Resource lifetime.** Follow `Pack`, `Bake`, `Upload` and `Acquire`. Reuse completed art across frames. SIGNAL keys it by Surface identity, UI epoch and scale, with separate texture IDs for different storage sizes because these IDs cannot grow after upload. Verify packing across supported scales and measure rebuilds separately from steady drawing.
- **Shared artwork.** Trace each stamp to all consumers before redesigning it. An infection counter and a kill announcement may need different silhouettes even when both refer to Witch. Preserve unrelated portraits, thresholds and animation.

## Keep presentation independent of data

Trace `SignalHudWanted`, `SignalHudBegin`, `SignalHudPaint`, `SignalHudReplacingStock` and `SignalHudReset` through the host and stock HUD. Distinguish user intent, a valid subject, available resources and successful drawing. Only suppress matching stock information when the replacement can present it. Check the idle owner's bot, takeover, ordinary spectators, death, missing textures and map changes. Other custom HUDs can coexist.

For optional components, follow `SignalEnabled` in `settings/skeeto_hud_gate_settings.h` to each producer. For example, `SignalHudNeedsKillFeed` keeps events available for either the list or the announcement. Test each alone, both and neither, including any other consumer outside the suite. Reuse data without coupling visibility.

## Inspect actual pixels

`python tools/tests/test_signal_hud.py` runs the renderer against a recording Surface. For visual iteration, inspect the RGBA regions from the fixture's upload callback at their native sizes on contrasting backgrounds. Enlarging a crop helps diagnose seams. Return to 1:1 to judge weight and legibility. Verify bright and dark scenes, motion and interference with other UI in game when available. A successful fixture cannot establish those results.
