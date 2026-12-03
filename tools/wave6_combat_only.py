"""Patch client_runtime for CombatVisual hub only (wave 6 partial)."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
path = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
text = path.read_text(encoding="utf-8")

start = text.index("enum class CombatVisualMenuAction : unsigned char {")
end = text.index("enum class CampaignOutlineMenuAction {")
text = text[:start] + text[end:]

paint_open = "\t\t} else if (g_menuPage == kMenuPageCombatVisual) {"
paint_next = "\t\t} else if (g_menuPage == kMenuPageFastLoad"
a = text.index(paint_open)
b = text.index(paint_next, a)
text = text[:a] + (
    "\t\t} else if (g_menuPage == kMenuPageCombatVisual) {\n"
    "\t\t\tCombatVisualMenuPaint(line, rule, footerNav, pageNav, cTitle, cText, cHint, onoff, col);\n"
) + text[b:]

impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
impl = text[impl_a:impl_b]
key_open = "\tif (g_menuPage == kMenuPageCombatVisual) {"
key_next = "\tif (g_menuPage == kMenuPageClientConvenience) {"
needle = "\tif (HitFeedbackMenuKey(digit)) return;\n"
if needle in impl and "CombatVisualMenuKey" not in impl:
    impl = impl.replace(needle, needle + "\tif (CombatVisualMenuKey(digit)) return;\n", 1)
if key_open in impl:
    ka = impl.index(key_open)
    kb = impl.index(key_next, ka)
    impl = impl[:ka] + impl[kb:]

text = text[:impl_a] + impl + text[impl_b:]

text = text.replace(
    "case kMenuPageCombatVisual: return MenuPageCountForItems(CombatVisualMenuItemCount());",
    "case kMenuPageCombatVisual: return CombatVisualMenuPageCount();",
    1,
)

inc = '#include "skeeto_tongue_cut_menu.h"'
extra = '\n#include "skeeto_combat_visual_menu.h"'
if extra.strip() not in text:
    text = text.replace(inc, inc + extra, 1)

path.write_text(text, encoding="utf-8")
print("patched combat visual hub")