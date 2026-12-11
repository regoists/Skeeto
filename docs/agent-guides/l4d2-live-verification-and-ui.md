# L4D2 live verification and UI operations

Use only with current authorization. When the user tests the game themselves, leave it to them. Build/deploy gates are in [AGENTS.md](../../AGENTS.md); this guide covers runtime evidence.

## Before you start: confirm the test subject

- Record branch, commit, version, game path, and candidate hashes. Verify both installed DLLs with `python tools/verify_refactor.py --check payload --installed-root "<game directory>"`; use `--installed-ref <release commit>` for comparisons. On-disk identity is not proof that an already-running process loaded them. Test a process launched after deploy.
- Fix the comparison conditions: map/chapter, mode, listen or remote server, players/bots, mods/scripts, and launch/load procedure. Record only affected settings and restore temporary changes afterward. Respect existing machine protection limits.
- Confirm the actual foreground L4D2 process and screen (game, console, menu, or system dialog). If Steam or another window has focus, do not send game input.

## Remote-server test entry

Use a server approved for this test, preferably a private or controlled one. Confirm map, mode, population, and relevant restrictions before connecting. The [KitaSoda server list](https://www.kitasoda.com/serverList) is an optional discovery link, not a required endpoint or permission to test. Public availability does not establish server policy, safety, or anti-cheat behavior.

## Computer Use habits

- Take one observable action at a time. Re-read the screen after each transition, check title/row on numbered pages, and never reuse stale coordinates. A process start, elapsed time, or available console is not proof that a map is ready.
- Use console commands to prepare the scene, not as substitutes for the real keys, mouse, binds, menu operations, or events under test. Observe press/hold/release separately. If an expected transition fails, check focus, console, and dialogs before sending more input.

## Accept by feature type

| Change | Check |
| --- | --- |
| Menu/HUD | Before, on, off, re-enable; correct page, text, keys, and visibility. Check both clear and occluded views where relevant. |
| Entity/event | Distinguish visible result, event receipt, attribution, and server state. Use logs/observed state or controlled events; bots are not substitutes for required human actions. State local vs remote; do not infer server-private values from the client. |
| Rendering | Check related console, browser/panels, editors, main menu, focus, and mouse state, not just the target HUD. |
| CVar/restore | Compare initial/enabled/restored values and related master-off, map, and disconnect edges. Visual similarity is not proof of restored state or ownership. |
| Loading/performance | Compare only the option under test; separate cold/warm cache and measure full load plus first use after entry. HUD FPS or subjective feel alone is not evidence of net gain. |

## Lifecycle and abnormal wrap-up

- Map exit/restart, disconnect, back to menu, demo end, console close, and process exit are distinct. Preserve the full order that reproduces an issue. On normal exit, verify the process ended, overlays disappeared, and input returned.
- On black screen, stop threshold, crash dialog, or input loss, stop sending input; save the screen/time and relevant log/dump evidence. Match dump offsets to DLL identity and operation order; a named DLL is not root-cause proof. Steam/network failures invalidate only the claims that depend on them.

## Recording live results

Record candidate identity, conditions, initial values, exact steps, expected/observed results including off/exit, and evidence timestamps. State what was not covered. Reuse matching offline results; build, hashes, screenshots, logs, and live behavior prove different things.

## Local PvE AI Smoker gate

The default-off menu toggle is latched at listen-server map initialization,
before map entities can spawn. It accepts stock Campaign, Realism, and Survival
only; unknown modes and unknown server layouts are left alone. Its verified
Smoker Bot factory returns no player, not a kill or substitution. It does not
cover plugins that bypass the native factory or maps that depend on a Smoker
actually spawning to advance.

For live acceptance, enable the toggle and start the next map as host. Check
Director spawns, both native spawn commands, an `info_zombie_spawn` Smoker,
and a plugin that uses the native spawn path if available. Check that another
special infected still spawns, reload with the toggle off and spawn a Smoker,
and verify a local Versus map and a remote connection are not affected. A
successful build by itself proves none of these live checks.
