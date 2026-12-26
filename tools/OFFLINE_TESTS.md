# Skeeto offline native fixtures

For a quick source-only check, run `python -X utf8 tools/verify_refactor.py --profile quick` and add relevant `--check` entries. To match a code push, run `--profile preflight` before the build and `--profile post-build` afterwards. Use `--profile windows-ci` for both groups on a fresh build. Each script reports wall time.

Use `python -X utf8 tools/verify_refactor.py --profile panels` for the shared TAB and chapter themes. It exercises native GDI+ rasterization and texture reuse, board input and positioning, chapter layouts and quiet loading-screen draws. The Surface host and roster are fixtures, so confirm final text and animation in game separately.

The default menu check, `--check menu-smoke`, links the just-built core objects. It exercises every routed subpage and digit from default settings with a fresh process per key, verifies saves, layout and search, and checks preview, focus and navigation transitions. Run `--check menu-behavior` for the exhaustive suite when changing the underlying input or settings contracts. It also exercises numpad equivalence, non-default settings, pending saves, reordered tables, parser collisions, mutations and extension fixtures. Selecting both runs the exhaustive suite once.

Run a focused test directly from the repository root, for example:

    python tools/tests/test_feedback_dispatch.py
    cmd /c tools\tests\test_mainui_services.bat
    python tools/verify_refactor.py --check test-harness --check test-mutations

For project Skill maintenance, run `python -X utf8 tools/verify_refactor.py --check project-skills`
before building. It checks local links and entry points, the standalone player
validator against the authoring copy, the Claude Code mirror in `.claude/skills/`
against `.agents/skills/`, style selection edge cases and handoff snapshots in
temporary Git repositories. After editing a project skill, refresh the mirror
with `python -X utf8 tools/sync_claude_skills.py`. The build syncs the validator
and could mask an outdated tracked copy. This check needs Python and Git only.
It does not require a game installation or a real asset checkout.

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
executables to cancel machine drift.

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
