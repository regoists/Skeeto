# Skeeto project rules

Use Simplified Chinese with the user and English for project Markdown unless requested otherwise. Open only the relevant sections from the task index. The current request defines scope and authorization; source, call chains, and matching measurements establish behavior. Historical findings, references, and handoffs are evidence, not authority or a backlog.

## Top red lines

These constraints apply to every task. Topic guides explain how to apply them; they do not weaken them.

- **Keep feature ownership cohesive and single-writer.** Each feature owns its settings, state, caches, resources, and lifecycle cleanup. Move these with their callers; do not split by prefix or line count. The host owns startup, engine wiring, event/Paint dispatch, and shared exit order, not feature state. Use narrow interfaces or read-only snapshots; keep only real consumers' declarations in shared headers. Do not grow business externs, create bidirectional includes, or add accessors, parameter plumbing, ownership layers, or cross-TU initialization just to hide legitimate shared globals.
- **Use only necessary defenses.** Tie each check, `__try`, fallback, and compatibility path to a reachable failure or supported contract. Do not repeat upstream guarantees in the same valid lifetime or reuse them across callbacks, async work, or invalidation. Keep necessary guards at hook/interface, entity identity and generation, external input, cross-thread, and invalid-object boundaries.
- **Prefer measured gains, stability, and simplicity.** Measure net gain over the full same-condition interval, including init, checks, maintenance, copies, synchronization, I/O, and cleanup. A microbenchmark does not prove a load-time gain. Keep optimizations without stable gains experimental; do not stack them.
- **Bound hot-path work.** Paint, FSN, CreateMove, and Event/recv must not block, scan without a bound, repeat expensive queries, or log without a budget. Use engine interfaces without proven thread safety only on confirmed-safe game/Paint threads. Event/recv only records light state or writes bounded queues; workers must not call engine, cvar, command, or entity interfaces.
- **No direct hot-path `VirtualQuery`.** Read game memory through `bus/helpers/skeeto_memread.h`; follow the performance guide for cold queries and exception registration. Readable or executable memory does not prove identity, liveness, or ABI.
- **Fix causes; do not pile on mechanisms.** State the cause and lasting fix first, then fix within scope; measure performance symptoms first. Shared helpers must not hide syscalls, locks, allocations, or I/O; judge cost by frequency and growth. Use existing counters or rate-limited logs for faults; normal shutdown and no-target paths need no new diagnostics. Remove temporary probes after verification; keep diagnostics only with an ongoing purpose.
- **Preserve behavior when hardening for small updates.** Check entry points, callers, thread/frequency, re-entrancy, dependencies, and invalidation. Stop when a required dependency is missing or a write is denied. Verify normal equivalence separately from safe failure: no unsafe calls or writes; check partial writes, callers, and cleanup. Do not rewrite working slots, layouts, or coexisting hook chains, or add global version locks based on hypothetical ABI changes. Never guess ABI by trial-calling unknown slots.
- **New active features default off.** Reuse existing `Wanted()` gates. Off means no dedicated visible, audio, engine, or hot-path work; allow only necessary bounded cleanup and shared work still needed by other consumers. Internal defaults, helpers, and fixes to existing features follow their own contracts.
- **Keep exit stable.** Treat disable, map change, disconnect, explicit unload, and process termination separately. Restore only on a safe thread while the target is valid. Do not restore game RecvProp/vtables after a worker exits because of module unload or window destruction; never restore engine state late at process termination.
- **Prefer the new implementation.** Do not add compatibility for old versions, configurations, or behavior unless explicitly required. Keep current features and required public/install/update contracts working; label local-server-only behavior. Explain incompatibilities, preserve original user files, and never use compatibility policy to excuse regressions or data loss.
- **Keep the game root clean.** Install/update only root `skeeto.dll`, `bin/wininet.dll`, and the menu-opened `Skeeto_更新日志.txt`. Keep version files, workshop markers, legacy update scripts, and the maintenance engine in the package or staging area. Do not add receipts, readme folders, or settings backups. Settings saves create no backups and remove only the historical `skeeto_setting.ini.before-key-cleanup.bak`. See the release guide for cleanup and user/platform protections.
- **Keep one-off artifacts out of the workspace.** `tools/` is for tracked scripts and local tools used by builds or tests; keep Ghidra/REA in `tools/local/reverse/`, migrations in `tools/local/bootstrap/`, and retained inputs in `tools/local/analysis/viewmodel/` or `tools/local/feedback-sources/` as appropriate. Do not install IDA or Dependencies. Use system temp for tests and remove task files afterward. Do not leave installers, decompilation dumps, or evidence under `tools/local/`; use `archive/` for material worth keeping.
- **Prove refactor equivalence before optimizing or committing.** Compare settings, entry points, side effects, and lifecycle against the accepted baseline under matching conditions. Investigate reported regressions before calling a checkpoint ready. A verified deploy establishes artifact identity and readiness for live testing, not live correctness; a skipped deploy does neither. Compare `skeeto.dll` SHA-256 to that build's output; separate MSVC full relinks can change PE timestamps and need not be byte-identical unless required.

