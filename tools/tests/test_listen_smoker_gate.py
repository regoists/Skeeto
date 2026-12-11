import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, compile_cpp, check_fixture

with TemporaryDirectory(prefix="skeeto-listen-smoker-") as tmp:
    exe = Path(tmp) / "listen_smoker_gate.exe"
    compile_cpp([Path(__file__).with_suffix(".cpp")], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
