"""Mirror .agents/skills into .claude/skills for Claude Code.

.agents/skills is the source of truth. Run without arguments to refresh the
Claude Code copy. --check exits nonzero when the two trees differ.
"""
from pathlib import Path
import argparse
import shutil
import sys


ROOT = Path(__file__).resolve().parents[1]
SOURCE = ROOT / ".agents/skills"
MIRROR = ROOT / ".claude/skills"


def skill_files(root: Path) -> dict[str, Path]:
    files = {}
    if not root.is_dir():
        return files
    for path in root.rglob("*"):
        if not path.is_file():
            continue
        if "__pycache__" in path.parts or path.suffix == ".pyc":
            continue
        files[path.relative_to(root).as_posix()] = path
    return files


def differences() -> list[str]:
    if not SOURCE.is_dir():
        return [f"missing source: {SOURCE}"]
    source = skill_files(SOURCE)
    mirror = skill_files(MIRROR)
    problems = []
    for name in sorted(set(source) | set(mirror)):
        left, right = source.get(name), mirror.get(name)
        if left is None:
            problems.append(f"extra in .claude/skills: {name}")
        elif right is None:
            problems.append(f"missing from .claude/skills: {name}")
        elif left.read_bytes() != right.read_bytes():
            problems.append(f"content differs: {name}")
    return problems


def sync() -> None:
    if not SOURCE.is_dir():
        raise FileNotFoundError(SOURCE)
    MIRROR.mkdir(parents=True, exist_ok=True)
    source = skill_files(SOURCE)
    for name, path in source.items():
        target = MIRROR / name
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(path, target)
        if target.read_bytes() != path.read_bytes():
            raise OSError(f"Claude skill copy mismatch: {name}")
    for name, path in skill_files(MIRROR).items():
        if name not in source:
            path.unlink()
    for path in sorted(MIRROR.rglob("*"), reverse=True):
        if path.is_dir() and not any(path.iterdir()):
            path.rmdir()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--check", action="store_true",
                        help="Report drift without writing the Claude Code copy")
    args = parser.parse_args()
    if not args.check:
        sync()
    problems = differences()
    if problems:
        print("\n".join(problems), file=sys.stderr)
        return 1
    print(f"Claude Code skills match {SOURCE.relative_to(ROOT).as_posix()}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
