"""Re-insert HandleEvent tree into bus (deferred skeeto_game_events.cpp TU)."""
from __future__ import annotations

import subprocess
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"

head = subprocess.check_output(
    ["git", "show", "HEAD:src/skeeto/core/skeeto_client_runtime.cpp"], cwd=ROOT
).decode("utf-8", "replace")
start = head.index("static bool IsLocalWitchKiller(void* ev)")
end = head.index(
    "// IGameEventListener2 (MSVC vtable[0]=dtor, [1]=FireGameEvent, [2]=GetEventDebugID=42)"
)
block = head[start:end]
rt = RUNTIME.read_text(encoding="utf-8", errors="replace")
marker = "// IGameEventListener2 (MSVC vtable[0]=dtor, [1]=FireGameEvent, [2]=GetEventDebugID=42)"
if "static bool IsLocalWitchKiller(void* ev)" not in rt:
    rt = rt.replace(marker, block + marker, 1)
rt = rt.replace(
    "virtual void FireGameEvent(void* ev) { GameEventsHandle(ev); }",
    "virtual void FireGameEvent(void* ev) { HandleEvent(ev); }",
)
RUNTIME.write_text(rt, encoding="utf-8", newline="\n")
vc = VCXPROJ.read_text(encoding="utf-8")
vc = vc.replace('    <ClCompile Include="core\\skeeto_game_events.cpp" />\n', "")
VCXPROJ.write_text(vc, encoding="utf-8", newline="\n")
print("restored", len(block.splitlines()), "lines into bus")