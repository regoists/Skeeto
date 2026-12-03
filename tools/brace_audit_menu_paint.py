#!/usr/bin/env python3
"""Find brace imbalance inside MenuPaintEngine."""
import re
from pathlib import Path

path = Path(__file__).resolve().parents[1] / "src/skeeto/core/skeeto_client_runtime.cpp"
text = path.read_text(encoding="utf-8")
m = re.search(r"static void MenuPaintEngine\(\) \{", text)
if not m:
    raise SystemExit("MenuPaintEngine not found")
start = m.end() - 1  # include opening brace
slice_text = text[start:]
depth = 0
i = start
line_no = text[:start].count("\n") + 1
in_str = in_char = in_block = False
markers = []
while i < len(text):
    c = text[i]
    if line_no == 16262 and depth == 0 and c == "}":
        print(f"MenuPaintEngine would end at line {line_no}, char {i}")
        break
    if in_block:
        if c == "*" and i + 1 < len(text) and text[i + 1] == "/":
            in_block = False
            i += 2
            continue
        if c == "\n":
            line_no += 1
        i += 1
        continue
    if not in_str and not in_char and c == "/" and i + 1 < len(text):
        nxt = text[i + 1]
        if nxt == "/":
            while i < len(text) and text[i] != "\n":
                i += 1
            continue
        if nxt == "*":
            in_block = True
            i += 2
            continue
    if c == '"' and not in_char:
        if not in_str:
            in_str = True
        elif text[i - 1] != "\\":
            in_str = False
    elif c == "'" and not in_str:
        if not in_char:
            in_char = True
        elif text[i - 1] != "\\":
            in_char = False
    elif not in_str and not in_char:
        if c == "{":
            depth += 1
            if 14755 <= line_no <= 16265:
                markers.append((line_no, depth, "{"))
        elif c == "}":
            depth -= 1
            if 14755 <= line_no <= 16265:
                markers.append((line_no, depth, "}"))
    if c == "\n":
        line_no += 1
    i += 1
    if line_no > 16300:
        print(f"still open at line {line_no}, depth={depth}")
        break

print("depth at scan stop:", depth)
# find last point depth increased without decrease in pages B
pages_b = re.search(r"auto menuPaintPagesB = \[&\]\(\) \{", text)
if pages_b:
    pb_start = text[: pages_b.start()].count("\n") + 1
    print("menuPaintPagesB starts line", pb_start)