"""Exercise the production entity and checkpoint adapters on synthetic Win32 memory."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp


def main():
    with TemporaryDirectory(prefix="skeeto-entity-access-") as tmp:
        app = Path(tmp) / "entities.exe"
        compile_cpp([Path(__file__).with_suffix(".cpp"), CORE / "bus/helpers/skeeto_entity.cpp",
                     CORE / "bus/skeeto_paint_snapshot.cpp", CORE / "chapstats/skeeto_checkpoint_stats.cpp"],
                    app, flags=(*CPP17, "/O2", "/W3"), includes=[CORE])
        check_fixture(app)


if __name__ == "__main__":
    main()
