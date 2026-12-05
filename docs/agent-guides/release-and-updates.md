# Release and update rules

Packaging, formal release, the update pipeline, and Git. Day-to-day build and deploy rules are in `AGENTS.md`. Ordinary code changes do not need this guide.

## Directories

| Path | Role |
| --- | --- |
| `packages/Skeeto-dev/` | Installer package master: scripts, in-package docs, DIY, PluginSDK, changelog, command index, and the binaries an ordinary build refreshes |
| Desktop `Skeeto_<version>/` | Player-facing installer, copied from the master by the user |
| `packages/Skeeto/` | Untracked `build.bat` output (`dll` plus a source snapshot). Not a package |
| `release/Skeeto_<ver>/` | Optional mirror of a desktop copy |

Compatibility, changelogs, and migration use versions that were actually distributed. A commit, build, or version bump is not distribution. Desktop-built, distributed, and workshop-uploaded are separate states; record them in the matching checklists. This guide does not keep version ledgers.

## Versioning

`X.Y.Z`: X is a breaking rewrite, Y is a new module or major system, Z is a small feature, fix, or polish. Bump Z unless the user asks for Y or X. Do not bump the version, create archives, or change a desktop folder unless asked.

## Release

On an explicit release or version bump:

1. Update `VERSION.txt` if authorized.
2. Rebuild so `packages/Skeeto-dev/` binaries and generated files match.

This updates `packages/Skeeto-dev/` only.

When editing in-package docs, read the file in `packages/Skeeto-dev/` and edit it there. Do not regenerate a tutorial from Markdown or templates. New in-package docs start in `packages/Skeeto-dev/`. Binaries come from source and `build.bat`.

Git preserves bytes throughout `packages/Skeeto-dev/` because the maintenance manifest hashes payload files. The `whitespace=cr-at-eol` exceptions for the generated manifest, version file, and packaged changelog keep their CRLF from triggering `git diff --check`.

A local `cmd /c src\skeeto\build.bat` builds MSVC x86 Release through `Skeeto.Native.proj`. The cache helper is built first. The core DLL embeds that artifact as a resource. WinINet generates exports from the system x86 DLL. The install wizard is built as its own target. The original entry then refreshes the dev package and runs the maintenance transaction. Before that transaction, `build.bat` probes root `skeeto.dll` and `bin\wininet.dll` with an exclusive open: a locked target, a failed migration, or a failed byte check prints a `WARNING: ... target not replaced` line and exits 0 instead of failing or waiting. Exit 0 only proves the build succeeded; only a `Deployed and verified ...` line proves deployment. Rerun after clearing the cause before live verification.

`python tools/test_incremental_build.py` checks out the current commit in a temp directory and verifies a cold build, a no-change rebuild, a single source file, a shared header, the cache-helper resource, and an isolated deploy. Use `--index` to check sources that are already staged. On this machine the measured times were cold build 40.80 seconds, empty rebuild 3.90 seconds, single source file 4.80 seconds, shared header 18.91 seconds, and cache helper 4.49 seconds, each including dev-package sync.

The English catalog is the single source for the UI IDs and translated text. Menu discovery regenerates the ID include only when the list or order of IDs changes. A text-only menu edit rebuilds the translation table and the affected menu discovery object files. The incremental test verifies both the compiled dependency scope and the updated search label.

Set the environment variable SKEETO_COMPILE_JOBS to 2-64 to opt into that many MSVC compiler workers for Skeeto.Core. Leave it unset for the serial build. CacheHost must still build before Core embeds it. The outer project order, package checks, and deployment are identical.

When asked to compress a prepared desktop installer, pass the version explicitly and read only that version's desktop folder. The script compresses a ready package; it does not sync Skills or docs.

Release tools resolve paths from the repository root (`Path(__file__).resolve().parents[1]` in Python). External tools such as ffmpeg use PATH or environment variables. 

## Review

