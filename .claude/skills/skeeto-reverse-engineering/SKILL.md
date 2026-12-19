---
name: skeeto-reverse-engineering
description: Use when a Skeeto decision depends on a specific Source, L4D2 or Skeeto x86 release DLL, an ABI contract, concrete version drift, or a conflict between source and runtime observations. Skip for routine source analysis.
---

# Skeeto binary reverse engineering

Determine which claim needs retail evidence. An engine behavior question usually ends at the [L4D2 source guide](../../../docs/agent-guides/l4d2-source-reference.md) and the current Skeeto call chain. Read `reference/l4d2_src/` as a read-only snapshot. Keep it out of code, builds and distribution. If it is absent, identify the missing evidence and continue with applicable project sources.

## Trigger bounds

- For events, replication, ownership or map lifecycle, trace the producer, transport, client and consumers first. A matching source explanation is enough for ordinary research or a design proposal.
- Narrow the investigation to the affected path when a change relies on a retail entry point, offset, layout, signature or ABI, a specific released artifact is in question, or concrete observations contradict the snapshot. A review alone does not require binary inspection.
- Ordinary UI, settings and build work do not need REA or diagnostics. For an unrelated artifact use the [general REA skill](../reverse-engineer-anything/SKILL.md) when appropriate.

## Analysis flow

1. State the unresolved question and what evidence would settle it. Check the [project guide](../../../docs/agent-guides/reverse-engineering-and-disproven-paths.md) for applicable findings. Stop the binary investigation when the question is answered.
2. Lock the exact target file. Prefer a user-named file or a precise path already recorded in docs. Do not scan Steam libraries, disks, or unrelated DLLs. Record path, PE architecture, version info, and SHA-256; Skeeto/L4D2 implementation targets must be confirmed x86.
3. Prefer a matching existing REA/Ghidra session or the installed project CLI. Use advertised capabilities and schemas. Preserve a session bound to another target. Use an isolated session if available, otherwise report the specific evidence gap. Inspect only the named file, read-only. Diagnose a connection only on a real failure.
4. After open, run only hypothesis-driven queries: locate with `binary_overview`, `search_strings`, or `search_procedures`; answer with `xrefs`, `analyze_function`, `procedure_assembly`, `procedure_pseudo_code`, or caller/callee queries. Call only tools the current server actually exposes; do not bulk-export the whole program.
5. Separate conclusions into "direct binary observation," "static inference," and "unknown / coverage limit." Addresses and signatures must be reported with file version, architecture, and SHA-256. Decompiled pseudocode is not original source; a static call edge does not prove the game runtime takes that path. An empty query alone cannot prove a feature is absent.
6. Call `close_binary` only when this task opened the session; keep state when reusing an existing session. Before landing an offset, vtable, signature, or ABI, also check the real source call site. Static analysis, build, and live acceptance are reported separately and do not substitute for each other.

## Evidence to preserve when relevant

- **Target:** file, version, x86, SHA-256.
- **Direct observation:** address, symbol/string, xref or call relation, and REA Evidence when available.
- **Inference:** the narrowest conclusion the observation supports.
- **Unknown:** uncovered paths, indirect calls, analyzer limits; next verification when needed.

Example: if the user asks whether `sb_flashlight` is read, first confirm the exact `server.dll` identity, then follow ConVar-object and accessor xrefs for a read path. If only register/construct references appear and no read call site is found, report "no read evidence found on this target version"—do not promote one empty search into an absolute claim for every version or for runtime.

## Tool entry points

- Machine install, environment variables, and CLI paths without MCP are in [`reverse-engineering-and-disproven-paths.md`](../../../docs/agent-guides/reverse-engineering-and-disproven-paths.md) under "Machine-local tools" and "Use REA on demand."
- Tool names are examples. Use equivalent available read-only evidence when it answers the question. This Skill does not install tools, change permissions or authorize a live game session.
