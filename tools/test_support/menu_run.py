"""Run the linked menu app: every (page, subpage, digit) scenario in its own process."""
from __future__ import annotations

from concurrent.futures import ThreadPoolExecutor
import json
import os
from pathlib import Path
import queue
import shutil
import subprocess


class MenuApp:
    def __init__(self, exe: Path, scratch: Path):
        self.workers: queue.Queue[Path] = queue.Queue()
        self.size = os.cpu_count() or 4
        for index in range(self.size):
            folder = scratch / f"w{index}"
            folder.mkdir(parents=True, exist_ok=True)
            shutil.copy2(exe, folder / exe.name)
            self.workers.put(folder / exe.name)

    def call(self, *args) -> str:
        exe = self.workers.get()
        try:
            result = subprocess.run([str(exe), *map(str, args)], cwd=exe.parent, capture_output=True,
                                    encoding="utf-8", errors="replace", timeout=300)
        finally:
            self.workers.put(exe)
        if result.returncode:
            raise RuntimeError(f"menu app {args} exited {result.returncode:#x}: {result.stdout[-2000:]}")
        return result.stdout

    def records(self, *args) -> list[dict]:
        return [json.loads(line) for line in self.call(*args).splitlines() if line.startswith("{")]

    def pages(self, state: str = "-") -> list[dict]:
        return self.records("list", state)

    def scenarios(self, mode: str, state: str, pages: list[dict]) -> list[dict]:
        jobs = [(page["page"], sub, digit) for page in pages
                for sub in range(page["subs"]) for digit in range(-1, 10)]
        with ThreadPoolExecutor(self.size) as pool:
            results = pool.map(lambda job: self.records(mode, state, *job), jobs)
            return [record for result in results for record in result]
