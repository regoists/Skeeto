# Skeeto offline native fixtures

For a quick source-only check, run `python -X utf8 tools/verify_refactor.py --profile quick` and add relevant `--check` entries. To match a code push locally, run `--profile preflight` before the normal build and `--profile post-build` afterwards. Use `--profile windows-ci` for both groups on a fresh build. Each script reports wall time.

CI runs `--profile fixtures` in a separate checkout alongside the native build. These tests use tracked sources and the generated version header. The `offline` job runs `--profile built` against the new DLLs, objects and package. Add any new build-dependent check to `BUILT` in `verify_refactor.py`. Only the CI build immediately following successful preflight for the same commit sets `SKEETO_SOURCES_VERIFIED=1` to reuse the verified project and menu files. Local builds still generate them.

Use `python -X utf8 tools/verify_refactor.py --profile panels` for the shared TAB and chapter themes. It exercises native GDI+ rasterization and texture reuse, board input and positioning, chapter layouts and quiet loading-screen draws. The Surface host and roster are fixtures, so confirm final text and animation in game separately.

The default menu check, `--check menu-smoke`, links the just-built core objects. It samples the home menu, kill stats, speed, Tank rock alerts, weapon upgrades and the TAB board with a fresh process per key. It checks saves, layout, search, all page previews, focus and navigation. Run `--check menu-behavior` for every routed page and key when changing shared input or settings contracts. The full run includes classic panel choices, numpad equivalence, pending saves, reordered tables and extension fixtures. Preflight checks both generated files and search destinations from one catalog build.

Use `--check entity-access` to exercise list lookups, dormancy, class resolution, unreadable page boundaries, local player sampling during Paint, and publication of whole checkpoint samples on x86.

Use `--check client-channel` for the production x86 network adapter, listen address policy and HUD cache. The fixture checks valid output units and flow directions, invalid and missing samples, page boundaries, clock wrap and the per-sample call budget. `--check world-lifecycle` covers world transitions. `--check server-session` links the session coordinator against engine observations and checks policy transitions, thread ownership and teardown.

Use `--check team-roster-view --check tab-roster --check survivor-gear` for survivor data changes. These cover read-only publication, portrait and TAB identity, idle takeover, sample cadence, slot reuse and shared text and graphic ammo reads. Add `--check chapter-pages --check team-hud-icons --check mate-alert-card` when changing consumers.

Windows CI exercises HUD behavior with `--check hud-suites` and personal and world interaction indicators with `--check hud-suite-progress`. Use `--check hud-suite-draws` for a full visual regression comparison across suites and resolutions. It includes the interaction checks. Use `--capture DIR` on the draw script when you need the raw streams and atlas hashes.

Use `python -X utf8 tools/verify_refactor.py --check macros` to exercise preset timing, input ownership, playback, recording, editor actions and JSON persistence. The fixture uses a temporary library, a controlled clock and simulated game bindings. It does not send real input, touch the clipboard or measure server behavior.

`--check feedback-menu` exercises the hit feedback menu, free mix picker, and both settings tables. It checks startup and reload defaults, selection and save order, precache gates, and deferred overlay cleanup during map changes.

`--check scan-state` replays interaction and supply scan commands, menu toggles, both Paint pumps, and supply HUD row selection against a bounded fake world. It covers cooldowns, scan budgets, map and round invalidation, and visibility without loading the game.

`--check local-play` runs the listen-server menu and console branches against fake host, navigation and engine inputs. It checks character handoff, loss of host status, two takeover deadlines across a 32-bit tick wrap, local-only actions and SI health resets. The independent dispatch check exercises character updates with all other HUDs off.

`--check cf-feedback-switch` replays CF feedback menu edits against the production configuration owner. It covers mode, target scope, preview, layout bounds and both input formats.

`--check visual-controls` exercises the real visual commands, menu and configuration with a test light backend, including disabled ticks, beam updates, reset and destruction.

`--check damage-numbers` captures Surface calls for damage tiers and motion. It verifies that disabling either category preserves the other, and exercises screen-size failure, resize and nested Paint with the local character notice and SI health display. Expired notices stop requesting screen size.

`--check finale-rescue` exercises satellite HUD defaults, legacy layout fonts, scale and position limits, and saved field round trips. It runs rescue menu actions, finale events, hazard cleanup and adrenaline refresh without a game.

Use the optional `--check runtime-soak` for 1,024 reconnect cycles in one x86 process. For a paced ten-minute run, use `python -X utf8 tools/tests/test_runtime_soak.py --seconds 600`. Replay the same input count with `--cycles N` from the final report. Paint and a worker run the actual world transitions, menu handoff, picker and settings publication code. The fixture supplies engine, dialog and clock inputs and periodically checks a real atomic file replacement in a temporary directory. A stalled handoff times out after 15 seconds. After warmup, each 64-cycle sample must keep the same process handle count and stay within 1 MiB of initial private committed memory. Publication timing and commit attempts can vary. This opt-in run measures the fixture process and cannot establish live engine or renderer stability.

Use `--check game-window --check inline-edit --check mainui-services` to cover borrowed window handles, text input and dialog shutdown. Real EDIT controls and dialogs run on an isolated desktop verified on each window thread. The service test uses loopback addresses and temporary files.

Run a focused test directly from the repository root, for example:

    python tools/tests/test_feedback_dispatch.py
    cmd /c tools\tests\test_mainui_services.bat
    python tools/verify_refactor.py --check test-harness --check test-mutations

