# L4D2 Source Reference Guide

Use the local `reference/l4d2_src/` checkout as Skeeto's primary source reference for engine behavior, entity replication, game events, and map lifecycle. It is neither a specification for the current Steam build nor a build dependency. Routine UI, localization, and settings work does not require consulting it.

- Reviewed reference commit: `c6e36f88f0ce10ee115451060d56d3efe0b46c82`. Source paths below are relative to the snapshot root. Record the actual commit when consulting another checkout. If the reference is missing, say so; builds and tests must not download it.
- This is a third-party snapshot. Its original Valve build is not identified and it is not a verified match for Steam. Consult it read-only. Do not run its binaries or scripts, copy its code or assets into Skeeto, or include it in Git, builds, CI, or releases. Cite paths and symbols and describe observations in your own words.

## Where to look

| Question | Start here |
| --- | --- |
| What belongs to L4D2? | `src/game/client/client_left4dead2.vpc` and `src/game/server/server_left4dead2.vpc`. The client, server, and shared `terror/` directories are central; neighboring game directories are not proof of build membership. |
| Can a HUD see a field? | `src/game/server/player.cpp` and `src/game/client/c_baseplayer.cpp`. Check the server send table and its recipient filter, then the client receive table. A field's existence is not proof that it replicates to this client. |
| Where does a kill event come from? | `src/game/server/terror/zombiebot/infected/infected.cpp`, `src/game/server/terror/director.cpp`, and `src/game/server/terror/director_challenge.cpp`. Use `src/engine/gameeventmanager.cpp` to distinguish event creation, dispatch, and client-only events. |
| What does a supply entity or Jockey action mean? | `src/game/server/terror/upgradeitems.cpp` and `src/game/server/terror/zombieplayerbot/jockey/`. Separate server semantics, client visibility, and Skeeto's HUD policy. |
| When do entities, models, and materials become invalid? | `src/game/client/cdll_client_int.cpp`, `src/game/client/cliententitylist.cpp`, `src/datacache/mdlcache.cpp`, and `src/materialsystem/cmaterialsystem.cpp`. Identify the lifecycle phase, object owner, invalidation point, and thread restrictions. |

## How to use the evidence

1. Start at the relevant Skeeto entry point. Identify whether the question concerns data ownership, event semantics, object lifetime, or performance, then trace one complete path.
2. Separate **observed in the snapshot**, **current Skeeto behavior**, and **verified on current Steam**. Record host vs. remote-client conditions and human vs. bot when relevant. For HUD data, distinguish an unknown value from a real zero. For events, compare receipt, attribution, and rendering separately.
3. Do not copy offsets, interface slots, calling conventions, or timing assumptions from the snapshot. For target-binary evidence, use [Reverse engineering and disproven paths](reverse-engineering-and-disproven-paths.md). For live behavior, use [L4D2 live verification and UI](l4d2-live-verification-and-ui.md). Keep unverified observations as hypotheses; do not add fallbacks on that basis alone.

See the [dated initial findings](l4d2-source-initial-findings.md) for snapshot coverage and the first investigations. Use current Skeeto entry points from the module map; the report is not a current inventory.
