# Architecture backlog

Baseline: the review covered ac56a33; planning was checked again after the platform split at 2f1ce0d0.

## First batch

- [x] Make directly observable include rules executable: prevent Shared and Platform from gaining reverse dependencies on feature code, and fail on unconditional literal file cycles. Keep conditional candidates and domain-level edge counts advisory. Test both pass and fail cases.
- [x] Put Fast Load's controllers, experiments, load timer and game-thread pump under one loading owner. Keep current settings persistence, hook entry points and defaults. Expose read-only runtime status to its settings page instead of including controller implementations.
- [x] Configure the existing Windows workflow to run on main pushes and PRs targeting main as well as dev. Do not change GitHub protection settings as part of this patch.

## Next, when the boundary is clear

- [ ] Inventory the remaining Fast Load globals written from Host, events and commands. Move one lifecycle responsibility at a time, preserving the relative order of load start/finish, local level edges and shutdown; test native finish without a Paint callback. Avoid new hook/patch behavior in an ownership change.
- [ ] Document which events are engine subscription/dispatch and which are feature policy. Extract one verified feature consumer as a pilot; do not duplicate Host or redesign all event delivery together.
- [ ] Measure an edit/rebuild of one large menu page. If a shared implementation header expands the rebuild fan-out, move that page's implementation to its owner and keep a narrow entry point; verify paint, input, return, settings and discovery together.
- [ ] Review main's required CI/PR policy separately. Preserve the current fast-forward delivery path until a compatible merge procedure and recovery path are agreed; enabling CI alone does not enforce a merge rule.

## Not scheduled

- Do not freeze the full current include graph or infer feature ownership from file counts. Use the module map plus review for state ownership. Avoid blanket conditional-cycle failures.
- Do not split ClientRuntime, menu pages or the background decoder by line count.
- Keep compiled radar artwork as data unless measured clean-build or payload costs justify a format change. Do not rewrite Git history for the retired assets.
