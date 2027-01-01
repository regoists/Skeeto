# Release and update rules

Use the [root build gate](../../AGENTS.md) for ordinary code work. This guide owns installer assembly, release checks, and update behavior.

## Directories

| Path | Role |
| --- | --- |
| `packages/Skeeto-dev/` | Installer master: binaries, maintenance scripts, docs, DIY, PluginSDK, command index, and changelog |
| `packages/Skeeto/` | Untracked build output and source mirror; not an installer |
| Desktop `Skeeto_<version>/` | Player-facing copy made from the verified master, never the next version's source |
| `release/Skeeto_<ver>/` | Optional mirror of the desktop copy |

## Preset asset workflow

- From the core root, clone once: `git clone https://github.com/regoists/Skeeto-Assets.git Skeeto-Assets`. It is a separate Git repository, not a submodule. Core builds and CI do not need it.
- Check `git -C Skeeto-Assets status --short --branch` before editing. On clean asset `main`, sync with `git -C Skeeto-Assets pull --ff-only`. Edit shared files only in `Skeeto-Assets/assets/`; review, commit, and push in the asset repository. The core root's ignored `assets/` is for local archives, scratch work, and package outputs, not a second source of truth.
- To distribute an approved update, build the VPK from an identified, clean asset commit. Verify the archive contents against that commit, then attach the VPK to a separate [asset release](https://github.com/regoists/Skeeto-Assets/releases). Record the asset version, compatible core version, SHA-256, and credits/licenses. Do not commit generated VPKs or publish material without verified redistribution rights. An asset Git push does not publish a VPK.

## Versioning

`X.Y.Z`: X for a breaking rewrite, Y for a new module or major system, Z for a small feature, fix, or polish. Bump Z unless the user specifies Y or X. Do not bump or package desktop artifacts without the corresponding request. Git integration, a developer build, a desktop package, and actual GitHub/Workshop distribution are different states. Compare compatibility and changelogs against what players actually received.

## Release

A request to publish a formal Skeeto version authorizes the full GitHub release flow below, including fast-forward promotion to `main`, the version tag and public Release. Complete these actions automatically unless the user narrows the scope. A build, version edit, ordinary push or branch sync alone does not trigger publication. Workshop uploads and changes to formal desktop artifacts still need specific authorization.

Finalize the bilingual notes, [developer credit and contributor roster](#contributor-attribution) before building the release package so the installed changelog and GitHub Release credit the same people.

1. Change root `VERSION.txt` only if authorized. Run `cmd /c src\skeeto\build.bat`; it builds CacheHost → Core (embedded RCDATA), WinINet proxy, and Setup, refreshes the master and local outputs, then attempts development deployment. It does not create a desktop release or a same-content `necola.dll`. The CacheHost executable is not shipped separately.
2. Verify the master version, layout, manifest, new core/proxy hashes, and system x86 WinINet exports. Compare installed DLLs for a claimed deploy. Use `SKEETO_GAME_ROOT` or ignored `src/skeeto/build.local.bat` for machine paths. The exclusive-open probe checks the actual DLL targets, not merely the process list. A lock, failed migration, or failed byte verification can skip deployment with build exit 0; follow the root gate.
3. For an authorized desktop copy, use the verified master. To compress a prepared copy pass the version explicitly to `tools/pack_skeeto_desktop_zip_vpk.py`; it validates and packages one prepared folder, not a source/doc sync.

Git preserves package bytes because the manifest hashes critical payloads. Keep existing line-ending rules. Edit packaged documentation in place; do not regenerate tutorials from Markdown. The full hit-feedback Agent Skill must work in the packaged DIY tree with no development workspace. Update both the [repository authoring Skill](../../.agents/skills/skeeto-hit-feedback/SKILL.md) and the self-contained packaged `Skeeto/DIY/Agent Skills/skeeto-hit-feedback/SKILL.md`, including examples when the contract changes. The tracked `tools/sync_skeeto_dev.py` seeds a missing packaged Skill and syncs the validator, but preserves an existing packaged Skill. Check both copies; do not ship host-only UI metadata.

## Review

Use the repo code-review skill. Select tests by impact; skip unchanged update pipelines and do not repeat matching evidence. For runtime hooks/workers/cleanup, use the [live guide](l4d2-live-verification-and-ui.md) and state any missing evidence. `tools/tests/test_incremental_build.py` (optional `--index`) verifies rebuild scope and isolated deployment. A documentation-only package edit does not require rebuilding identical runtime binaries; validate the master and the exact files in the regenerated archive. For fixture setup see [Offline tests](../../tools/OFFLINE_TESTS.md). Core defaults to four compiler workers (`SKEETO_COMPILE_JOBS=1` is serial; 2–64 sets parallelism). For missing UCRT headers in x86 fixtures, check the Windows SDK and `INCLUDE` after `vcvarsall.bat x86`.

## Installer layout

- Run `Skeeto Setup.exe` from the complete extracted folder. It delegates install, repair, uninstall, and cleanup to `Skeeto/Maintain.ps1`; scripted maintenance supplies mode and target game path. Keep Windows PowerShell 5.1 (`powershell.exe`). Setup language follows locale; scripted maintenance accepts `-Language zh/en`.
- Keep scripts/docs/DIY under `Skeeto/`, except fixed package-root files old clients read. The full DIY Skill path and updater paths are compatibility contracts. Put custom game assets in their existing resource directory, not loose in the game root. Core Workshop ID: `3787239937`; preset assets: `3782512354`.
- For preset repacks compare inner VPK paths and attribution, not just archive names. `b17c7994` preserved 108 paths and both GVHBOX MIT notices; live mounting is a separate check.

## Commands and changelog

- Maintain `packages/Skeeto-dev/Skeeto/Commands.txt` as a command index, not release notes. Classify ConCommands, ConVars, and launch options, match the registration code, and omit version numbers.
- Whenever a code change affects players, update the matching Chinese and English notes in the same task, even if no commit or push is planned. Before committing or pushing, verify that the notes match the final behavior. Maintain the notes in `packages/Skeeto-dev/Skeeto_更新日志.txt`. Keep them under `## 未发布 / Unreleased` in the existing categories. Update an existing entry when refining the same change. Internal-only changes need no player-facing entry.
- Add the version number and release date only when preparing an authorized formal release. Check both languages against changes since the last distributed version and leave previously released entries intact.

### Changelog layout

Follow the bilingual layout of 2.2.28 in the tracked changelog. Within a version, keep the Chinese blocks together, followed by the English blocks.

- The section headings are `Skeeto核心：`, `预设素材包：`, `Skeeto Core:` and `Preset Asset Pack:`, in that order. Indent each with one tab. Omit both asset sections when the preset pack has no changes.
- Describe runtime behavior, menus and settings under Core. List additions, replacements and removals of files shipped by Skeeto-Assets under Preset Asset Pack. When a feature needs both, describe the feature and its dependency under Core and the actual artwork or sounds under the pack. Check both repositories and credit each contribution.
- Within each section, use `新增：`, `修改：`, `修复：` and `Added:`, `Changed:`, `Fixed:` in that order. Omit empty categories. Keep category labels and `- ` entries flush left. Match the order, meaning and credits across languages.
- Keep the version heading, sections, categories and entries consecutive. Do not insert blank lines between them. Preserve the existing separator before the next version. Check the resulting text in the file, including tabs and line breaks.

### Contributor attribution

Apply this convention to new work and the current Unreleased section. Keep the existing Added, Changed and Fixed categories. Put the credit after the sentence in both languages, using the same names in the same order.

```text
- 修复 Spitter 酸液范围轮廓隔墙显示的问题。 (@regoists)
- Fixed the Spitter acid outline showing through walls. (@regoists)
```

At release, append ` ——> ` and a bilingual developer credit to the version and date on the same line. Use `@display name (GitHub handle)` for each confirmed developer. This two-developer example illustrates the format.

```text
## X.Y.Z（YYYY-MM-DD） ——> 本次更新由 @regoists (regoists) 和 @西红柿炒蕃茄吖 (whistle003) 共同开发。Developed by @regoists (regoists) and @西红柿炒蕃茄吖 (whistle003).
```

- Verify who developed this update across the core and any included asset changes. Preserve an existing byline when replacing the Unreleased heading, reconcile it with the final changes, and use the same people in the same order in both languages. For one developer, omit `共同`. For three or more, separate earlier names with `、` in Chinese and commas in English, then join the final name with `和` and `and`.
- Use the contributor's preferred public name. Default to a confirmed GitHub handle. For local work, start with the Git author identity and match it to an established public name. For incoming work, check the original authors, co-authors and PR description. Respect requests for anonymity. Never publish private contact details or invent a handle from a display name. Ask about unresolved credits without blocking unrelated work.
- Give direct commits and PRs the same credit. List joint authors together, e.g. `(@alice, @bob)`. Preserve Git authorship and applicable `Co-authored-by` trailers through merges and squashes. Keep existing credits when refining a shared entry. Credit a separate fix or improvement to the people who made it.
- Before committing or pushing, check the changed entries against the actual work and compare the two languages. Keep other contributors' edits intact. Record non-code contributions such as testing, translation, documentation and artwork in the relevant PR, issue or commit so they can be credited without inventing player-facing changes.
- During release preparation, the releasing agent automatically builds one **本版本贡献者 / Contributors** block at the end of the bilingual version section. Start with the entry credits, then reconcile against `git log --no-merges <previous-release-tag>..<candidate> --format="%aN %s"`, co-authors, merged PRs and documented non-code contributions for that release. Include contributors to internal work too. Separate development from original artwork, sound, adaptation and other contributions by role. Keep the original creators credited even when a different developer integrated their work. Merge confirmed aliases, list each person once in first-appearance order and never rank by commit count. Refresh the block in place on retries.
- Before tagging, verify the developer credit, entry credits and final roster. Publish the same heading, entries and roster in the GitHub Release body and check the public credits alongside the attachments. Keep past credits when someone leaves the team.

## Repository docs and Git

Follow the [root authorization rules](../../AGENTS.md); review the staged list/diff and verify HEAD/status after Git operations. Include relevant tracked docs, Skills, and manifest changes only. Do not commit machine config, caches, handoffs, or unrelated assets. `docs/START_HERE.txt` is a handoff, not release notes; only it and `docs/agent-guides/` are maintained as tracked docs under `docs/`; `docs/LOGO.png` is also tracked.

## Game root

Startup needs only root `skeeto.dll` and `bin/wininet.dll`. Install and auto-update write those two DLLs into the game root, plus `Skeeto_更新日志.txt` when the menu opens it.

Workshop packages and update staging keep `VERSION.txt`, `SKEETO_WORKSHOP.txt`, and `skeeto_apply_update.bat` at the package root and the maintenance engine at `Skeeto/Maintain.ps1`. Published clients read the two short files before the consent dialog returns, without unpacking first. Auto-install does not run the bat; it runs the new engine from staging. Those files are not installed into the game root.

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

Use the fast-forward promotion procedure below. Check the [effective rules for main](https://api.github.com/repos/regoists/Skeeto/rules/branches/main) at promotion time. [Windows x86 CI](../../.github/workflows/windows-x86.yml) is a project verification gate; its existence does not by itself make it a required GitHub status check. For a formal release, continue to publication after promotion succeeds.

- Fetch both remote branches and record the exact `origin/dev` SHA for the candidate. Confirm `git merge-base --is-ancestor origin/main <candidate-sha>` succeeds. Stop and review if the branches diverged; do not force-push.
- Check **Windows x86 verification** for the exact **dev push SHA**. For code changes and version bumps, require a successful run with both `fixtures` and `offline` passing after preflight. They run in parallel. Documentation and changelog-only changes skip native builds. Skill documentation and metadata run the skill check. Changes confined to registered standalone test scripts run only the fixtures. Check any required live validation separately.
- For a formal release or an explicitly requested promotion, push that same SHA to `refs/heads/main` without force. Verify the SHA on both remote branches. Check the main push result. For code changes, `main` reuses a successful `dev` push for that exact SHA only if both jobs passed. A missing, skipped or unconfirmed result triggers normal verification. Do not rerun a verified build manually.
- If a regression ships to main, create a revert or forward-fix on dev, verify it, and promote that new commit. Do not reset or force-push a protected branch.

Do not enable **Require a pull request** while the owner relies on direct fast-forward promotion and exact branch SHA parity. A required status check from GitHub Actions can be evaluated separately before mandating PRs; verify the observed check context and whether it accepts a passing dev push for the candidate before enforcing it. Any ruleset change needs explicit owner approval and an agreed recovery path. See [GitHub's available rules](https://docs.github.com/en/repositories/configuring-branches-and-merges-in-your-repository/managing-rulesets/available-rules-for-rulesets).

## Publish the verified version

1. After the dev verification and main promotion checks pass, create and push an annotated `vX.Y.Z` tag at the verified release SHA. Confirm the remote tag resolves to that commit. Reuse a matching tag on retry. If it points elsewhere, stop and report the conflict. Never move a published tag.
2. Publish a GitHub Release named `Skeeto X.Y.Z` for that tag. Use the matching bilingual changelog section including its [developer credit and contributor roster](#contributor-attribution) and attach the verified `Skeeto_X.Y.Z.zip` and `Skeeto_X.Y.Z.vpk`. Staging a draft during verification is fine. Link the compatible preset pack from the separate asset repository.
3. Verify the public release, tag, filenames, sizes and SHA-256 digests against the prepared files. Report the release URL and commit. If interrupted, check the existing tag, draft and attachments before resuming. Report any unfinished step explicitly.
