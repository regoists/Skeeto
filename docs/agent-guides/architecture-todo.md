# Architecture backlog

Baseline: the review covered ac56a33; planning was checked again after the platform split at 2f1ce0d0.

## First batch

- [x] Make directly observable include rules executable: prevent Shared and Platform from gaining reverse dependencies on feature code, and fail on unconditional literal file cycles. Keep conditional candidates and domain-level edge counts advisory. Test both pass and fail cases.
- [x] Put Fast Load's controllers, experiments, load timer and game-thread pump under one loading owner. Keep current settings persistence, hook entry points and defaults. Expose read-only runtime status to its settings page instead of including controller implementations.
- [x] Configure the existing Windows workflow to run on main pushes and PRs targeting main as well as dev. Do not change GitHub protection settings as part of this patch.

## Follow-up batch

- [x] Fast Load: the loading owner now holds the runtime mailboxes and local level/transition state. The bus supplies pre/post-native lifecycle calls, the event adapter forwards the transition event, and menus/console submit requests. The production-phase fixture covers missed Paint across two levels; the native completion fixture verifies cleanup without another Paint.
- [x] Game events: documented the listener/dispatch boundary and moved MainUI archive policy into the battle-capture owner. The fixture verifies both sides of chapter settlement and preserves the existing timing and capture gates.
- [x] Menu pilot: moved volume-page painting to `skeeto_sound_volume_menu.cpp`. An isolated MSVC x86 comparison on one workstation found the old implementation header in six compiler dependency logs; a now-private paint edit recompiles one object, not six. The shared row contract still fans out to six. Registry/discovery and native paint/input/return/settings fixtures passed; the measurement excludes linking and runtime performance.
- [x] Main promotion: [reviewed the effective branch rules and documented the required verification and recovery procedure](release-and-updates.md#promote-a-verified-dev-commit-to-main). Keep non-forced fast-forward promotion of the exact green dev SHA. No GitHub rules or branches were changed by the policy review.

## Not scheduled

- Do not freeze the full current include graph or infer feature ownership from file counts. Use the module map plus review for state ownership. Avoid blanket conditional-cycle failures.
- Do not split ClientRuntime, menu pages or the background decoder by line count.
- Keep compiled radar artwork as data unless measured clean-build or payload costs justify a format change. Do not rewrite Git history for the retired assets.
