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
from .harness import _toolchain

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


def tree_hash(folder: Path) -> str:
    digest = hashlib.sha256()
    for path in sorted(folder.rglob("*")):
        if path.is_file() and path.suffix in (".h", ".inl", ".inc"):
            digest.update(path.name.encode())
            digest.update(path.read_bytes())
    return digest.hexdigest()


def compile_one(cl, env, root, source: Path, obj: Path):
    core = root / "src/skeeto/core"
    result = subprocess.run(
        [cl, *FLAGS, f"/I{core}", f"/I{root / 'src/skeeto/plugin_sdk/include'}", f"/Fo{obj}", str(source)],
        env=env, capture_output=True, text=True, encoding="utf-8", errors="replace")
    if result.returncode:
        raise RuntimeError(f"{source}:\n{result.stdout}{result.stderr}")


def build(out: Path, driver: Path, root: Path = ROOT) -> Path:
    """Compile (reusing unchanged objects in `out`) and link; return the executable."""
    cl, env = _toolchain()
    ensure_generated(root)
    out.mkdir(parents=True, exist_ok=True)
    state_file = out / "state.json"
    state = json.loads(state_file.read_text()) if state_file.is_file() else {}
    headers = tree_hash(root / "src/skeeto/core")
    jobs, objects = [], []
    for source in [driver, *sources(root)]:
        key = hashlib.sha256(str(source.relative_to(root) if source.is_relative_to(root) else source.name).encode()).hexdigest()[:8]
        obj = out / f"{source.stem}-{key}.obj"
        objects.append(obj)
        stamp = headers + hashlib.sha256(source.read_bytes()).hexdigest()
        if state.get(obj.name) != stamp or not obj.is_file():
            jobs.append((source, obj, stamp))
    with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
        for _ in pool.map(lambda job: compile_one(cl, env, root, job[0], job[1]), jobs):
            pass
    state.update({obj.name: stamp for _, obj, stamp in jobs})
    state_file.write_text(json.dumps(state))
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