Review the pending user-visible changes, finish related tests, rebuild, and check package layout, version, and DLL consistency. Reuse review evidence for unchanged, already-reviewed parts. Choose tests by impact; skip update-pipeline matrices when that path did not change. A docs- or Skill-text-only change needs no build or product test.

If x86 fixtures report missing `crtdbg.h` or `stddef.h` even though the headers exist in the installed SDK, inspect `INCLUDE` after `vcvarsall.bat x86`. WorkBuddy reported a sandbox denial for `reg.exe` during SDK discovery and missing UCRT paths when its run passed 8/24 checks. The same candidate passed 24/24 in a shell with working SDK discovery. Rerun in that environment before treating the result as a code failure.

If the pending changes touch resident Hooks, workers, or cleanup, record a normal `quit` from the main menu, in-map, and after disconnect-back-to-menu, per the performance guide's exit section. State anything left untested.

The cache host is built and embedded in the DLL as RCDATA. The installer does not ship `skeeto_cache_host.exe`. After the feature is enabled, the worker extracts, verifies, and starts the host. Do not delete the user's existing LocalAppData files when cleaning build artifacts.

## Installer layout

- Open `Skeeto Setup.exe` from the extracted package to install, repair, uninstall, or clean up. The wizard passes the selected game folder to `Skeeto/Maintain.ps1`.
- For scripted maintenance, invoke `Skeeto/Maintain.ps1` with its mode and game directory.
- Scripts, docs, and the full DIY set live under `Skeeto/`.
- In-package paths use short English, except names that already-published old pumps read at fixed locations (core, version, marker, updater, and changelog at package root).
- The wizard uses Chinese on Chinese locales and English otherwise. The maintenance command line accepts `-Language zh/en`.

Every installer includes the full `Skeeto/DIY/Agent Skills/skeeto-hit-feedback/` tree (keep the original path when maintaining an older package). Repository source for that Skill is `.agents/skills/skeeto-hit-feedback/`; the packaged copy is under `packages/Skeeto-dev/`. If `tools/sync_skeeto_user_skills.py` would overwrite packaged Skill docs with repository copies, merge into the development-package copy first. Packaged Skills must run without a development workspace. Needed validation scripts may ship; optional agent UI metadata need not. User-package Skill references may be folded into `SKILL.md`.

Release checks: package-root `skeeto.dll`, `bin/wininet.dll`, version, the full maintenance manifest, and system x86 WinINet exports.

When repacking preset assets, inspect the inner VPK directory and read attribution files from the archive. The archive in `b17c7994` retained all 108 previously tracked loose paths, including `credits.txt` under both GVHBOX material directories with their MIT notices. Verify game mounting separately.

## Commands and changelog

`packages/Skeeto-dev/Skeeto/Commands.txt` is a long-lived command index, not a changelog. Classify entries as ConCommand, ConVar, or launch option. Do not write version numbers. New entries must match registration code. If this version adds any of those, append them here before the user copies the package.

`packages/Skeeto-dev/Skeeto_更新日志.txt` is the changelog. Keep the existing format and append under 「新增 / 修改 / 修复」. Do not reorder or rewrite old entries. Diff user-visible changes from the last distributed version to this one. Unpublished trial-and-error during feature work is not listed separately. Fixes to an undistributed same-version package still use that last distributed baseline.

## Repository docs and Git

The repository tracks `docs/START_HERE.txt` and `docs/agent-guides/` only. Other `docs/` trees are local. Commit only the tracked docs this change actually touches.

`docs/START_HERE.txt` is an AI handoff note, not a changelog. Read or update it only for an explicit handoff. Local `docs/reference/` is a material index, not a source of constraints.

Repository Skills live in `.agents/skills/`. A scoped commit should include the Skills, assets, scripts, and packaging files this task changed. Check that directory explicitly; `git commit -a` is not enough. Leave unrelated dirty work alone. Do not commit caches, user configs, `.codex/handoffs/`, `src/skeeto/build.local.bat`, machine-absolute paths, or accidental `archive/` / unrelated large `assets/` files.

