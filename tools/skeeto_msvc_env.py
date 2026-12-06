"""Discover the x86 MSVC and Windows SDK environment for offline tests.

Select a complete installed toolset and SDK directly from disk, avoiding
vcvarsall discovery failures on hosts where reg.exe is unavailable.
The shared test harness uses the same environment discovery. This CLI can
supply that environment to a standalone Python test or diagnostic:

    python tools/skeeto_msvc_env.py tools/tests/test_xxx.py [unittest args...]
"""
from __future__ import annotations

import subprocess
import sys
from pathlib import Path

from test_support.msvc import build_env

ROOT = Path(__file__).resolve().parents[1]


def main() -> int:
    if len(sys.argv) < 2:
        print(__doc__)
        return 2
    target = Path(sys.argv[1])
    if not target.is_absolute():
        candidate = ROOT / target
        target = candidate if candidate.is_file() else Path(sys.argv[1]).resolve()
    try:
        env = build_env()
    except RuntimeError as exc:
        print(exc, file=sys.stderr)
        return 2
    return subprocess.run(
        [sys.executable, str(target), *sys.argv[2:]], cwd=ROOT, env=env,
    ).returncode


if __name__ == "__main__":
    sys.exit(main())
