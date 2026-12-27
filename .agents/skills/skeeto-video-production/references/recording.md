# Directing a Skeeto shoot

## One short pilot before the batch

1. Start from the player's usual Steam or launcher session with their existing arguments and load order. Record the build, map, mode, target feature values and recognizable signs of the daily setup in private production notes. Avoid collecting the entire profile or personal server list.
2. Leave the user's Workshop and loose files, L4N, other platforms, materials, companion HUDs, key binds, audio and video settings alone. Do not introduce launch overrides such as `-noworkshop` or `-hide_neko`, replace assets, curate a subset of add-ons, or clean up the screen by turning off unrelated controls. Never assume that installed means enabled.
3. Record a short action with an easy sync point, such as a reload and one shot, then open the relevant menu. Review the **file** at native size. Compare the weapon or character skin, map, overlays, menu, cursor and sound with the live view. Check motion for repeated frames and type for color fringes. Check a second point near the end for audio drift.
4. If a layered crosshair or platform overlay is missing only in the file, try a compatible window or composite source. A region capture should include just the game and the intended layers. Keep personal notifications, desktop apps, chats and private server details out of the footage. Reframe or retake first. Do not draw a missing HUD in post. If the game itself looks wrong, investigate the launch path and load order before filming more.
5. When a conflict survives the pilot, keep the normal setup. Change the scene, action or capture method. Report the concrete problem before proposing an exception. Rehearse the other shots in the meantime.

## Picking a shot

| What needs to read | Direct the shot | Check the recording |
| --- | --- | --- |
| A HUD in a busy fight | Face a contrasting background, turn through the light and fire a short burst. | A player can follow the health or ammo change at full frame. Show one real detail crop if helpful. |
| A menu path | Start in gameplay, open the menu, hover, select, hold for the transition, exit back to the effect. | The selected row, cursor and changed setting all appear. Verify saved state only if claiming persistence. |
| Different visual themes | Repeat a move with the same spawn, weapon, camera and cue. Also take a longer shot in a location that suits each theme. | A match cut preserves direction. A longer example gives the viewer time to read the design. |
| A mechanic | Hold position, map, equipment, enemy, damage, speed, camera and timing constant. Vary the requested control. | Both takes show the same trigger. Identify any secondary variable, local-server staging and bot involvement. |

Use the map as production design. The 2.3 film paired neon with ORBIT, a sunset bridge with BLOOM and a stock car with RUSH. Choose new locations from the player's enabled content to suit the next brief. Look for a quiet patch **behind** the relevant HUD and motion elsewhere. A wider shot gives the viewer the location of a later close-up.

## How to direct repeatable movement

Use the [live guide](../../../../docs/agent-guides/l4d2-live-verification-and-ui.md) for access, focus and real input. Run scripted staging only in an authorized private local session. Never drive the player's online match or send input while the player is in control.

- Separate the setup from the demonstration. Local map commands can reset the camera, bots, loadout and event. Use the real keyboard and mouse path for the action being explained. Read current binds, menu labels and page state. Do not rely on an old numbered sequence or use a prepared setting to imply a click worked.
- For short repeatable takes a local controller can send held keys, mouse buttons and relative motion. Check the foreground process, window and expected screen before input and during holds. Track only synthetic downs, pair them with releases and handle interruption. On focus loss or user intervention stop the sequence, clear owned holds safely and verify control before resuming. Never replay queued keys into another window.
- For a pan, normalize elapsed time to `t` from 0 to 1. Blend a linear sweep and smoothstep with `u = (1-k)*t + k*t*t*(3-2*t)`. At each tick send `round(total_delta*u) - already_sent`. A late tick then catches up without accumulating rounding errors. Calibrate against the user's current sensitivity and verify the end view. Use a brisk linear middle for matched cuts and easing for a reveal.
- Wait for an observed transition before starting the action clock. Give the editor some room on both sides, often a second or two. Use elapsed time from a monotonic clock to cue actions inside a settled take. Mark the input and the visible response separately when timing matters. Retake a missed transition.
- For automation, keep launch and input logic separate from the shot list. A useful take reads like `establish view → start capture → ready → move → fire → release → settle → stop`. One bad take should cost one pickup.

## Capture and bookkeeping

Use the recorder that captures the complete pilot reliably. OBS, NVIDIA recording or a window-targeted FFmpeg pipeline can all work. The 2.3 session used FFmpeg Windows Graphics Capture targeting the game window, NVENC HEVC 4:4:4 at 2560×1440 and 60 fps, and separate 48 kHz stereo process audio. Use the actual resolution and sustained cadence of this session. If capture stutters, reduce the recorder's workload while keeping the player's game settings intact. Check available disk space with the pilot's byte rate.

Capture only intended game audio. Keep system volume and mute state intact. Avoid unrelated voice, microphone and desktop audio. Preserve the user's playback settings. When a track cannot be used in the edit, isolate it on the recording side, pick another take or leave that audio out.

Keep the working directory outside the game and repository. A simple roll has matching stems such as `bridge_02.mp4`, `bridge_02.wav` and `bridge_02.json`. Embedded audio and an editor's markers are equally valid. Define marker time zero at the first captured video frame, correct any clock offset once, and indicate whether audio is already aligned.

For the [shot list](../assets/shot-list.csv), record the file stem in `roll`. Give each take a distinct `mark_in` within that roll. Keep the ordered pairs of seconds and label, including repeated `mark_event` and `mark_out` labels. The two theme rows use these markers from the 2.3 shoot.

```json
{"file":"dialA","marks":[[2.388,"signal"],[4.439,"fire"],[8.688,"end"],[10.426,"dead_print"],[12.477,"fire"],[16.727,"end"]]}
```

Close out each group by restoring only the featured options that changed. Compare their actual values, check held inputs and verify the familiar setup still appears. Respect any user changes made in the meantime. Do not copy back a whole configuration, change launch options, or close someone else's game for cleanup. Keep the original capture and sidecars for [editing](editing.md).
