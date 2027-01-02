# Moving feature ownership out of the bus

Use this guide for a scoped extraction, not a new repository-wide migration. Follow [project boundaries](../../AGENTS.md), the [module map](module-performance-and-structure.md#hot-paths-and-module-map), and [placement checklist](feature-module-checklist.md). Retain behavior, MSVC x86/C++17, Hook ABI, and thread ownership.

## Move one complete call chain

1. Identify the feature's settings, state, cache, callers, dependencies, and cleanup. Keep any shared contract needed by the destination (type, flag, Trace, enum) in a narrow reusable boundary before moving.
2. Move the feature into its owning domain's real `.cpp` and narrow header. Do not introduce include-time implementation fragments as a substitute for linking a new implementation TU; preserve existing scoped templates when they are unrelated. Put business declarations in the owning module or its domain header; `*_bus_externs.h` is for the bus and owning TU, not another domain's API. Include the specific engine adapter from `bus/helpers/`. Keep Paint observations, thread identity and feature gates separate. A header for one service must not re-export other services for convenience.
3. Keep `skeeto_proxy.cpp` as thin DllMain; `skeeto_client_runtime.cpp` retains shared dispatch and ordered startup/shutdown. Do not slice Paint, events, menu, or settings across coupled seams. Do not use alphabet cuts, broad `selectany` or extern bags, a new framework/plugin kernel, or CMake to make a split possible. Keep large structural moves separate from feature work.
4. Build and run targeted checks before the next move; use `python tools/verify_refactor.py` for cross-domain changes and `python tools/measure_proxy_tu.py` for trend (`bus_expanded_tu`, thin entry TU), not a line-count gate. Update the module map; check off/on behavior and relevant reset edges against baseline.

## Settled and deferred paths

- Earlier bulk migrations are closed. Follow the [current domain layout](../../src/skeeto/core/DOMAIN_LAYOUT.md) or adjust boundaries when verified ownership warrants it; do not relocate for line count alone.
- Settings modules own registration and per-key parsing/saving/defaults. The settings owner prepares one complete byte snapshot. Only the writer handles runtime file replacement, retries and the orderly final drain. The host orders initial loading and the first synchronous drain before input. Preserve read length, duplicate-key behavior, save order, and comments.
- Whole-span menu/late split failed: shared mode tables/enums, `XhairT`, function typedefs, and `g_*` crossed the cut lines. Both surgical extern hoisting and a broad `selectany` header failed the build. Move the state with its feature instead.
- Historical one-shot migration scripts (e.g. `tools/_phase2_*.py`) are not maintenance entry points.

## Include audit and verification

Run `python tools/check_core_dependencies.py` for cross-domain file-edge counts and examples of literal include cycles. This is a lexical graph, not compiler dependency data: it does not resolve macros or evaluate conditions. Domain-level mutual edges alone are not C++ include cycles. `--check` enforces Core-relative include paths and rejects direct cross-domain business imports of `*_bus_externs.h`. It also rejects new reverse imports into Shared and Platform (one exact legacy Shared-to-HUD edge remains) and cycles made only of unconditionally spelled includes. Conditional cycles and domain edge counts are reports, not a compiler dependency or ownership proof.

Select checks from [Offline tests](../../tools/OFFLINE_TESTS.md); `python tools/verify_refactor.py --list` shows available checks and profiles. CI does not substitute for in-game acceptance.

When changing a fixture that searches a concatenation of several source files, move its assertions to the actual owning file where practical. Text found somewhere in a concatenated tree does not prove that the correct module still owns it.
