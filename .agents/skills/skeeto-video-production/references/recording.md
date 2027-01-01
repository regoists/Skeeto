# Recording Skeeto

## Capture the player's view

Use the player's usual Steam or launcher session, arguments, load order and enabled content. Leave unrelated HUDs, graphics, sound and bindings as found. A plugin on disk tells you little about what is active. Respect the player's normal differences between the main menu and gameplay, including how they handle ReShade. Verify the appearance before toggling anything. Do not assume an old hotkey still has the same effect.

Use the controls in scope for the demonstration. Follow any explicit permission to restage or reset the setup. Otherwise solve clutter with timing, placement, light, angle or a detail from a real frame. Avoid launch overrides such as `-noworkshop` or `-hide_neko`, curated add-on lists and silent platform changes. If a conflict remains, continue with unaffected material and describe what would need to change before going beyond the brief.

Select the intended window and audio sources before recording. Exclude private chats, unrelated apps and microphone input outside the brief. Before recording a batch, try a passage likely to expose a problem. Compare the saved file with live play at native size and at the audience's viewing size.

| Symptom | How to separate causes |
| --- | --- |
| An overlay, crosshair or cursor disappears or doubles | Compare the game, preview and file through the actual transition. A window capture can miss a separate layer. Try another source or composite the real layers once. Check whether the game draws its own pointer. |
| Menu lettering blooms or small colored numbers break up | Compare bright menus and busy gameplay before and after encoding. Check the effect state, capture range, scaling and chroma conversion where the first visible difference appears. |
| A moving shot judders despite a high reported frame rate | Step through a smooth turn in the recording. Inspect unique motion and pacing. Reduce recorder load or use a sustainable capture rate before changing the player's game. |
| A background will appear inside another recording | Inspect the clean source first, including its edges and any loop seam. Record the real feature playing it. A one-frame notification can repeat through every later theme. |

Choose the recorder by the result. OBS, NVIDIA recording and a window-targeted FFmpeg pipeline are options. Use the pilot's byte rate to estimate space for a long shoot. Preserve system volume and mute state. Check the saved frames for notifications, friend lists and private server details. A different source, framing or pickup can save a shot. Never reconstruct missing game feedback in post.

## Give the editor choices

Look for a quiet patch behind the thing that has to read, even in a noisy fight. An action moving toward the relevant corner can draw the eye there. If the product is a sound, scout for a gap in competing voices, music or gunfire. Pick the site for the subject.

- **A fleeting effect.** Roll through anticipation, trigger and aftermath. Review the visible or audible result before breaking down the setup. A take with a sharp prompt can still miss the successful action. If the result comes late, give it more tail.
- **A menu operation.** Capture the starting context, choice, apply state and the result in use. Let the pointer rest clear of text. Reopen if persistence matters. A control demonstration may need a different angle or sound recording from the result.
- **A range of looks.** Matching the camera and action helps comparisons. A setting chosen for each look can better express character. Choose by purpose. See [matching repeated actions](matched-cuts.md) when continuity matters.
- **A mechanical claim.** Match map, route, loadout, event, timing and other relevant variables. Record the conditions that affect the conclusion, including bot involvement or local staging. Distinguish tests from dramatization.

Record useful alternatives where they change the edit, such as a different outcome, a held reaction, a clean view of the target or isolated sound. A concise take note might say “prompt visible, blade hidden” or “both cues clear, cut before the console opens”. A label like “feature on” cannot tell an editor which take works. After a promising passage, try it in context while pickups are cheap.

## Direct repeatable actions when useful

Follow the [live guide](../../../../docs/agent-guides/l4d2-live-verification-and-ui.md) for focus, input and interruptions. Use scripted staging only in an authorized private local session. Never drive the player's online match or send input while the player is in control.

- Separate setup from the demonstration. Local commands can reset the camera, bots, loadout and event. Use the actual input path for the action being explained. Read current binds, labels and page state. A prepared setting cannot prove that a click worked.
- Check foreground process, window and expected screen before input and during holds. Track synthetic downs, pair them with releases and handle interruption. On focus loss or user intervention stop the sequence, clear owned holds safely and verify control before resuming. Never replay queued keys into another window.
- For a repeatable pan, normalize elapsed time to `t` from 0 to 1. One useful curve is `u = (1-k)*t + k*t*t*(3-2*t)`, where `k` ranges from linear at 0 to smoothstep at 1. Send `round(total_delta*u) - already_sent` each tick to avoid accumulating rounding error. Calibrate with the current sensitivity and verify the end view.
- Wait for an observed transition before cueing motion. Use a monotonic clock within a settled take. Leave room for the cut on either side. Keep input cues distinct from visible events. After an interruption, recheck the actual game state and resume with the missing take.

## Keep the shoot recoverable

Keep native sources and the minimum notes needed to resume. For repeatable setups, a camera reference frame, map, subject settings and a useful action cue often suffice. Give pickups distinct names. With separate audio and markers, define time zero against the first video frame and note any correction already applied. Embedded tracks and an editor's markers work too.

On wrap, restore only what filming changed unless the player directed otherwise. Check the affected values and held inputs. Respect intervening user changes. Remove your temporary shooting files from the game. Leave the user's session and unrelated files alone. Preserve the originals for [editing](editing.md).
