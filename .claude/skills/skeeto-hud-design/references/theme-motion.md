# Art direction and motion across Skeeto

Use this reference to invent a theme, translate a favorite design to another surface, or refine an animation. For a single blurry digit start with [the affected pixels](design-map.md#diagnose-a-soft-readout).

## Explore the brief

What should opening this menu feel like? What changes when a teammate falls or the last round leaves the magazine? A motion can communicate weight, speed, fragility or intent. A still composition can create equal tension through scale and spacing. Follow the idea that serves the scene. Skip the exercises and examples below when you already have a stronger direction.

If a design feels generic, try changing one of its relationships. A value might shape its own container. A selection might alter the surrounding illustration. A transition could leave one familiar landmark still while everything around it changes. Keep a clear reading and a predictable action throughout.

## Adapt the idea to the surface

The surfaces offer different opportunities. Use whichever examples address your problem.

- **Main menu.** A wide illustration has time to be explored. Frame the user's background and leave room for edited layouts and flyouts. [Motion::Stamp](../../../../src/skeeto/core/ui_main/skeeto_mainui_skin.cpp) crops the destination and the matching texture coordinates together, including mirrored artwork. A drifting petal should disappear at the edge of its banner without squeezing or bleeding into the next control.
- **ESC menu.** Keep the path back to the game obvious. A detailed frame can leave a quiet space for the actions. [IllustratedSides](../../../../src/skeeto/core/ui_esc/skeeto_esc_skin.cpp) extends the edges when the aspect ratio changes so the ornaments keep their proportions. Test the editor canvas and the live pause layout separately.
- **Numbered Skeeto menu.** Even a compact header, a key shape or a focus treatment can carry a theme. [StampPanel](../../../../src/skeeto/core/menu/shell/art/skeeto_menu_art.cpp) stretches a quiet strip between detailed ends. Bake small symbols at the actual scale and font height. Check search, a short submenu and a long translated page.
- **Combat HUD.** Spend detail where it carries a reading. Keep the aim point fixed. Let a selected slot lift, a microphone change shape or an urgent rail catch light. Reserve the largest transient gesture for the event a player needs to notice. See [suite composition](hud-suites.md#find-a-distinct-composition).

## Give each movement a cause and an end

**Choose a clock.** Use page or focus age for entry and selection, event age for a kill, and the existing frame time for ambient movement. Derive the pose from elapsed time so the duration survives a frame drop. Keep the actual value current. A damage trail can linger behind it. Check replacement halfway through the effect and expiry on a later frame.

**Direct attention.** Draw the complete resting state first. [MenuChrome](../../../../src/skeeto/core/menu/shell/skeeto_menu_chrome.cpp) staggers row ornaments by 32 ms while every label and shortcut is already available. A quick accent, a hold and a quiet interval can feel more deliberate than a perpetual sweep. Try opening a submenu immediately or changing focus twice during the first pass.

**Shape a loop.** For a glint, let `t` run from 0 to 1 and use `4t(1−t)` for a soft rise and fall. For a drifting petal, vary the phase and period, narrow the silhouette as it turns and fade before wrapping. For an instrument, crop the bright section over a stationary trace. Inspect the last and first frames together. Render a composed still when the surface's motion control is off.

**Preserve the artwork at play size.** Separate stationary illustration, moving fragments and live text. Reuse atlas regions for position, crop, reflection and tint. Round the origin once and retain the native width and height for a translating stamp, as in [widgets::oriented](../../../../src/skeeto/core/hud/suites/common/skeeto_suite_widgets.h). Independently rounded edges can make a small moving icon pulse by one pixel. Measure first upload separately from steady drawing. Keep work bounded even with every row visible.

## Check the result in context

- Replay the first frame, peak, rest, interruption and wrap or expiry at actual display size. Pair a bright outdoor scene with a dark interior. Compare an unobstructed menu with a flyout and a quiet HUD with simultaneous damage, speech and a kill. Look for disappearing focus, jumps in width, crossed shadows and moving artwork that covers a reading.
- Mix unlike themes. The numbered menu owns `ui_menu_theme` and keeps it on settings reset. ESC owns `escmenu_theme`. The main menu reads `theme` from its layout and uses `kMainUiDefaultTheme` for a fresh layout and editor reset. Check missing keys, an explicitly saved older choice, preview cancellation, apply and reload when changing defaults. Check each supported motion switch independently.
- Use [the menu checks](module-profiles.md#menu-artwork) or [the suite replay checks](hud-suites.md#check-the-preview-against-the-renderer) for the surface touched. A draw hash can flag a change in recorded calls. To judge rhythm, show a short sequence or a playable preview when useful. Label simulated assets and distinguish an offline replay from in-game footage.

## Optional studies from Skeeto

Each row follows one idea across surfaces. Timings describe individual effects. Pick timing by watching the result in its own context.

| Family | What anchors a still frame | What moves and why | What remains quiet |
| --- | --- | --- | --- |
| REGALIA · 鎏金 | A radial peacock fan in combat, an engraved crest above the menu | [Menu glints](../../../../src/skeeto/core/ui_main/art/skeeto_mainui_regalia.cpp) pick out the engraved points in sequence. A [HUD reflection](../../../../src/skeeto/core/hud/suites/regalia/skeeto_regalia_layout.cpp) traces the rim for 1.49 seconds, then rests for over four. The moving light describes the metal. | The health reading stays centered. The squad has a separate gallery. |
| RUSH · 疾驰 | A racing dial, sloped edges, a raised active gear | [Short streaks](../../../../src/skeeto/core/menu/shell/art/skeeto_menu_rush.cpp) draw the eye along an option. The [dashboard](../../../../src/skeeto/core/hud/suites/rush/skeeto_rush_layout.cpp) translates health into a dial and uses a shallow gauge below the sight. | Labels and inputs are ready immediately. The dial follows the live value even during a flash. |
| BLOOM · 花信 | A branch frames the menu, a flower separates two readings, a split petal becomes an ammo mark | [Petals in the pause menu](../../../../src/skeeto/core/ui_esc/art/skeeto_esc_bloom.cpp) drift at different rates and turn edge-on. A [personal announcement](../../../../src/skeeto/core/hud/suites/bloom/skeeto_bloom_layout.cpp) borrows that movement for one brief event. | Open space protects the action list, aim point and digits. |

If several concepts feel interchangeable, try covering the name and desaturating a thumbnail. What survives? Another useful experiment is to exchange their animations in your head. If the motion fits every theme equally well, try letting it follow a feature of the illustration, reveal a material or respond to a specific action. Keep a familiar control where muscle memory matters.
