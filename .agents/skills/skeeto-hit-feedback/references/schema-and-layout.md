# Style JSON and directory reference

This page covers the format and limits needed to build asset packs. Loose JSON and `skeeto/skeeto_*.json` inside a VPK both work on current builds; after packing, still confirm the style appears in the menu.

When rebuilding the catalog, loose JSON is scanned first, then JSON under `GAME` is enumerated. For the same ID, a later-loaded style overrides an earlier one. So when debugging a loose file while a VPK with the same ID is still mounted, the result may be the VPK version. Use a unique ID or isolate the old pack, and confirm the real menu style after a full game restart—do not assume file edits hot-reload.

## Files and paths

```text
<pack-root>/skeeto/skeeto_<style-name>.json
<pack-root>/materials/skeeto/<author-or-style>/<frame>.vmt
<pack-root>/materials/skeeto/<author-or-style>/<frame>.vtf
<pack-root>/sound/skeeto/<author-or-style>/<sound>.mp3   # or .wav
<pack-root>/particles/<own-particle>.pcf                 # only when particles are needed
```

`overlay` / `overlay_sequence` write `skeeto/<author-or-style>/<frame>` without `materials/`, `.vmt`, or `.vtf`. The VMT `$basetexture` points at an existing VTF, also without prefix or extension. `sound` / `sounds` are relative to `sound/` and keep the extension. Always use `/`; prefer ASCII path names. Avoid `..`, absolute paths, and material names that collide with other packs. Official preset assets may be referenced without copying, but declare the dependency and minimum requirement. One VTF may serve multiple VMTs or channel JSON files.

## Top-level fields and events

| Field | Meaning |
| --- | --- |
| `id` | Required, up to 47 UTF-8 bytes. ASCII case is ignored across all channels. Keep published IDs stable. `off` disables feedback. Avoid `follow` for CI/SI because the independent voice selector interprets it as following the visual style. |
| `name` | Menu display name; at most 63 bytes (not 63 characters). Defaults to `id`. |
| `channel` | Required. Use `ci`, `si`, `ff` or `fx`. ASCII case is ignored. One JSON belongs to one channel. |
| `sort` | Menu sort order; smaller first. |
| `streak` | `enabled`, `wrap`, `priority`; write only when streak tiers are truly needed. `wrap=0` does not wrap. |
| `hit`, `kill`, `headshot`, `melee` | Ordinary event blocks. Only non-empty resources form an effective result. **Hit and kill are separate event blocks**—do not treat kill-feed icons or kill-only timing as Hit rules. |
| `streak_1` … `streak_10`, `streak_default` | Streak tiers. Missed tiers fall back to default, then to `kill`; `headshot` / `melee` override streak effects only when priority is **strictly higher**. |
| `melee_streak_2` … `melee_streak_10`, `melee_streak_default` | Optional CI/SI consecutive melee-kill effects. Omit them to keep existing behavior. |
| `hit_head` | Optional head-hit event for `ci` and `si`. Requires the default-off Head hit feedback switch. Uses the same resource fields as `hit` and falls back to `hit` when omitted or empty. |
| `grenade` | Optional blast-kill event for `ci` and `si`. It uses the existing kill tally and replaces the regular effect only at strictly higher priority. |
| Other top-level event objects | Named events. Mainly for existing `fx` trigger names (such as `skeet`, `crown`); inventing a new name does not invent a trigger. |

Count distinct IDs across all installed channels. For example, `Test` in `ci` and `test` in `si` collide. The validator rejects collisions in the pack and warns about overlapping dependencies. Check load order and rename the new style if necessary. Capacity defaults to 64, with 96, 128, 256 and 512 also available. Match the target setting and reload from the main menu. For older builds check the supported capacity before assuming a missing style is malformed.

For common infected, the death event must carry `infected_death.blast`. The common headshot route keeps its existing behavior. Special infected use the `DMG_BLAST` bit in `player_death.type` and retain separate image and sound sources. Explosive ammo and other blast sources can qualify. When the server omits the relevant flag, ordinary kill/streak feedback still applies. Existing packs can omit the block.

Use `hit_head` for a head hit and `headshot` for a confirmed headshot kill. Where authoritative hit data is available, it takes precedence. The client can estimate hits from local impacts on remote servers. SI estimates need attributed damage to the same target. Check the channel and hit switches and each selected visual or sound source separately. Nonlethal hits do not advance kill streaks.

### Optional melee streak tiers

CI and SI track consecutive melee kills separately. A melee headshot counts. A non-melee kill resets that channel, a nonlethal hit leaves it alone. From count two, try the exact `melee_streak_N` then `melee_streak_default` before ordinary `melee`. A candidate replaces the current winner only at strictly higher priority.

**CI headshot exception.** On the explicit CI headshot route, skip ordinary `melee` even as a fallback. Without a matching optional tier, an older pack keeps its headshot or regular kill/streak presentation. SI still permits ordinary `melee` to compete. An independently selected voice uses its own count and skips candidates without audio. Verify the picture and voice independently.

Optional tiers use `melee` fields and work with `streak.enabled` off. A positive `streak.wrap` cycles the tier lookup. Zero disables wrapping. With a timed window the next qualifying kill starts over after expiry and consecutive kills hold the highest effective tier. To check a new tier, compare two consecutive melee kills with a headshot in the sequence, then a non-melee kill and a fresh melee kill.

