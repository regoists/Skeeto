# New feature module checklist

Read the [root ownership rules](../../AGENTS.md) and [domain layout](../../src/skeeto/core/DOMAIN_LAYOUT.md). For moving an existing owner, use the [bus guide](proxy-decomposition.md).

- **Place it.** Choose domain and subdomain (e.g. `clientux/combat`, `hud/ammo`, `menu/pages`). If unclear, record it as unclassified in the layout rather than dropping it into the bus. Use domain-relative includes, not extra competing include roots.
- **Wire applicable parts.** Runtime is a real `.cpp`; keep state, demand gating, and cleanup with its owner. Put registered save/load in `settings/` and feature paint/keys in `menu/pages/` when needed. The bus forwards events or Paint and does not double-write settings or use business state. Expose a narrow API; bus externs are not a general cross-domain interface.
- **Register and index.** Run `python tools/generate_core_sources.py --write` (also run by `build.bat`); use `--check` to detect drift. Do not hand-edit ClCompile or expand the curated package source mirror by default. Update the [module map](module-performance-and-structure.md#hot-paths-and-module-map) with the owner and entry symbols.
- **Verify.** Follow the root build gate and targeted tests for demand, persistence, and applicable lifecycle edges.
