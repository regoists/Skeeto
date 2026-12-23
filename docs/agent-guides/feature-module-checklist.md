# New feature module checklist

Read the [root ownership rules](../../AGENTS.md) and [domain layout](../../src/skeeto/core/DOMAIN_LAYOUT.md). For moving an existing owner, use the [bus guide](proxy-decomposition.md).

- **Place it.** Identify who owns the behavior, state, and cleanup first. Use an existing domain only when it fits; add or reshuffle a domain when that makes ownership clearer. Do not default to the bus, Platform, or legacy ClientUx system code. Use domain-relative includes, not extra competing include roots.
- **Do not follow the path of least edits.** Apply [placement before code](../../AGENTS.md#placement-before-code). Adding a variant (HUD suite, style, mode) should mostly mean a new unit plus one registration; if it means branches across shared functions, fix the seam first. Run `python tools/check_structure.py`.
- **Wire applicable parts.** Use a real `.cpp` for runtime implementation; keep state, demand gating, and cleanup with its owner. Platform owns engine/OS adapters, not feature policy. Put registered save/load in `settings/` and feature paint/keys in `menu/pages/` when needed. The bus forwards events or Paint and does not double-write settings or use business state. Expose a narrow API; bus externs are not a general cross-domain interface.
- **Register and index.** Run `python tools/generate_core_sources.py` (also run by `build.bat`); use `--check` to detect drift. Do not hand-edit ClCompile or expand the curated package source mirror by default. Update the [module map](module-performance-and-structure.md#hot-paths-and-module-map) with the owner and entry symbols.
- **Verify.** Follow the root build gate and targeted tests for demand, persistence, and applicable lifecycle edges.
