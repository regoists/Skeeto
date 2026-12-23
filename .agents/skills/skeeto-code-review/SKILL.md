---
name: skeeto-code-review
description: Use when reviewing Skeeto changes or a release candidate, investigating cross-module performance, crash, isolation or code-structure risks, or checking an authorized change before commit.
---

# Skeeto code review

Use current [project rules](../../../AGENTS.md), the task's actual baseline and the affected call chain. Keep a small review small. Widen it when a shared contract or symptom crosses modules. Choose checks by risk without requiring a report template, review agent or second pass.

## Scope and evidence

- **Pre-release:** Confirm the previous really released version's commit/payload and distribution record. Cover commits after that baseline plus this round's staged, unstaged, related untracked, deleted, and renamed files. Building a desktop package or bumping a version does not prove distribution. Do not mechanically use `HEAD~1` or a merge-base. If a reliable baseline is missing, review what can be determined, report the gap, and ask only when the ambiguity is necessary.
- **Local change:** Follow the user-named feature/files/commits and this round's content into callers, shared state, and cleanup. Other dirty work is not auto-included; committed work from this round must not be skipped.
- **Whole project:** Build a coverage list from the current module map; record read, unread, and unverified batches. Local symptoms expand along dependencies; do not claim the first batch covers everything.
- At start, record baseline, HEAD, and file/change sources; when concurrent edits exist, identify content as needed. Before delivery, only re-review new or changed parts and reuse evidence that still matches the final content. An unchanged HEAD does not prove an unchanged working tree. When the baseline is not an ancestor, compare by the real relationship; do not guess full coverage.
- Review is read-only by default; do not auto-switch branches, stash, edit, build/deploy, or commit. When the user has authorized a fix/release, continue the necessary work. Design fixes inside authorization do not need re-confirmation; out-of-scope refactors are reported separately.

## Follow the call chain

Trace entry → thread and frequency → producer → consumers → invalidation and cleanup. Search in both directions when a helper, event, shared snapshot or setting changes. Follow only affected branches.

- **Identity and transitions.** Separate the entity on screen, its controlling player and the population used for decisions. A takeover can affect HUD rows, counts and audio differently. Test the before, intermediate and settled states that matter, including a cleared association, duplicate event, return, team change or real disconnect. Check that suppression eventually ends. For engine semantics start with the [source guide](../../../docs/agent-guides/l4d2-source-reference.md).

- **Hot paths:** Scans, Trace, loops, sorts, queues, resource creation, and retries have ceilings. Read shared-helper implementations; check syscalls, locks, allocation, IO, and expensive log arguments while off. Caches need correct fill gating, lifetime, ceiling, and cleanup. Default-off does not prove cheap when on.
- **Defense:** Use the four questions in the performance guide section "Basis, cost, and bounds for defensive checks": failure scenario, existing guarantees, frequency × cost, and failure behavior. Keep real boundaries; change repeated expensive checks; note cheap cold-path redundancy. Ordinary no-target/off branches do not require new diagnostics; abnormal failures prefer existing fault counters. For memory access, Hooks, or query registration, run `python tools/check_memory_probes.py`.
- **Crash and ABI:** Check lengths/indexes, entity identity/generation, Hook original functions and re-entrancy, missing dependencies, and partial init. Signatures/vtable/offset/patches follow the reverse-engineering guide against the target x86 module, call contract, and failure degradation. Readable/executable or an SDK declaration does not prove ABI. Safety hardening also verifies normal-path equivalence and no wrong call/write on failure; do not rewrite a normal coexistence chain while hardening.
- **Threads and lifecycle:** Engine interfaces without thread-safety proof stay on known game/Paint threads; Event/recv enter bounded queues. Check ownership, cross-thread publish, cancel, release order, enable/disable/reopen, map change/disconnect, player lifetime, and process exit. Old snapshots/restores must not write back into new objects or unloaded modules.
- **Feature isolation:** From consumers, reverse-check producers, Wanted, and async work. Hiding paint alone does not prove scans/sounds/commands stopped. New active features default off; missing-key defaults and user settings must be correct. Off allows bounded cleanup and shared work still required by other consumers; do not clear shared needs incorrectly.
- **Fallback semantics:** Distinguish user-off, explicit empty config, missing resources, and execution failure. Fallback must not bypass an explicit channel switch or resource source. Existing contracts such as same-package inheritance or send-path degradation are confirmed along the call chain; do not delete them just because the name contains "fallback."
- **Client and wiring:** Remote-server data/event coverage cannot be inferred from a server plugin. Check related modes, human/bot, spectate/idle, spawn, and entity reuse. Settings/menus check paint/input, page count/return, save/load, defaults, and localization. Resources check GAME/VPK/loose files, missing assets, and MOD coexistence. HUD visuals may additionally use `$skeeto-hud-design` when needed.
- **New or moved core TUs:** Resolve paths with `tools/skeeto_core_paths.locate` / DOMAIN_LAYOUT. Confirm `python tools/generate_core_sources.py --check` still matches disk (do not hand-edit the generated ClCompile block; the curated `packages/Skeeto/source` mirror is not the full compile set).

