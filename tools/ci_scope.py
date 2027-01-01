"""Select the work needed by the Windows x86 workflow after checkout."""
import json
import os
from pathlib import PurePosixPath
import subprocess


def is_doc(path: str) -> bool:
    file = PurePosixPath(path)
    # Only these skill resources are documentation. Scripts still need full verification.
    if path.startswith((".agents/skills/", ".claude/skills/")):
        if (file.parts[3:] == ("agents", "openai.yaml")
                or file.parts[2:] == ("skeeto-video-production", "assets", "shot-list.csv")):
            return True
    return (file.suffix == ".md"
            or path in {"docs/LOGO.png", "packages/Skeeto-dev/Skeeto_更新日志.txt",
                        "packages/Skeeto-dev/Skeeto/Commands.txt"}
            or file.name in {"README.txt", "CREDITS.txt"}
            or (file.suffix == ".txt" and path.startswith(("docs/", "packages/Skeeto-dev/Skeeto/DIY/"))))


def changed_paths(base: str) -> list[str]:
    # A push can contain several commits. Checkout depth 2 covers a single
    # commit and the first parent of GitHub's synthetic PR merge.
    if subprocess.run(["git", "cat-file", "-e", base]).returncode:
        subprocess.run(["git", "fetch", "--no-tags", "--depth=1", "origin", base], check=True)
    raw = subprocess.check_output(["git", "diff", "--name-only", "--no-renames", "-z", base, "HEAD"])
    return raw.decode().split("\0")[:-1]


def actions(path: str):
    url = f"repos/{os.environ['GITHUB_REPOSITORY']}/actions/{path}"
    return json.loads(subprocess.check_output(["gh", "api", url], timeout=15))


def verified_dev_run(sha: str):
    runs = actions(f"workflows/windows-x86.yml/runs?branch=dev&event=push&head_sha={sha}&per_page=1")
    for run in runs["workflow_runs"]:
        if run["head_sha"] != sha or run["conclusion"] != "success":
            continue
        # A green docs-only push skips both jobs and cannot cover earlier code.
        jobs = actions(f"runs/{run['id']}/jobs")
        passed = {job["name"] for job in jobs["jobs"] if job["conclusion"] == "success"}
        if {"fixtures", "offline"} <= passed:
            return run["html_url"]


def scope():
    push = os.environ["GITHUB_EVENT_NAME"] == "push"
    base = os.environ["BEFORE"] if push else "HEAD^1"
    if not base or base == "0" * 40:
        return "verify"
    paths = changed_paths(base)
    if all(map(is_doc, paths)):
        return "skills" if any("/skills/" in p or "/Agent Skills/" in p for p in paths) else "docs"
    # Only standalone test scripts can skip the native build. Shared helpers,
    # build-backed tests and unregistered scripts take the normal path.
    if all(p.startswith("tools/tests/") for p in paths):
        from verify_refactor import CHECKS, PROFILES
        standalone = {"tools/tests/" + CHECKS[name][0] for name in PROFILES["fixtures"]}
        if set(paths) <= standalone:
            return "fixtures"
    if push and os.environ["GITHUB_REF"] == "refs/heads/main":
        url = verified_dev_run(os.environ["GITHUB_SHA"])
        if url:
            print(f"Reusing Windows x86 verification from {url}")
            return "reuse"
    return "verify"


if __name__ == "__main__":
    try:
        mode = scope()
    except (OSError, subprocess.SubprocessError, ValueError, KeyError) as error:
        print(f"Could not establish CI scope, running verification: {error}")
        mode = "verify"
    print(f"Windows x86 scope: {mode}")
    with open(os.environ["GITHUB_OUTPUT"], "a", encoding="utf-8") as output:
        print(f"mode={mode}", file=output)
