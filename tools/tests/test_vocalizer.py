"""Vocalizer radialmenu parsing, export confinement, wheel file replacement and the file redirect."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
import subprocess

from test_support.harness import CORE, CPP17, ROOT, compile_cpp


def main():
    system = CORE / "clientux/system"
    sources = [ROOT / "tools/tests/vocalizer_test.cpp", system / "skeeto_vocalizer_data.cpp",
               system / "skeeto_vocalizer_files.cpp", system / "skeeto_vocalizer_redirect.cpp"]
    with TemporaryDirectory(prefix="skeeto-vocalizer-") as temp:
        exe = Path(temp) / "vocalizer.exe"
        compile_cpp(sources, exe, flags=CPP17, includes=[CORE])
        subprocess.run([str(exe)], cwd=temp, check=True, timeout=30)


if __name__ == "__main__":
    main()