For authorized implementation work, agents may create scoped local commits on the development branch after review and verification and push them to the remote `dev` without asking again. Inspect the staged file list and diff before committing. Pushing `main` or any release branch requires explicit user authorization or an authorized release whose checks passed. Feature-branch release commits merge into the designated release branch before push. Check `git status` and HEAD after the operation.

Before a local commit or formal release, review affected behavior with `.agents/skills/skeeto-code-review/SKILL.md`. For memory access, Hooks, or query registration, run `python tools/check_memory_probes.py`. Prefer a reviewer who did not implement the change. Pure-doc commits do not need product tests.

## Game root

Startup needs only root `skeeto.dll` and `bin/wininet.dll`. Install and auto-update write those two DLLs into the game root, plus `Skeeto_更新日志.txt` when the menu opens it.

Workshop packages and update staging keep `VERSION.txt`, `SKEETO_WORKSHOP.txt`, `skeeto_apply_update.bat`, and the maintenance engine at package root. Published clients read the two short files before the consent dialog returns, without unpacking first. Auto-install does not run the bat; it runs the new engine from staging. Those files are not installed into the game root.

Do not create install receipts, readme folders, empty `skeeto_migrate_backup`, or unexplained files in the game root. After the game exits, install and update silently remove leftovers from the fixed list. Do not run that cleanup on the consent-dialog return path. In-progress `skeeto_update` staging is not an installed file; after success, do not spill it into the game root.

## Auto-update

Read this section when the change involves Workshop/VPK detection, VERSION/READY/markers, the updater, post-exit update, the load entry, or update-package layout.

- Do not put blocking work in Paint, FSN, CreateMove, or Event. Workers must not call engine APIs, cvars, commands, or entity interfaces. Hot paths only read already-prepared light state.
- Completion means target files are valid, version and marker values are legal, and the required DLLs are usable. READY is a protocol/semver/manifestHash receipt written by the new-package engine. Apply re-validates the critical payload and receipt. Creating a process is not proof the helper has taken over; confirm with StartedEvent and watch the helper exit. On failure, keep a retryable path; do not treat it as user refusal.
- The DLL discovers candidates, compares versions, collects consent, and validates the stable envelope. protocol=1 Prepare/Apply is implemented by `Skeeto/Maintain.ps1` from the new package in staging, so old DLLs do not have to understand future layouts. Do not rename this public entry in a way that breaks old triggers.
- Same-version candidates do not normally prompt. An existing READY or active transaction may recover or retry at the same version after recovery clears `active.json`. Lower versions are refused. Auxiliary-doc edits, damage, or locks do not block critical-file updates. Uninstall recognizes known core and proxy files and does not depend on a full-package registry. Recovery data keeps only fixed slots for unfinished transactions and is cleared after commit or recovery; ownership logs are deleted last. Uninstall does not accumulate history.
- Update regression must use the previous formal-release commit's real payload and trigger code. Do not fake an old version by rewriting the current artifact's version and rewrapping the manifest. Auto-update replaces prescribed targets from the new-package manifest only. It does not use old core, proxy, or marker identity as admission, and it does not run old DLLs to identify them. After a successful update with no pending recovery, same-version does not prompt again. A same-version changelog is shown once; Apply does not recreate that marker. Test entry: `tools/test_skeeto_released_update.py`.
- Protocol, updater, READY/marker, or cross-version changes also run `tools/test_skeeto_package_layout.py` and `tools/test_skeeto_update_reliability.py`. Load-entry changes run `tools/test_skeeto_l4n_bootstrap.py`.
- If an already-published DLL cannot enter the new flow, say so and give a manual path.
- Old-pump light probe reads package-root `SKEETO_WORKSHOP.txt` and `VERSION.txt`. Full probe reads root `skeeto.dll` and root `skeeto_apply_update.bat` (at least 400 bytes). The fixed log list reads root `Skeeto_更新日志.txt`. Keep these at package root. The new pump checks the stable update envelope; the shipped engine validates the critical payload and writes READY; the exit helper uses the in-stage maintenance engine. Auxiliary docs neither block the core nor create historical backups.
