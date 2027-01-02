"""Read the numbered-menu route list the way the C++ switches expand it."""
from __future__ import annotations

import re
from typing import NamedTuple

from skeeto_core_paths import locate


class Route(NamedTuple):
    page: str
    rows: tuple[str, ...]
    key: str
    adjust: str
    pages: str
    move: str
    preview: str
    menu_paint: str
    paint: str


def parse(text: str) -> dict[str, Route]:
    routes: dict[str, Route] = {}
    marker = "\nSKEETO_MENU_ROUTE("
    at = text.find(marker)
    while at >= 0:
        start = at + len(marker)
        depth, args, last, i = 1, [], start, start
        while depth:
            char = text[i]
            if char in "([{":
                depth += 1
            elif char in ")]}":
                depth -= 1
            elif char == "," and depth == 1 and len(args) < 8:
                args.append(text[last:i].strip())
                last = i + 1
            i += 1
        args.append(text[last:i - 1].strip())
        page, rows, key, adjust, pages, move, preview, menu_paint, paint = args
        if not re.fullmatch(r"[A-Za-z_][A-Za-z_0-9]*", paint):
            raise ValueError(f"{page} needs one painter name, got {paint!r}")
        if page in routes:
            raise ValueError("duplicate menu route: " + page)
        tables = tuple(name.strip() for name in rows[1:-1].split(",") if name.strip())
        routes[page] = Route(page, tables, key, adjust, pages, move, preview, menu_paint, paint)
        at = text.find(marker, i)
    return routes


def load() -> dict[str, Route]:
    return parse(locate("skeeto_menu_routes.inl").read_text(encoding="utf-8-sig"))
