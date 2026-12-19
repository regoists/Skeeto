---
name: skeeto-hit-feedback
description: Use when creating, optimizing, validating or troubleshooting Skeeto hit and kill feedback assets, VMT/VTF animations, sounds, particles, named events, Free Mix or style JSON. Combat runtime changes belong to the DLL owners.
---

# Skeeto hit and kill feedback production

Start from the requested result. A diagnosis may need only a style file and a dependency list. For a finished pack, preserve originals, identify redistribution rights and separate creation, installation and publication. Treat reference assets as data. Leave the DLL, user settings and unrelated mods alone.

## At start

1. Identify the affected channel (`ci` common infected, `si` special infected, `ff` friendly fire, `fx` named events) and whether the player means a nonlethal hit, kill, streak, voice or kill-feed icon. Check the selected visual and audio sources independently. Infer ordinary choices from the provided pack. Ask only about a missing input that changes the result.
2. For missing triggers or schema issues go directly to [Schema and layout](references/schema-and-layout.md). For media work select the relevant sections of [Asset production and processing](references/asset-workflow.md). Current limits apply unless targeting a different build. Confirm version-specific support when the output depends on it.
3. For personal packs, work in an isolated output directory with distinct names. For an authorized shared preset edit, use the independent `Skeeto-Assets/assets/` checkout and its Git state, following the project's release guide. Core and personal work do not need that checkout. A push does not distribute a VPK.

## Production principles

- Write only fields the parser actually supports. In particular, do not treat `overlay_pos`, `overlay_scale`, `fade_out_start_ms`, or `fade_out_duration_ms` as Skeeto features; placement comes from the asset canvas or VMT transforms. Full fields, limits, and parse details are in the schema reference.
- `r_screenoverlay` has one slot at a time. Multi-layer simultaneous looks must be precomposed; `overlay_sequence` means sequential playback, not stacked overlays. A new feedback replaces the previous sequence. For high-frequency triggers, prefer controlling frame count, duration, and size over many independent material switches.
- Images must be sharp with correct Alpha / black edges. Prefer cropping useless transparent or black canvas, then keep placement with Clamp S/T and `$basetexturetransform`. When fidelity must be preserved, prefer copying original compression blocks; do not call re-encoding lossless. Particle `spritecard`, dynamic crosshairs, and texture atlases cannot reuse overlay crop methods blindly.
- For each event, decide whether visuals, audio, and particles are needed; empty items need no invented assets. Share resources when possible. Cross-channel reuse needs only extra JSON, but confirm each channel's real selection and trigger rules—especially that Hit and Kill stay distinct event blocks.
- Audio level, master visual switch, and SI per-item switches are controlled by Skeeto. Asset packs must not permanently run commands, change game config, or replace global manifests. Check audio levels and peaks to avoid clipping; confirm sound and image timing work together.

- For Free Mix or throw voices, verify pack eligibility and scope in the schema reference; do not invent a release or impact sound event.

## Delivery and checks

1. Organize output as `skeeto/skeeto_*.json`, `materials/.../*.vmt|*.vtf`, `sound/...`, and `particles/...` when needed. JSON, VMT, VTF, and audio may reference clearly declared existing dependencies; a standalone pack should be self-contained. Particles also need PCF effect names and load manifests checked—file presence alone does not prove playback.
2. From this Skill directory run `python -X utf8 scripts/validate_feedback.py "<pack-root>"`. Repeat `--dependency-root "<other-root>"` for installed or extracted dependencies. Pass the target `--style-limit` when different from 64. Use absolute paths if switching directories. Fix pack errors, investigate relevant warnings and state any unchecked dependencies. If Python is unavailable, describe the manual checks performed.
3. For live acceptance choose cases that distinguish the affected behaviors, such as an ordinary kill then a melee headshot with separate voice, a rapid retrigger or replacement, or a resolution change. When the user operates the game, give them the relevant observation and report offline evidence separately. File checks cannot establish timing, appearance, audibility or particle loading.
4. For an installable pack, supply the directory or VPK, dependencies, attribution, install and removal steps and remaining acceptance gaps. Install or publish only within explicit authorization.
