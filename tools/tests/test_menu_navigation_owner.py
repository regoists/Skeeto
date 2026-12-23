"""g_menuPage / g_menuSub are written only by the menu transition (MenuNavigate)."""
import _fixture_paths
import re

from test_support.harness import CORE

# The one owner, and the one declared exception.
OWNER = "menu/shell/skeeto_menu_route_dispatch.cpp"
DEFINITIONS = "bus/skeeto_client_runtime.cpp"  # static initializers of the two globals

NAME = r"\bg_menu(?:Page|Sub)\b"
WRITE = re.compile(
    rf"{NAME}\s*(?:[-+*/%|^&]|<<|>>)?=(?!=)"   # assignment, including compound
    rf"|{NAME}\s*(?:\+\+|--)"
    rf"|(?:\+\+|--)\s*{NAME}"
    rf"|(?<![&])&\s*{NAME}"                     # address taken: writable elsewhere
    rf"|\bint\s*&\s*\w+\s*=\s*g_menu(?:Page|Sub)\b"
)
# Destinations are named page constants, never raw ids.
NUMERIC = re.compile(r"\bMenuNavigate\s*\((?:[^,()]*[?:])?\s*\d+\b|\bMenuNavigate\s*\([^;()]*\?\s*\d+\b"
                     r"|\bg_menuPage\s*[!=]=\s*\d+\b")
NOISE = re.compile(r'"(?:\\.|[^"\\\n])*"|\'(?:\\.|[^\'\\\n])*\'|//[^\n]*|/\*.*?\*/', re.S)


def writes(text):
    code = NOISE.sub(lambda m: "\n" * m[0].count("\n"), text)
    return [(number, line.strip()) for number, line in enumerate(code.split("\n"), 1) if WRITE.search(line)]


def numeric_pages(text):
    code = NOISE.sub(lambda m: "\n" * m[0].count("\n"), text)
    return [(number, line.strip()) for number, line in enumerate(code.split("\n"), 1) if NUMERIC.search(line)]


def main():
    for bad in ("MenuNavigate(0);", "MenuNavigate(11, 1);", "MenuNavigate(x ? 0 : kMenuPageNavigation);",
                "MenuNavigate(x ? kMenuPageWorldHud : 0);", "if (g_menuPage == 7) {}"):
        assert numeric_pages(bad), bad
    for fine in ("MenuNavigate(kMenuPageRoot, 2);", "MenuNavigate(item->targetPage);", "if (g_menuSub == 0) {}"):
        assert not numeric_pages(fine), fine
    # The scanner must catch every spelling a handler could use, and only writes.
    for bad in ("g_menuPage = 0;", "g_menuSub=1;", "a = g_menuPage = 2;", "g_menuSub += d;", "g_menuSub++;",
                "--g_menuPage;", "Clamp(&g_menuSub);", "int& s = g_menuSub;"):
        assert writes(bad), bad
    for fine in ("if (g_menuPage == 1) {}", "x = g_menuSub;", "f(g_menuPage != 2, g_menuSub <= 0);",
                 "a && g_menuSub > 0;", "// g_menuPage = 1", 'Log("g_menuSub=%d", g_menuSub);'):
        assert not writes(fine), fine

    bad = []
    numeric = []
    owner_writes = 0
    for path in sorted(CORE.rglob("*")):
        if path.suffix not in (".cpp", ".h", ".inl", ".inc"):
            continue
        rel = path.relative_to(CORE).as_posix()
        text = path.read_text(encoding="utf-8-sig", errors="replace")
        numeric += [f"{rel}:{number}: {line}" for number, line in numeric_pages(text)]
        found = writes(text)
        if rel == OWNER:
            owner_writes += len(found)
            continue
        if rel == DEFINITIONS:
            found = [(n, line) for n, line in found if not re.match(r"int g_menu(Page|Sub) = 0;", line)]
        bad += [f"{rel}:{number}: {line}" for number, line in found]
    assert not bad, "write g_menuPage / g_menuSub through MenuNavigate:\n" + "\n".join(bad)
    assert not numeric, "name menu destinations with kMenuPage constants:\n" + "\n".join(numeric)
    assert owner_writes == 2, f"the transition should hold exactly one write of each, found {owner_writes}"
    print("PASS menu navigation has a single writer")


if __name__ == "__main__":
    main()
