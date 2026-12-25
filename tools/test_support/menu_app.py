"""Link every production core unit into one offline executable with a test driver.

The driver object is linked first, so its drawing, engine-command and logging definitions
replace the production ones (/FORCE:MULTIPLE keeps the first definition).
"""
from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
import os
from pathlib import Path
import re
import subprocess
import sys

from skeeto_core_paths import ROOT
from .harness import _toolchain, built_core_objects

FLAGS = ["/nologo", "/c", "/utf-8", "/std:c++17", "/EHsc", "/MT", "/Od",
         "/D_CRT_SECURE_NO_WARNINGS", "/DWIN32"]
LIBS = ("ws2_32 comdlg32 user32 kernel32 gdi32 gdiplus ole32 shell32 windowscodecs "
        "mfplat mfreadwrite mfuuid propsys winmm bcrypt advapi32 oleaut32 uuid").split()


def sources(root: Path) -> list[Path]:
    project = (root / "src/skeeto/Skeeto.Core.vcxproj").read_text(encoding="utf-8-sig")
    block = project[project.index("skeeto-core-clcompile:begin"):project.index("skeeto-core-clcompile:end")]
    return [root / "src/skeeto" / name for name in re.findall(r'ClCompile Include="([^"]+)"', block)]


def ensure_generated(root: Path) -> None:
    header = root / "src/skeeto/core/skeeto_version.generated.h"
    if not header.is_file():
        subprocess.run([sys.executable, "-X", "utf8", str(root / "tools/generate_skeeto_version.py"),
                        str(root / "VERSION.txt"), str(header)], check=True)


def inputs(root: Path) -> dict[str, str]:
    # Only compare mirrors within one test, using the same compiler and SDK.
    return {path.relative_to(root).as_posix(): hashlib.sha256(path.read_bytes()).hexdigest()
            for path in (root / "src/skeeto").rglob("*")
            if path.suffix.lower() in (".h", ".hpp", ".inc", ".inl", ".cpp", ".ipp") and path.is_file()}


def compile_one(cl, env, root, source: Path, obj: Path):
    core = root / "src/skeeto/core"
    report = obj.with_suffix(".json")
    result = subprocess.run(
        [cl, *FLAGS, "/sourceDependencies", str(report), f"/I{core}", f"/I{root / 'src/skeeto/plugin_sdk/include'}", f"/Fo{obj}", str(source)],
        env=env, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if result.returncode:
        raise RuntimeError(f"{source}:\n{result.stdout}{result.stderr}")

    includes = json.loads(report.read_text(encoding="utf-8-sig"))["Data"]["Includes"]
    return [Path(name).relative_to(root).as_posix() for name in includes if Path(name).is_relative_to(root)]


def build(out: Path, driver: Path, root: Path = ROOT, *, baseline: Path | None = None) -> Path:
    """Reuse unaffected objects only from the pristine build of this invocation."""
    cl, env = _toolchain()
    ensure_generated(root)
    out.mkdir(parents=True, exist_ok=True)
    current = inputs(root)
    previous = json.loads((baseline / "state.json").read_text()) if baseline else {}
    old = previous.get("inputs", {})
    # The extension fixture adds a new header with explicit includes in the
    # edited .cpp files. It never shadows an existing include.
    changed = {name for name in old if current.get(name) != old[name]}
    deps = {}
    jobs, objects = [], []
    for source in [driver, *sources(root)]:
        relative = source.relative_to(root).as_posix() if source != driver else source.name
        key = hashlib.sha256(relative.encode()).hexdigest()[:8]
        obj = out / f"{source.stem}-{key}.obj"
        if baseline and source != driver:
            headers = previous["deps"][obj.name]
            if current.get(relative) == old.get(relative) and not changed.intersection(headers):
                objects.append(baseline / obj.name)
                continue
        objects.append(obj)
        jobs.append((source, obj))
    print(f"menu {out.name}: compile {len(jobs)}/{len(objects)} units", flush=True)
    with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        for (_, obj), includes in zip(jobs, pool.map(lambda job: compile_one(cl, env, root, *job), jobs)):
            deps[obj.name] = includes
    if not baseline:
        (out / "state.json").write_text(json.dumps({"inputs": current, "deps": deps}))
    return link_app(out, objects, cl, env)


def link_built_core(out: Path, driver: Path) -> Path:
    """Run after the CI build. Keep the driver first and the MSBuild object order."""
    cl, env = _toolchain()
    core = built_core_objects(ROOT / "src/skeeto")
    out.mkdir()
    probe = out / "driver.obj"
    compile_one(cl, env, ROOT, driver, probe)
    objects = [core / f"{src.stem}.obj" for src in sources(ROOT)]
    return link_app(out, [probe, *objects], cl, env)


def link_app(out, objects, cl, env):
    exe = out / "menu_app.exe"
    response = out / "link.rsp"
    response.write_text("\n".join(f'"{obj}"' for obj in objects), encoding="mbcs")
    link = subprocess.run(
        [cl, "/nologo", f"/Fe{exe}", f"@{response}", *(f"{lib}.lib" for lib in LIBS),
         "/link", "/FORCE:MULTIPLE", "/SUBSYSTEM:CONSOLE", "/ignore:4006,4088,4099,4217"],
        cwd=out, env=env, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if link.returncode or "LNK2019" in link.stdout or "LNK2001" in link.stdout or not exe.is_file():
        raise RuntimeError(f"menu app link failed:\n{link.stdout[-6000:]}")
    return exe