### Event-block fields

| Field | Limits and behavior |
| --- | --- |
| `overlay` | Single fullscreen overlay material path; at most 95 bytes. |
| `overlay_sequence` | 1–90 material paths, each at most 95 bytes; when present, preferred over a single `overlay`. |
| `overlay_step_ms` | Sequence interval; unset or 0 defaults to 40 ms; runtime clamps to 16–1000 ms and may shorten to fit a 5-second total window. Low FPS skips mid-frames that cannot keep up. |
| `overlay_ms` | Total display duration; 0/unset uses the event default; actual clamp 40–5000 ms; a sequence lasts at least through the last frame. `duration` and `overlay_duration` are aliases—use only one. Controls the overlay only, not particle lifetime. |
| `particle`, `particles` | Particle effect names; extra array at most 8 items, each at most 63 bytes, dispatched with the primary particle. Requires a loadable PCF/manifest. |
| `sound`, `sounds` | Paths relative to `sound/`; extra array at most 8 items, each at most 95 bytes. When `sounds` is set, one member (plus a non-empty `sound`) is chosen at random—**not played together**. |
| `priority` | Weight among same-event candidates. Ordinary `kill`/streak usually 10, `headshot` 100, `melee` 110; set for the intended override relationship—do not copy blindly. |
| `world` | `true` when the particle uses world coordinates; otherwise screen space. Named `fx` events dispatched through `FireFX` already place the primary particle at the victim's world coordinates. |

Lengths above are UTF-8 **bytes**. Named-event keys are at most 39 bytes and at most 24 keys. Unsupported JSON keys are skipped, so "file parses" does not mean a field takes effect. `overlay_pos`, `overlay_scale`, `fade_out_start_ms`, and `fade_out_duration_ms` are not parsed today—do not silently depend on them.

## Channel selection

- `ci` uses separate hit and kill events. Ordinary streaks and consecutive melee counts can differ.
- `si`: special-infected hit/kill and streaks. Current Skeeto may assemble effects with the selected `ci` style, especially under SI image/audio per-item switches; record both selections when testing so shared visuals are not misread as content of the `si` JSON.
- `ff`: friendly fire; current code picks `hit` when damage `<15` and `kill` when `>=15`—this does **not** mean a teammate was actually killed.
- `fx`: named special-operation events. Reuse only event names the current implementation calls; `particle` is the real effect name; `overlay` may be empty. `SpriteCard` particle materials are not screen overlays—do not put their VMT paths in `overlay`.

## Free Mix and throw callouts

Hit Feedback page 2 → Free Mix separates CI visuals, CI kill voice, SI visuals, and SI kill voice. Up/down changes category; left/right changes page. Use a matching `channel`. A voice-only pack needs no overlay, but must contain `sound` or `sounds` in `kill`, `headshot`, `melee`, `grenade`, or a supported streak tier to appear in the voice list. `hit`, `hit_head`, and throw callouts alone do not qualify it. Ordinary hit audio is not a separate Free Mix category.

Use **Follow visual pack** to take kill sounds from the selected visual style, or **Off** to mute the kill-voice channel. A selected voice style with no applicable kill sound can fall back to the visual style’s kill sound. Throw callouts instead preserve the game’s original line if replacement is unavailable.

For optional local-player throw callouts, add top-level `throw_molotov`, `throw_pipe`, or `throw_vomitjar` event objects to a `ci` style; use only `sound` and/or `sounds`. For example: `"throw_molotov": {"sound": "skeeto/my_voice/molotov.wav"}`. The three keys count towards the named-event limit. Select that CI kill-voice style (or follow the CI visual style that contains them), turn on master audio, set feedback volume above zero, and enable Throw voice replacement on Hit Feedback page 2, option 6 (off by default). Only your own spoken line is replaced, not teammates’ voices or the release, impact, or explosion sound. Omitted types or unavailable replacement audio retain the original line.

Hit Feedback page 1, option 4 selects Overlap (default) or Interrupt for feedback playback across triggers. This is a player setting, not a pack field; `sounds` still picks just one alternative per event. The JSON catalog limit and the Particle list limit are on page 3. Particle list tiers are 16 / 32 / 48 / 64 / 96 / 128 (default 32, applies on next launch); this counts loaded manifests, not effects per manifest.

## Minimal example

```json
{
  "id": "ci_example_author",
  "name": "Common · Example",
  "channel": "ci",
  "sort": 210,
  "streak": { "enabled": false, "wrap": 0 },
  "hit": {
    "priority": 0,
    "overlay": "skeeto/example_author/hit",
    "overlay_ms": 110,
    "sound": "skeeto/example_author/hit.mp3"
  },
  "kill": {
    "priority": 10,
    "overlay_sequence": [
      "skeeto/example_author/kill_00",
      "skeeto/example_author/kill_01"
    ],
    "overlay_step_ms": 40,
    "overlay_ms": 240,
    "sound": "skeeto/example_author/kill.mp3"
  }
}
```

To reuse the same look for special infected, write another JSON with a unique `id` and `channel: "si"`; material and sound paths may reuse existing files. Adjust `hit`, `kill`, and streak behavior as needed—do not mechanically copy every field.