For project Skill maintenance, run `python -X utf8 tools/verify_refactor.py --check project-skills`
before building. It checks local links and entry points, the standalone player
validator against the authoring copy, the Claude Code mirror in `.claude/skills/`
against `.agents/skills/` and style selection edge cases. When maintaining the handoff
skill, run `python .agents/skills/skeeto-handoff/scripts/test_handoff_state.py` directly.
After editing a project skill, refresh the mirror
with `python -X utf8 tools/sync_claude_skills.py`. The build syncs the validator
and could mask an outdated tracked copy. This check needs Python and Git only.
It does not require a game installation or a real asset checkout.

Run `--check sequence-activity` for the shared animation reader. The x86 fixture links the production reader, runs the four consumers' classification code against synthetic entities and isolates resolution failures and call faults in separate processes. No game or installed client binary is needed.

The Python fixtures use `test_support/harness.py` for production-block
extraction and native fixture execution, and `test_support/msvc.py` for
Windows x86 toolchain discovery. Install MSVC with the C++ workload
and a complete Windows SDK. Test-specific compiler and linker flags belong
in each fixture; build and run from temporary directories. The product build
and independent SDK/plugin build entry points are deliberately separate.

A clean Python environment used for the Windows native build also needs the
pinned PE reader:

    python -m pip install --only-binary=:all: --require-hashes -r tools/requirements-build.txt

`python tools/tests/bench_minimap.py time|digest [map.nav ...]` is a manual
benchmark, not a pass/fail check. It drives the production minimap Pump/Paint
path against stubbed engine and Surface calls. Compare `digest` lines between
two trees to confirm identical drawn output; alternate `time` runs of kept
executables to cancel machine drift. The stubbed game mode leaves enemy
discovery inactive. Use `--check enemy-scan` to link the scanner in isolation
and exercise its query ceiling, tick rollover and cache invalidation. Use
`--check radar-runtime` for the shared map, enable/disable and chapter paths.

## Compiled dependency measurements

After the normal Win32 build, run `python tools/measure_core_dependencies.py` with
LLVM's `llvm-nm` on PATH. Use `--nm PATH` for a specific executable and `--json PATH`
for a per-unit report in a scratch directory. Compare the same toolchain, target,
and source scope. The DLL output record selects the active link command and object
set. A removed source can remain in the compiler log if its object was left out of
that link. A missing object, stale Core input, changed link order or DLL older than
a compiled object invalidates the measurement.
The report pairs ordinary named MSVC C++ imports with a unique Core definition.
It counts each referring translation unit once per symbol. B/D describe storage,
not writes. Review unmatched names, indirect domain edges and hot header reach
separately. The full LLVM report remains advisory.

Use `python tools/measure_state_access.py --json PATH` to inspect direct data
accesses from the same objects with MSVC and LLVM. The report groups accesses by
storage definition, translation unit and compiled function. It counts direct stores
and read-modify-write operands separately from reads, address uses and unresolved
imports. It also includes writers within a domain. Counts describe instruction
sites. Check the source for pointer escapes, registered setting fields, atomics,
inlining, thread handoffs and teardown before assigning ownership. Two files can
belong to one feature, and one file can run on several threads.

Use `--check launch-options` for root and nested game paths, actual Windows argument parsing, override precedence, bounded language discovery across tick wrap, and challenge-mode command validation.

Use `--check crash-report` to exercise the production exception filter with synthetic x86 contexts, a fake predecessor and private memory pages. It verifies the frame limit, page protections, recursive entry, chain reuse, attribution and logging budget without installing a process handler.

Use `--check engine-dispatch` to link the actual command and event adapters against synthetic x86 interfaces. The negative control rejects command dispatch if the intended entry is unavailable.

Use `--check engine-view` to link the x86 view adapter and check its matrix and angle queries, offscreen depth, HUD scaling and partial eye reads.

The built and Windows CI profiles run `--check compiled-ownership` with MSVC
dumpbin on the same Core build. LLVM is optional. Both the direct include check
and the resolved import check enforce Shared, Platform and engine helper boundaries.
View and chapter accounting cannot import homepage code. Unresolved and multiply
defined symbols do not establish an ownership edge.

For each ordinary named C++ import with one definition, both translation units
must compile a common header declaring the function or external value. This
includes calls within a domain. The LLVM report keeps `references` cross-domain
and adds `unit_reference_count` and `declaration_gaps`. Fix a missing declaration
in its owner's header, then include it on both sides. The spelling check uses
real compiler inputs, strips comments and literals and distinguishes namespace
storage from calls. It cannot resolve scopes, overloads, macro expansion or
inactive branches. Keep the real declarations type-checked by the compiler.

The same check rejects direct stores by consumers of the public Paint, world
and hit feedback state listed under `PUBLICATIONS`. Each listed header must
expose live data. An address operand or a write through a pointer still needs
source review. A small compiled fixture tests valid reads, a shared array
reference, duplicate private declarations, a forbidden call and direct stores.
The build runs this fixture before checking the production objects.

## Where tools belong

- `tools/tests/` holds runnable Python, PowerShell, and C++ regressions.
  Native launchers and their sources live together and use temporary build output.
- `tools/test_support/` holds reusable offline fixture infrastructure, not
  runnable tests or production code. Build and release scripts do not import it.
- `tools/verify_refactor.py` selects and runs checks. Generators, read-only
  diagnostics, and packaging scripts keep their existing `tools/` entry points.
  The optional `tools/skeeto_msvc_env.py` CLI shares fixture toolchain discovery.
- Machine-local reverse-engineering and retained inputs stay under the existing
  ignored directories, not in the shared test infrastructure.

Prefer importing a production declaration or compiling the production module
over restating its behavior in a stub. Stub only the external boundary.
A missing required source or block is an error, not a skip. If a regression
needs a negative control, mutate a temporary copy and check the specific
failure, not merely whether the process returned nonzero. Mutation checks
are opt-in; the normal and historical verification presets are unchanged.