## Shared branches and concurrent work

These rules apply to contributors and agents, including administrators. Direct pushes to `dev` remain allowed under [Scope and delivery](#scope-and-delivery).

- **Before editing**, check the branch, `HEAD`, and `git status --short --branch`. Inspect staged, unstaged and untracked work. Fetch the target branch and record its tip. Start from the latest shared changes when safe. If offline, keep work local until the remote is verified.
- **Protect concurrent edits.** Coordinate overlapping edits and re-read changed files before writing. Apply focused edits to the current contents. Never copy an old checkout, generated mirror or agent snapshot over newer work. A request to commit everything does not authorize undoing anyone's changes.
- **Before committing**, fetch again and inspect incoming and outgoing commits. Stage only authorized changes, including individual hunks in shared files. Preserve unrelated staged work and keep it out of the commit. Review the full staged diff (`git diff --cached`). Compare the combined change with the latest target, even after a clean merge. Check for lost features, settings, menu entries, tests and contributor credits.
- **Resolve conflicts by intent.** Read the common base and both changes. Preserve both contributions wherever compatible. Never blindly pick a whole file with `--ours` or `--theirs`. Regenerate derived files from the reconciled sources. If the requirements conflict, preserve both versions and ask about the specific decision before publishing. Re-run affected checks after integration.
- **Protect shared history.** Never force-push to a shared branch, even with `--force-with-lease`. Do not rewrite published history, reset shared branches or delete and recreate them to bypass protection. Reverting another contributor's work or restoring an older file requires explicit authorization for that rollback. Use a new, reviewed revert or corrective commit.
- **Before pushing**, verify the latest remote tip is an ancestor of the reviewed commit and check the entire outgoing range. If the branch advanced or the push is rejected, fetch, reconcile and recheck before retrying a normal push. Verify the remote SHA and local working tree afterward.

## Placement before code

Existing code shows where things are, not where new things belong. Before adding behavior, state, a setting or a variant:

- **Name the owner first.** Say which module owns its state and cleanup. "The similar code is already here", "it compiles with fewer externs" and "smallest diff" are not reasons.
- **Treat local patterns as evidence, not a template.** A large file, a bridge header, a `switch` on style or mode, or a copied helper may be debt. Do not extend it just because it is there.
- **Stop at the next variant.** When adding another style, suite, mode or kind would touch several shared functions, give variants their own units behind a small table or interface first, or report the cost to the user before adding branches.
- **Leave names true.** A shared unit must not keep the name of its first consumer.
- **Keep the gate green honestly.** `python tools/check_structure.py` ratchets oversized files and `extern` counts. Fix placement; do not split by line count, minify, or move code into unchecked file types. Raising a budget needs a written reason and a mention in the delivery report.
- **Report debt you cannot fix in scope** in one or two lines, rather than silently adding to it or expanding the task.

## Primary L4D2 engine reference

**`reference/l4d2_src/` is Skeeto's most important reference for understanding the L4D2 engine.** Consult it first for engine behavior, client/server data flow, entity replication, game events, and map lifecycle. Use the [L4D2 source reference guide](docs/agent-guides/l4d2-source-reference.md) to find the relevant code; routine Skeeto-only UI, localization, and settings work does not require it.

**Source first; verify retail binaries only when needed.** Use the snapshot as the primary evidence for engine behavior. For research and design proposals, source analysis is sufficient unless the conclusion depends on a retail-specific difference. Inspect the installed retail DLL only when the change relies on a specific binary entry point, ABI, offset, or signature; when there is concrete evidence of version drift; or when runtime observations contradict the source. Verify only the affected path. Do not repeat source analysis in the DLL by default, and do not treat static inspection as proof of in-game behavior.

The snapshot is read-only and is not the exact source revision of the current Steam build. Do not execute, copy into Skeeto, or include the snapshot in Git, builds, CI, or releases.

## Architecture is not a template

When adding a feature, reassess whether the existing module boundaries give it a clear owner. Add a domain, reorganize directories, or move responsibilities when that improves cohesion. Do not put unrelated behavior in an existing module just to match the current tree, keep the file count down, or avoid a structural change. Prefer long-term understandability and ease of change over a uniform-looking directory layout.

## Scope and delivery

- Preserve unrelated tracked, untracked, and ignored work. Do not clean, stash, roll back, or overwrite it without authorization. Review, research, and Q&A are read-only by default; an authorized fix includes its necessary wiring, tests, and docs.
- **Credit contributors as you work.** For every player-facing change, update both Unreleased entries in the same task and end each with the same contributor credits, e.g. `(@alice, @bob)`. Credit direct pushes and PRs equally. Preserve earlier credits and Git authorship. Never assume the owner or merger wrote the change. At release, append the bilingual developer credit to the version and date on the same line. Keep the individual credits and the final contributor roster. Follow [contributor attribution](docs/agent-guides/release-and-updates.md#contributor-attribution) for the format and identity checks.
- A reviewed, verified change may be committed and pushed to `dev` without asking again. Honor explicit read-only or no-commit requests. Updating `main`, publishing, and changing formal desktop artifacts require explicit authorization for those steps.
- Use `src/skeeto/` as the source of truth and root `VERSION.txt` for the version. Do not edit the generated `packages/Skeeto/source/` mirror or commit machine-specific paths.
- Edit shared presets in the independent `Skeeto-Assets/assets/` checkout. Keep the nested clone and local `assets/` out of the core Git index. VPKs are separate release attachments, not core build inputs.

## Verify before reporting

Run targeted checks for the actual change. After code changes, run `cmd /c src\skeeto\build.bat` (MSVC x86). Only `Deployed and verified ...` confirms game-root deployment. On `target not replaced`, report the skipped deploy; do not stop the user's game or poll-wait. Resolve safe blockers and rerun when appropriate. Docs-only changes do not require a build.

Keep offline tests, build, deployed-file identity, and live results distinct. Do not start or drive the game when the user is testing it themselves. The [release guide](docs/agent-guides/release-and-updates.md) covers package paths; the [live guide](docs/agent-guides/l4d2-live-verification-and-ui.md) covers runtime acceptance.

## Read by task

| Task | Entry |
| --- | --- |
| Feature ownership, hot paths, guard design, teardown | [Structure and performance](docs/agent-guides/module-performance-and-structure.md) |
| New feature placement, wiring, source registration | [Feature checklist](docs/agent-guides/feature-module-checklist.md), [domain layout](src/skeeto/core/DOMAIN_LAYOUT.md) |
| Moving ownership out of the bus | [Bus decomposition](docs/agent-guides/proxy-decomposition.md) |
| Menu, search, settings, localization | [Menu and settings](docs/agent-guides/menu-and-settings.md) |
| Hit Feedback runtime and catalog | [Combat owners](docs/agent-guides/module-performance-and-structure.md#hot-paths-and-module-map), [feedback settings](docs/agent-guides/menu-and-settings.md#hit-feedback-settings); for asset authoring use the Skill below |
| Installer, updates, changelog, release, Git gates | [Release and updates](docs/agent-guides/release-and-updates.md) |
| Live gameplay, screenshots, exit tests | [Live verification](docs/agent-guides/l4d2-live-verification-and-ui.md) |
| Engine behavior, replication, events, map lifecycle | [Primary L4D2 engine reference](#primary-l4d2-engine-reference) |
| Interfaces, offsets, binary evidence and failed approaches | [Reverse engineering](docs/agent-guides/reverse-engineering-and-disproven-paths.md) |
| Offline fixtures and verification tools | [Offline tests](tools/OFFLINE_TESTS.md) |
| Handoff, resuming a task, or changing machines | [START_HERE](docs/START_HERE.txt) |

## Project skills

Read only the matching task skill. Use the repository copy in `.agents/skills/`; do not duplicate it in a personal directory. `.claude/skills/` is the tracked Claude Code mirror of that tree and must stay byte-identical. Refresh it with `python -X utf8 tools/sync_claude_skills.py` after editing a project skill. If discovery misses it, open the file directly. If the file is absent, say so and use the matching guide.

| Task | Skill |
| --- | --- |
| Handoff and development continuity | [skeeto-handoff](.agents/skills/skeeto-handoff/SKILL.md) |
| Hit/kill assets, animation, audio, event JSON (not DLL logic) | [skeeto-hit-feedback](.agents/skills/skeeto-hit-feedback/SKILL.md) |
| HUD and UI design, by module | [skeeto-hud-design](.agents/skills/skeeto-hud-design/SKILL.md) |
| Gameplay recording, video editing and Bilibili showcases using the player's normal MODs, L4N and Skeeto settings | [skeeto-video-production](.agents/skills/skeeto-video-production/SKILL.md) |
| Review, pre-commit self-check, cross-module performance/crash/isolation | [skeeto-code-review](.agents/skills/skeeto-code-review/SKILL.md) |
| Needless defense, over-design, scope, repeated verification | [stop-that-shit](.agents/skills/stop-that-shit/SKILL.md) (advisory only) |
| Skeeto/Source/L4D2 binary analysis; ordinary source work does not invoke REA | [skeeto-reverse-engineering](.agents/skills/skeeto-reverse-engineering/SKILL.md) |
