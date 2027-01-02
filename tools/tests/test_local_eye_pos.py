"""Link real x86 view adapters and verify projection, angle transfer and guarded eye reads."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CORE, CPP17, check_fixture, compile_cpp
import tempfile
from skeeto_core_paths import locate


def main():
    with tempfile.TemporaryDirectory(prefix="skeeto-eye-") as tmp:
        folder = Path(tmp)
        cpp = Path(__file__).with_suffix(".cpp").resolve()
        exe = folder / "fixture.exe"
        compile_cpp([cpp, locate("skeeto_engine_view.cpp")], exe, flags=("/O2", "/MT", *CPP17), includes=[CORE])
        check_fixture(exe)

if __name__ == "__main__":
    main()