## Structure

Review placement for every change that adds code, not only for refactors. A correct patch in the wrong owner is a finding. Apply [placement before code](../../../AGENTS.md#placement-before-code) and run `python tools/check_structure.py` plus `python tools/check_core_dependencies.py --check`; a green gate only proves nothing got numerically worse.

Judge the diff as if the surrounding code did not already look that way:

- **Owner:** Would someone looking for this feature open this file first? New state or settings in the bus, a legacy `system/` directory or another feature's file need a stated reason.
- **Growth:** Did the change add a branch on style, mode or kind to shared code? How many places must the next variant touch? Two or more shared dispatch points call for a per-variant unit or table.
- **Imitation:** Did it copy a nearby pattern (bus `extern`, accessor added only to reach a global, duplicated helper, header-only implementation, catch-all bridge) without checking that the pattern is still wanted?
- **Truthful names:** Do file, directory and symbol names still describe their consumers after this change?
- **Budget edits:** Treat any raised value in `tools/structure_budget.json` as a finding until its reason shows one cohesive responsibility. Check that code was not moved to unmeasured file types or compressed to pass.
- **Moves:** A refactor must delete the old path, carry state and cleanup with the callers, add no extern or include cycle, and prove behavior equivalence. A file split that keeps shared mutable globals is not an ownership change.

Report structural findings separately from runtime defects, with the cheaper placement. Out-of-scope debt is one or two lines, not a silent rewrite.

## Verification and delivery

- Use the [offline test guide](../../../tools/OFFLINE_TESTS.md) to choose fixtures. Search `tools/tests` for changed symbols and their extraction boundaries, including adjacent functions used as delimiters. A shared helper may break a fixture outside its own feature profile. Exercise production behavior, the original failure, the normal path and side effects. A missing block is a test failure. Repair stale fixtures only in an authorized change. Never change correct behavior to satisfy a stale assertion.
- For performance symptoms, measure before judging a fix. Report static bounds, offline tests, build/deploy, live behavior, and performance data separately; state untested gaps. Do not treat a green compile as proof of no crash, and do not promise zero cost or safety in every environment.
- Lead with blockers, then reachable findings by severity. Give file and line, triggering conditions, impact and supporting evidence. Separate new regressions, pre-existing issues and optional suggestions. If nothing blocks, state actual coverage and any consequential gaps.
- Before commit/release, run the defensive self-check above on this round's code, briefly state substantive conclusions, and do not invent per-null-check scorecards or extra proof files. Prefer a reviewer who did not implement the change when practical; multi-agent review is not required. At triage wrap-up, remove temporary diagnostics with no consumers; keep necessary abnormal observation and offline regressions.
- For delivery follow [release and updates](../../../docs/agent-guides/release-and-updates.md). Check the exact staged diff. Player-visible development changes need matching Chinese and English Unreleased entries. Internal-only work needs no release note. Reserve versions and dates for release. When CI matters verify the run for the actual pushed SHA. Keep local tests, remote CI, promotion, package verification and publication distinct.
- For package changes compare the master, generated output and shipped content relevant to the request. Check the self-contained player Skill when its contract changes. Shared assets have their own Git history and VPK distribution. Neither a core push nor an asset commit establishes which assets players received.

This Skill maintains review method and easy-to-miss risks only. Concrete rules, the module map, and release flow stay in their sources of truth—do not copy them into long tables or version ledgers here.
