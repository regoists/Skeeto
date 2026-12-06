# Skeeto project rules

Use Simplified Chinese with the user and English for project Markdown unless requested otherwise. Read the relevant guide sections below, not every guide. The current request defines scope and authorization; source, call chains, and matching measurements establish behavior. History, references, and handoffs are evidence, not authorization.

## Top red lines

These are mandatory constraints across tasks, not suggestions. Topic guides explain how to apply them; they do not weaken them.

- **Keep ownership cohesive.** A feature owns its settings, runtime state, resources, and cleanup; each mutable state has one writer. The host owns startup, engine wiring, dispatch, and shared exit order. Use narrow boundaries; do not grow host business state, split for line count, or add wrappers merely to hide a legitimate shared global.
- **Preserve behavior unless the task changes it.** Check the real entry, callers, thread, dependencies, and lifetime before editing. A check, fallback, or `__try` must address a reachable failure or contract; do not repeat an upstream guarantee in the same lifetime, or carry it across an invalidation boundary. Check both normal equivalence and safe failure. Do not guess ABI by calling unknown slots.
- **Keep hot paths bounded.** Paint, FSN, CreateMove, and Event/recv must not block or do unbounded scans, expensive repeated queries, or logging. Event/recv publish light state or bounded queues; workers do not call engine, cvar, command, or entity interfaces. Use existing safe-thread paths and `bus/helpers/skeeto_memread.h`; no direct `VirtualQuery` in hot paths. Measure full same-condition cost before claiming a performance gain. Fix verified causes rather than stacking mechanisms or unproven optimizations.
- **Respect off and exit.** New active features default off. Reuse existing `Wanted()` gates; off means no dedicated visible, audio, engine, or hot-path work, except necessary bounded cleanup or work still shared by other consumers. Distinguish disable, map change, disconnect, explicit unload, and process exit. Restore only while the target is live on a safe thread; never late-restore engine state at process termination.
- **Use the released baseline.** Preserve user data and required install/update contracts. Do not keep speculative shims, aliases, or migrations for unpublished iterations. Explain necessary incompatibilities; compatibility is not an excuse to hide regressions or silently discard data. Label local-server-only behavior accurately.
- **Keep installs and workspaces clean.** Install/update only the approved game-root payload (root `skeeto.dll`, `bin/wininet.dll`, and the menu-opened changelog). Keep staging files out of the game root and do not create settings backups. Keep disposable tests in system temp and remove task-only probes after verification. See the release and structure guides for the exact contracts.

## Scope and delivery

- Preserve unrelated tracked, untracked, and ignored work. Do not clean, stash, roll back, or overwrite it without authorization. Review, research, and Q&A are read-only by default; an authorized fix includes its necessary wiring, tests, and docs.
- A reviewed, verified change may be committed and pushed to `dev` without asking again. Honor explicit read-only or no-commit requests. Updating `main`, publishing, and changing formal desktop artifacts require explicit authorization for those steps.
- Use `src/skeeto/` as the source of truth and root `VERSION.txt` for the version. Do not edit the generated `packages/Skeeto/source/` mirror or commit machine-specific paths.

## Verify before reporting

Run targeted checks for the actual change. After code changes, run `cmd /c src\skeeto\build.bat` (MSVC x86). Only `Deployed and verified ...` confirms game-root deployment. On `target not replaced`, report the skipped deploy; do not stop the user's game or poll-wait. Resolve safe blockers and rerun when appropriate. Docs-only changes do not require a build.

Keep offline tests, build, deployed-file identity, and live results distinct. Do not start or drive the game when the user is testing it themselves. The [release guide](docs/agent-guides/release-and-updates.md) covers package paths; the [live guide](docs/agent-guides/l4d2-live-verification-and-ui.md) covers runtime acceptance.

## Read by task

| Task | Entry |
| --- | --- |
| Feature ownership, hot paths, guard design, teardown | [Structure and performance](docs/agent-guides/module-performance-and-structure.md) |
| New file or feature placement | [Feature checklist](docs/agent-guides/feature-module-checklist.md), [domain layout](src/skeeto/core/DOMAIN_LAYOUT.md) |
| Moving ownership out of the bus | [Bus decomposition](docs/agent-guides/proxy-decomposition.md) |
| Menu, search, settings, localization | [Menu and settings](docs/agent-guides/menu-and-settings.md) |
| Installer, updates, changelog, release, Git gates | [Release and updates](docs/agent-guides/release-and-updates.md) |
| Live gameplay, screenshots, exit tests | [Live verification](docs/agent-guides/l4d2-live-verification-and-ui.md) |
| Engine semantics, replication, events | [L4D2 source reference](docs/agent-guides/l4d2-source-reference.md): `reference/l4d2_src/` is read-only third-party evidence, not a Steam match or build input. |
| Interfaces, offsets, binary evidence and failed approaches | [Reverse engineering](docs/agent-guides/reverse-engineering-and-disproven-paths.md) |
| Explicit handoff or a new agent taking over | [START_HERE](docs/START_HERE.txt), not a changelog |

## Project skills

Read only the matching task skill. Use the repository copy in `.agents/skills/`; do not duplicate it in a personal directory. If discovery misses it, open the file directly. If the file is absent, say so and use the matching guide.

| Task | Skill |
| --- | --- |
| Handoff and development continuity | [skeeto-handoff](.agents/skills/skeeto-handoff/SKILL.md) |
| Hit/kill assets, animation, audio, event JSON (not DLL logic) | [skeeto-hit-feedback](.agents/skills/skeeto-hit-feedback/SKILL.md) |
| HUD and UI design, by module | [skeeto-hud-design](.agents/skills/skeeto-hud-design/SKILL.md) |
| Review, pre-commit self-check, cross-module performance/crash/isolation | [skeeto-code-review](.agents/skills/skeeto-code-review/SKILL.md) |
| Needless defense, over-design, scope, repeated verification | [stop-that-shit](.agents/skills/stop-that-shit/SKILL.md) (advisory only) |
| Skeeto/Source/L4D2 binary analysis; ordinary source work does not invoke REA | [skeeto-reverse-engineering](.agents/skills/skeeto-reverse-engineering/SKILL.md) |
