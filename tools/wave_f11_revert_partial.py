from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
bus = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
paint = ROOT / "src/skeeto/core/skeeto_paint_boundary.cpp"
level = ROOT / "src/skeeto/core/skeeto_level_init_client.cpp"
vcx = ROOT / "src/skeeto/Skeeto.Core.vcxproj"

paint_body = "".join(paint.read_text(encoding="utf-8").splitlines(keepends=True)[8:])
level_body = "".join(level.read_text(encoding="utf-8").splitlines(keepends=True)[25:])
text = bus.read_text(encoding="utf-8")
needle = "\n\n\nstatic void SktUiWatchScreen();"
if needle not in text:
    raise SystemExit("needle missing")
insert = "\n\n// wave11 revert: level init + paint boundary back on bus\n" + level_body + "\n" + paint_body
text = text.replace(needle, insert + needle, 1)
for inc in ('#include "skeeto_paint_boundary.h"\n', '#include "skeeto_level_init_client.h"\n'):
    text = text.replace(inc, "")
if "void EnsureServerGameHooks();" not in text:
    text = text.replace(
        "void PurePolicyRecheck",
        "void EnsureServerGameHooks();\nvoid PurePolicyRecheck",
        1,
    )
bus.write_text(text, encoding="utf-8", newline="\n")

vt = vcx.read_text(encoding="utf-8")
for f in ("skeeto_paint_boundary.cpp", "skeeto_level_init_client.cpp"):
    line = f'    <ClCompile Include="core\\{f}" />'
    vt = vt.replace(line + "\n", "").replace(line, "")
vcx.write_text(vt, encoding="utf-8", newline="\n")

paint.unlink()
level.unlink()
print("bus lines", len(text.splitlines()))