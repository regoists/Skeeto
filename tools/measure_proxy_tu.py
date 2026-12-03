"""Measure skeeto_proxy.cpp and bus TU (client_runtime) physical vs expanded size."""
from pathlib import Path
import re

ROOT = Path(__file__).resolve().parents[1]
CORE = ROOT / "src" / "skeeto" / "core"
INC_RE = re.compile(r'#include\s+"(skeeto_[^"]+\.inc)"')


def line_count(text: str) -> int:
    if not text:
        return 0
    return text.count("\n") + (0 if text.endswith("\n") else 1)


def expand_file(path: Path) -> tuple[int, set[str]]:
    if not path.exists():
        return 0, set()
    text = path.read_text(encoding="utf-8")
    seen: set[str] = set()
    total = line_count(text)

    def expand(name: str) -> None:
        nonlocal total
        if name in seen:
            return
        p = CORE / name
        if not p.exists():
            return
        seen.add(name)
        t = p.read_text(encoding="utf-8")
        total += line_count(t)
        for match in INC_RE.finditer(t):
            expand(match.group(1))

    for match in INC_RE.finditer(text):
        expand(match.group(1))
    return total, seen


def main() -> None:
    proxy = CORE / "bus" / "skeeto_proxy.cpp"
    bus = CORE / "bus" / "skeeto_client_runtime.cpp"
    proxy_text = proxy.read_text(encoding="utf-8") if proxy.exists() else ""
    bus_text = bus.read_text(encoding="utf-8") if bus.exists() else ""
    proxy_exp, proxy_incs = expand_file(proxy)
    bus_exp, bus_incs = expand_file(bus)
    print(f"proxy_physical={line_count(proxy_text)}")
    print(f"expanded_tu={proxy_exp}")
    print(f"feature_incs={len(proxy_incs)}")
    for name in sorted(proxy_incs):
        t = (CORE / name).read_text(encoding="utf-8")
        print(f"  {line_count(t):6} {name}")
    print(f"bus_physical={line_count(bus_text)}")
    print(f"bus_expanded_tu={bus_exp}")
    print(f"bus_feature_incs={len(bus_incs)}")


if __name__ == "__main__":
    main()
