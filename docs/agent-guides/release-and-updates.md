# Release and update rules

Use the [root build gate](../../AGENTS.md) for ordinary code work. This guide owns installer assembly, release checks, and update behavior.

## Directories

| Path | Role |
| --- | --- |
| `packages/Skeeto-dev/` | Installer master: binaries, maintenance scripts, docs, DIY, PluginSDK, command index, and changelog |
| `packages/Skeeto/` | Untracked build output and source mirror; not an installer |
| Desktop `Skeeto_<version>/` | Player-facing copy made from the verified master, never the next version's source |
| `release/Skeeto_<ver>/` | Optional mirror of the desktop copy |

Keep asset sources and prepared preset archives under the Git-ignored `assets/` directory. Distribute completed preset archives as release attachments when authorized; publish their version and SHA-256 with the download. Builds and CI do not require local asset archives.

## Versioning

`X.Y.Z`: X for a breaking rewrite, Y for a new module or major system, Z for a small feature, fix, or polish. Bump Z unless the user specifies Y or X. Do not bump or package desktop artifacts without the corresponding request. Git integration, a developer build, a desktop package, and actual GitHub/Workshop distribution are different states. Compare compatibility and changelogs against what players actually received.

## Release

1. Change root `VERSION.txt` only if authorized. Run `cmd /c src\skeeto\build.bat`; it builds CacheHost → Core (embedded RCDATA), WinINet proxy, and Setup, refreshes the master and local outputs, then attempts development deployment. It does not create a desktop release or a same-content `necola.dll`. The CacheHost executable is not shipped separately.
2. Verify the master version, layout, manifest, new core/proxy hashes, and system x86 WinINet exports. Compare installed DLLs for a claimed deploy. Use `SKEETO_GAME_ROOT` or ignored `src/skeeto/build.local.bat` for machine paths. The exclusive-open probe checks the actual DLL targets, not merely the process list. A lock, failed migration, or failed byte verification can skip deployment with build exit 0; follow the root gate.
3. For an authorized desktop copy, use the verified master. To compress a prepared copy pass the version explicitly to `tools/pack_skeeto_desktop_zip_vpk.py`; it validates and packages one prepared folder, not a source/doc sync.

Git preserves package bytes because the manifest hashes critical payloads. Keep existing line-ending rules. Edit packaged documentation in place; do not regenerate tutorials from Markdown. The full hit-feedback Agent Skill must work in the packaged DIY tree with no development workspace. Merge packaged Skill changes before running `tools/sync_skeeto_user_skills.py`; ship required validators, not optional host UI metadata.

## Review

Use the repo code-review skill. Select tests by impact; skip unchanged update pipelines and do not repeat matching evidence. For runtime hooks/workers/cleanup, use the [live guide](l4d2-live-verification-and-ui.md) and state any missing evidence. `tools/tests/test_incremental_build.py` (optional `--index`) verifies rebuild scope and isolated deployment. Core defaults to four workers; `SKEETO_COMPILE_JOBS=1` is serial, 2–64 sets parallelism. UI IDs regenerate only when ID order/content changes; text-only edits need not trigger a full rebuild. For missing UCRT headers in x86 fixtures, inspect `INCLUDE` after `vcvarsall.bat x86` before blaming source changes.

## Installer layout

- Run `Skeeto Setup.exe` from the complete extracted folder. It delegates install, repair, uninstall, and cleanup to `Skeeto/Maintain.ps1`; scripted maintenance supplies mode and target game path. Keep Windows PowerShell 5.1 (`powershell.exe`). Setup language follows locale; scripted maintenance accepts `-Language zh/en`.
- Keep scripts/docs/DIY under `Skeeto/`, except fixed package-root files old clients read. The full DIY Skill path and updater paths are compatibility contracts. Put custom game assets in their existing resource directory, not loose in the game root. Core Workshop ID: `3787239937`; preset assets: `3782512354`.
- For preset repacks compare inner VPK paths and attribution, not just archive names. `b17c7994` preserved 108 paths and both GVHBOX MIT notices; live mounting is a separate check.

## Commands and changelog

- Maintain `packages/Skeeto-dev/Skeeto/Commands.txt` as a command index, not release notes. Classify ConCommands, ConVars, and launch options, match the registration code, and omit version numbers.
- In the packaged changelog, append user-visible changes since the last distributed version under the existing bilingual categories. Do not rewrite past entries or list unpublished trial-and-error separately.

## Repository docs and Git

Follow the [root authorization rules](../../AGENTS.md); review the staged list/diff and verify HEAD/status after Git operations. Include relevant tracked docs, Skills, and manifest changes only. Do not commit machine config, caches, handoffs, or unrelated assets. `docs/START_HERE.txt` is a handoff, not release notes; only it and `docs/agent-guides/` are maintained as tracked docs under `docs/`.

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
- Update regression must use the previous formal-release commit's real payload and trigger code. Do not fake an old version by rewriting the current artifact's version and rewrapping the manifest. Auto-update replaces prescribed targets from the new-package manifest only. It does not use old core, proxy, or marker identity as admission, and it does not run old DLLs to identify them. After a successful update with no pending recovery, same-version does not prompt again. A same-version changelog is shown once; Apply does not recreate that marker. Test entry: `tools/tests/test_skeeto_released_update.py`.
- Protocol, updater, READY/marker, or cross-version changes also run `tools/tests/test_skeeto_package_layout.py` and `tools/tests/test_skeeto_update_reliability.py`. Load-entry changes run `tools/tests/test_skeeto_l4n_bootstrap.py`.
- If an already-published DLL cannot enter the new flow, say so and give a manual path.
- Old-pump light probe reads package-root `SKEETO_WORKSHOP.txt` and `VERSION.txt`. Full probe reads root `skeeto.dll` and root `skeeto_apply_update.bat` (at least 400 bytes). The fixed log list reads root `Skeeto_更新日志.txt`. Keep these at package root. The new pump checks the stable update envelope; the shipped engine validates the critical payload and writes READY; the exit helper uses the in-stage maintenance engine. Auxiliary docs neither block the core nor create historical backups.

## Promote a verified dev commit to main

Keep the existing fast-forward release path. The public [effective rules for main](https://api.github.com/repos/regoists/Skeeto/rules/branches/main) permit it and protect against branch deletion and non-fast-forward updates. The current workflow covers pushes and pull requests to both branches once its configuration is present there; that coverage alone is not a server-enforced merge gate.

- Fetch both remote branches and record the exact `origin/dev` SHA for the candidate. Confirm `git merge-base --is-ancestor origin/main <candidate-sha>` succeeds. Stop and review if the branches diverged; do not force-push.
- Check the **Windows x86 verification** workflow's `offline` job succeeded for that exact **dev push SHA**, not merely the last green run or a different PR merge SHA. A queued or cancelled run is not a pass. Check for any still-required live validation separately.
- With explicit promotion approval, push that same SHA to `refs/heads/main` without force. Verify the SHA on both remote branches. Verify the main push run as a second check, not as a substitute for checking dev first.
- If a regression ships to main, create a revert or forward-fix on dev, verify it, and promote that new commit. Do not reset or force-push a protected branch.

Do not enable **Require a pull request** while the owner relies on direct fast-forward promotion and exact branch SHA parity. A required status check from GitHub Actions can be evaluated separately before mandating PRs; verify the observed check context and whether it accepts a passing dev push for the candidate before enforcing it. Any ruleset change needs explicit owner approval and an agreed recovery path. See [GitHub's available rules](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-rulesets/available-rules-for-rulesets).
