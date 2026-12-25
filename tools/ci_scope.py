"""Select the work needed by the Windows x86 workflow after checkout."""
import json
import os
from pathlib import PurePosixPath
import subprocess


def is_doc(path: str) -> bool:
    file = PurePosixPath(path)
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
        # A docs-only dev push may follow code that main has never received.
        jobs = actions(f"runs/{run['id']}/jobs")
        for job in jobs["jobs"]:
            if job["name"] == "offline" and job["conclusion"] == "success" and any(
                    step["name"] == "Offline regressions and payload verification"
                    and step["conclusion"] == "success" for step in job["steps"]):
                return run["html_url"]


def scope():
    push = os.environ["GITHUB_EVENT_NAME"] == "push"
    base = os.environ["BEFORE"] if push else "HEAD^1"
    if not base or base == "0" * 40:
        return "verify"
    paths = changed_paths(base)
    if all(map(is_doc, paths)):
        return "skills" if any("/skills/" in p or "/Agent Skills/" in p for p in paths) else "docs"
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
