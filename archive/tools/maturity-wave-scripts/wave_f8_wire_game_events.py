"""Phase F-extra wave 8: wire skeeto_game_events.cpp — drop bus duplicate HandleEvent tree."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
GAME_EVENTS = ROOT / "src/skeeto/core/skeeto_game_events.cpp"

KEEP_IN_BUS = (
    "void SkeetoOnLocalShotReverb()",
    "static bool FpbLocalOnLadder()",
)
LISTENER_MARKER = (
    "// IGameEventListener2 (MSVC vtable[0]=dtor, [1]=FireGameEvent, [2]=GetEventDebugID=42)"
)
START = "static bool IsLocalWitchKiller(void* ev)"


def strip_game_events_dupes(text: str) -> str:
    for needle in KEEP_IN_BUS:
        idx = text.find(needle)
        if idx < 0:
            continue
        # Drop the function body that belongs in bus only (link once).
        end = text.find("\n\n", idx)
        if end < 0:
            end = len(text)
        text = text[:idx] + text[end + 2 :]
    return text


def extract_keep_chunk(block: str) -> str:
    keep = ""
    for sig in KEEP_IN_BUS:
        i = block.find(sig)
        if i < 0:
            continue
        j = block.find("\n\n", i)
        if j < 0:
            j = len(block)
        keep += block[i:j] + "\n\n"
    return keep


def remove_bus_block(text: str) -> str:
    if START not in text:
        print("bus: IsLocalWitchKiller not found (already wired?)")
        return text
    start = text.index(START)
    end = text.index(LISTENER_MARKER)
    block = text[start:end]
    keep = extract_keep_chunk(block)
    return text[:start] + keep + text[end:]


def main() -> None:
    rt = RUNTIME.read_text(encoding="utf-8", errors="replace")
    before = len(rt.splitlines())
    rt = remove_bus_block(rt)
    rt = rt.replace(
        "virtual void FireGameEvent(void* ev) { HandleEvent(ev); }",
        "virtual void FireGameEvent(void* ev) { GameEventsHandle(ev); }",
    )
    RUNTIME.write_text(rt, encoding="utf-8", newline="\n")
    print(f"bus: {before} -> {len(rt.splitlines())} lines")

    ge = GAME_EVENTS.read_text(encoding="utf-8", errors="replace")
    ge = strip_game_events_dupes(ge)
    GAME_EVENTS.write_text(ge, encoding="utf-8", newline="\n")

    vc = VCXPROJ.read_text(encoding="utf-8")
    line = '    <ClCompile Include="core\\skeeto_game_events.cpp" />'
    if line not in vc:
        anchor = '    <ClCompile Include="core\\skeeto_bot_names.cpp" />'
        vc = vc.replace(anchor, anchor + "\n" + line, 1)
        VCXPROJ.write_text(vc, encoding="utf-8", newline="\n")
        print("vcxproj: added skeeto_game_events.cpp")
    else:
        print("vcxproj: skeeto_game_events.cpp already present")


if __name__ == "__main__":
    main()