"""Link the production server-session coordinator against deterministic observations."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, CPP17, check_fixture, compile_cpp


def main():
    with TemporaryDirectory(prefix="skeeto-server-session-") as tmp:
        app = Path(tmp) / "session.exe"
        compile_cpp([Path(__file__).with_suffix(".cpp"), CORE / "bus/skeeto_server_session.cpp"],
                    app, flags=(*CPP17, "/O2", "/W3"), includes=[CORE])
        check_fixture(app)


if __name__ == "__main__":
    main()
