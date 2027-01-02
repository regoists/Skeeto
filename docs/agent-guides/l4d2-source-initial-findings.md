# L4D2 Source Initial Findings

Reviewed on 2026-12-06. Reference: `c6e36f88f0ce10ee115451060d56d3efe0b46c82`. Skeeto baseline: `dev` at `37d759b7`. This was a targeted static review; neither the reference nor Steam was run, and no crash dumps were re-examined. Skeeto paths and behaviors below refer to that baseline, not the current worktree.

## Snapshot coverage and version

- The shallow clone matches the remote main commit, passes Git object validation, and has a clean checkout. The main tree contains about 215 MB of tracked file content; the local clone occupies about 278 MB including Git, and its pack is about 54 MiB. Shallow history does not remove files from the checked-out commit.
- The checkout does **not** include the contents of `src/lib`. It is a separate submodule pinned at `3bd99127aac44bdfc7ad235840b7a8f47c285880`, and was intentionally not initialized. Other archives may bundle different files or use different compression; a reported archive size does not establish equivalence. The main tree is suitable for source reading, not a verified standalone build or a verified complete copy of the original archive.
- December 2026 is the mirror's publication period, not the original Valve build date. The snapshot lacks `steam.inf`; `src/engine/buildnum.cpp` computes a build number from the compiler date rather than identifying the original build. No authoritative original Steam BuildID or patch version was found in the snapshot. The local Steam install reports App 550, BuildID `26770911` and patch `2.2.4.3`; the build matches the November 24, 2026 public branch listed by [SteamDB](https://steamdb.info/app/550/depots/). Do not assume source-to-binary equivalence.

## 1. Reserve ammo: display width is not network width

- **Snapshot:** In `src/game/server/player.cpp:8370`, `SendProxy_SendLocalDataTable` selects the player who owns that data. The `DT_LocalPlayerExclusive` table declares `m_iAmmo` as 10-bit unsigned elements at line 8402 and is attached through that proxy at line 8508. The corresponding receive table starts at `src/game/client/c_baseplayer.cpp:198`.
- **Skeeto:** `ReadWeaponAmmo` in `src/skeeto/core/bus/helpers/skeeto_weapon_readout.cpp` reads reserve ammo only for the local player on this client-side path. A display that accepts 9999 does not make this snapshot's wire field represent values above 1023 or expose remote teammate reserves. Seeing 1023 alone does not tell us whether the value was capped, truncated, or exactly 1023.
- **Verify:** Compare the same weapon on a listen-server host and a remote client, logging clip and reserve separately for self, human teammates, and bots. Keep unavailable separate from zero and label any listen-server-only source.

## 2. Kills: event delivery, attribution, and world position are separate

- **Snapshot:** The common infected death path notifies the Director at `src/game/server/terror/zombiebot/infected/infected.cpp:3301`, which delegates in `src/game/server/terror/director.cpp:9264`. The `zombie_death` emitter at `src/game/server/terror/director_challenge.cpp:1106` requires a valid challenge and successful event creation. It writes entity indices for victim and, if present, attacker; `infected_id` is the infected class. It also writes `headshot`. This does not prove that current Steam uses this emitter in all modes.
- **Skeeto:** `OnZombieDeathHud` in `src/skeeto/core/clientux/system/skeeto_game_events.cpp` filters on class without resolving the victim entity before passing the kill to the HUD. Do not make position availability a prerequisite for counting, or assume two death events can be added together.
- **Verify:** For the same controlled kills, compare event receipt, attribution, count, and skull rendering separately. Cover ordinary campaign, a second controlled mode, near and far kills, and multiple kills in one frame before considering a fallback or new deduplication.

## 3. Stutters and crashes: isolate the lifecycle phase first

- **Snapshot:** `src/game/client/cdll_client_int.cpp:2227/2305/2346` separates pre-entity initialization, post-entity initialization, and shutdown. `src/datacache/mdlcache.cpp:3016/3043/3084` contains the pending-load completion and map-load boundary methods. `FinishPendingLoads` checks for the main thread. `src/materialsystem/cmaterialsystem.cpp:2722/2741` provides two material eviction entry points.
- **Skeeto:** Start at `src/skeeto/core/clientux/loading/skeeto_fastload_game_pump.cpp` for the Fast Load game-pump path. The snapshot helps locate measurement points; it does not diagnose prior crashes or establish an engine API as safe to use from a worker.
- **Verify:** Compare Fast Load on and off on the same map and configuration, separating transitions from active play. For crashes record the current DLL identity, thread, and stack. For frame spikes record timing and lifecycle phase.

## 4. Supply radar: a map laser upgrade need not be a visible pickup entity

- **Snapshot:** `src/game/server/terror/upgradeitems.cpp:168-231` separately registers `upgrade_laser_sight` and `trigger_upgrade_laser_sight`; the definitions reference the same laser-box model.
- **Skeeto:** Start at `src/skeeto/core/navigation/skeeto_navigation/supply_radar/map_supply.h`. A model match, a map trigger, and a replicated pickup are different signals. This evidence does not establish the cause of missing radar points.
- **Verify:** On one map, compare one recognized point and one missed point using their client-visible class, model, and position. Compare the inputs to the radar and the Red-Dot Round hint.

Use the [source reference guide](l4d2-source-reference.md) for new investigations and [live verification](l4d2-live-verification-and-ui.md#lifecycle-and-abnormal-wrap-up) for current crash evidence.
