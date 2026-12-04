# proxy / bus move-out guide

This file explains **how** to move features out of the bus into high-cohesion modules.  
Structure red lines follow `AGENTS.md`. **File responsibilities and symbol entry points** are maintained only in the module map in `module-performance-and-structure.md`. This file does not copy the long file list.

Goal: lower maintenance and incremental-build cost **without changing user-visible behavior**. Keep MSVC x86, C++17, the existing `build.bat`, Hook ABI, and thread ownership.

Measurement: `python tools/measure_proxy_tu.py` (watch `bus_expanded_tu` first; `proxy` entry thinness is the regression check).

## Role split

| Layer | Document | Use |
| --- | --- | --- |
| Red lines | `AGENTS.md` | Cross-task constraints such as behavior equivalence, cohesive modules and single-writer ownership, hot paths, and exit |
| Ownership source of truth | Module map in `module-performance-and-structure.md` | Who owns settings, state, resources, and cleanup; look up symbols and files |
| Move-out mechanics | This file | How to move, what is banned, what is deferred, and which paths are disproven |

End state: a feature module owns its settings, runtime state, and resources, and handles enable/disable, map change, disconnect, and exit invalidation and cleanup. One mutable state has one writer. Cross-module traffic uses a narrow entry point or a read-only snapshot. The host only does DLL startup, engine wiring, event and paint dispatch, and shared exit order. Shared headers keep only interfaces real consumers need.

## Principles

1. **Move the whole feature**: data, entry points, caches, callers, and cleanup edges of the same feature move together. Do not take a menu helper along just because it happens to sit in the middle.
2. **Narrow boundary**: across TUs, expose only a narrow API or a read-only snapshot. Business `g_opt*` goes into the module `*_externs.h` or a domain header; the bridge and `skeeto_host.h` do not accumulate business state. If a move would enlarge business externs, create a bidirectional include, or hand feature state back to the host, fix the boundary first.
3. **Host stays cross-checkable**: `skeeto_proxy.cpp` is only a thin DllMain. `skeeto_client_runtime.cpp` keeps Hooks, Paint dispatch, the event router, and menu/settings dispatch whose full lifecycle has not moved yet. Do not slice menu, settings, and events into pieces that are hard to cross-check just to cut line count.
4. **One piece at a time**: one call chain per batch. Start the next piece only after that stage's `build.bat` passes. Do not cut a large chunk first and repair dependencies afterward.
5. **Contract first, then move**: when a type, FCVAR, Trace, or weapon enum is missing, land a shared header or a narrow API before cutting the feature out.
6. **Prefer a real TU**: the destination is a real `.cpp` plus a narrow `.h`. `.inc` is generated output only. A transition cut may follow a feature banner. Do not blindly cut the next banner through a huge hollow region.
7. **Line count is only a trend**: do not zero-cut for line count or a filename prefix. New move-outs follow `core/DOMAIN_LAYOUT.md`. Do not do another large move just to reduce line count.

## Banned

- Splitting into `proxy_a.cpp`… by alphabet or any other mechanical rule
- Introducing a framework, reflection, or a plugin menu kernel in order to split; switching to CMake for structure
- Adding a feature and doing a large move in the same change (a structure round does structure only)
- Enlarging the Extract scar region of `skeeto_host.h`
- Forcibly hoisting or lowering the menu monolith, or doing a whole-span three-way split across cut planes, while shared symbols and types are still coupled (already verified to break the build)
- Pretending to decouple by lifting a large `selectany` shared header or unclassified `extern`s

## Deferred (move again only when the condition holds)

| Item | Reason | Condition to move again |
| --- | --- | --- |
| Moving `SaveSettings` out as a whole | Serialization order is interleaved with writes from multiple modules | Each published key already has a single parse, validate, and save owner, and the host only orchestrates |

Menu and settings still inside the bus keep moving **by actual ownership**. Reads keep the fixed-length and duplicate-key rules. The save transaction owns the temp stream, comments, and atomic replace. The host serializes in the original order.

## Disproven (do not retry)

- **Menu+late whole-span three-way split** (about 26k/22k/23k): the anchors can be cut, but shared state across the cut planes is too dense (menu tables and enums, `XhairT`, function-pointer typedefs, and a large set of `g_*`). The `extern` surgical hoist and the aggressive `selectany` shared header both failed to build green and were reverted. First put shared state in one TU, or move state together with its implementation as feature satellites, then shrink the bus.
- Historical one-shot failure archives in the main workspace, such as `tools/_phase2_*.py`, are not day-to-day maintenance scripts.

## Current progress (short ledger)

Cross-check files against the module map. The table below records stage conclusions only.

| Stage | Status | Notes |
| --- | --- | --- |
| P0 measurement and thin entry | Done | `skeeto_proxy.cpp` is extremely thin; the measurement script is usable |
| Real feature-TU move-out | Mostly done | Most HUD, ClientUx, editor, and settings read/save units are linked on their own; details are in the module map |
| Mature-4 domain directories | Done | Phase G feature domains plus the 2026-12-04 root narrowing into `chapstats/`, `platform/`, and `shared/`; see `core/DOMAIN_LAYOUT.md` |
| Large `git mv` into domain directories | Done | Do not do another large move for domain layout itself unless `DOMAIN_LAYOUT` changes |
| Compile list | Done | `generate_core_sources.py` (`cad97fae`) writes ClCompile from on-disk `core/**/*.cpp`, removing the maintenance tax of hand-syncing three lists for every new module. The curated source mirror still checks only entries it already has |
| Mature-5 settings registry | Mostly done | Keys go through Register/SaveAll/LoadDispatch. D3 (`3e0ad56f`) pulls the missing-key baseline into each module's `ResetDefaults` before the ini is opened. The host still orchestrates LoadBegin/End, clamping, cross-module mutual exclusion, and atomic save |
| Mature-6 structure contract | Done | P0–P5 + F1/F2; P1 conditional debt D1–D4 (`4fece005`/`3e0ad56f`) |
| Behavior equivalence | Pending live check | An offline build and passing fixtures do not replace a same-condition comparison on the user's machine |

Scale reference (these numbers move; trust a fresh script run): baseline `1afbe27` proxy was about 70,000 physical lines; Phase G/H `11983`; Mature-6 F1 `7388`; after the P1 debt close-out **`bus_expanded_tu=6990`**; `verify_refactor` **23/23**. Offline paths follow `tools/skeeto_core_paths.py`.

Transition: `*_bus_externs.h` is only for the bus and the owning TU. `MenuPaintEngine` and the NetGraph vanilla snapshot already live in the owning domain. The `SaveSettings` atomic entry and the post-read mutual exclusion stay on the host under Deferred above. The end state is still module-owned state plus a thin host dispatcher.

## Acceptance each stage

1. `cmd /c src\skeeto\build.bat` passes. Run targeted checks for what the stage touches. When the change crosses domains, also run `python tools/verify_refactor.py`.
2. Record metrics with `python tools/measure_proxy_tu.py`. Update entry symbols and ownership in the module map. **Do not** copy the long file table back into this file.
3. With the related switches at their default off, there is no extra hot-path work. Enable/disable, map change, disconnect, and exit edges are still handled by the module.
4. Behavior comparison and deploy gates follow the current task plan and `AGENTS.md`. A matching hash proves artifact identity only, not live equivalence.
