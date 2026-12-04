# New feature module checklist

Follow this checklist when adding a feature or moving one out. Structure red lines are in `AGENTS.md`; the directory source of truth is `src/skeeto/core/DOMAIN_LAYOUT.md`; move-out mechanics are in `proxy-decomposition.md`.

## Placement

1. Choose a **first-level domain** (`hud` / `clientux` / `view` / `menu` / `settings` / `platform` / …).
2. Choose a **second-level subdomain** (for example `clientux/combat`, `hud/ammo`, `menu/pages`). If unsure, record it in DOMAIN_LAYOUT as unclassified first; do not drop it back into `bus/`.
3. Includes use domain-relative paths: `#include "clientux/combat/skeeto_foo.h"`. Do not rely on several `AdditionalIncludeDirectories` entries colliding on the same name.

## Required deliverables

| Item | Requirement |
| --- | --- |
| Settings | `*_settings` under `settings/` plus `SkeetoSettingsRegister`; the bus does not double-write the same key |
| Runtime | A real `.cpp`; one writer for mutable state; enable/disable, map-change, disconnect, and exit cleanup stay inside the module |
| Menu | When UI is needed, provide `*MenuPaint`/`*MenuKey` under `menu/pages/`; the bus only forwards |
| Switch | New active features default off; when `Wanted()` is false there is no dedicated hot-path work |
| Public header | A narrow API or `*_externs.h`; `*_bus_externs.h` only what bus dispatch needs |
| Host | `bus` only adds Hook/Paint/Event call sites and does not enlarge the `host.h` scar |
| Compile registration | Put the `.cpp` on disk, then `python tools/generate_core_sources.py --write` (or let `build.bat` run the generator). Use `--check` to fail on drift; do not hand-edit the generated ClCompile block. `packages/Skeeto/source` is a curated copy; new modules are not added there by default |
| Module map | Add/adjust the responsibility and search-symbol row in `module-performance-and-structure.md`; paths are hints—disk + DOMAIN_LAYOUT win if they disagree |

## Banned

- Putting state back into `skeeto_client_runtime.cpp` or `skeeto_host.h` for convenience
- Including another domain's `*_bus_externs.h` and using it as an ordinary API
- Splitting TUs by filename alphabet; bundling an unrelated feature into the same change

## Acceptance

`cmd /c src\skeeto\build.bat` is green; run the related targeted checks; use `measure_proxy_tu.py` to see whether the bus grew fat again.
