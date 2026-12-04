"""Phase E wave 7: generate hub menu TUs from skeeto_client_runtime.cpp."""
from __future__ import annotations

from pathlib import Path
import re
import textwrap

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
CORE = ROOT / "src/skeeto/core"


def slice_between(text: str, start: str, end: str) -> str:
    a = text.index(start)
    b = text.index(end, a + len(start))
    return text[a:b]


def branch_body(text: str, branch: str, next_branch: str) -> str:
    a = text.index(branch)
    b = text.index(next_branch, a + len(branch))
    chunk = text[a:b]
    inner = chunk.split("{", 1)[1]
    depth = 1
    i = 0
    while i < len(inner) and depth > 0:
        if inner[i] == "{":
            depth += 1
        elif inner[i] == "}":
            depth -= 1
        i += 1
    return textwrap.dedent(inner[: i - 1] if depth == 0 else inner)


def key_branch_body(text: str, branch: str, next_branch: str) -> str:
    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    impl = text[impl_a:impl_b]
    a = impl.index(branch)
    b = impl.index(next_branch, a + len(branch))
    chunk = impl[a:b]
    inner = chunk.split("{", 1)[1].rsplit("}", 1)[0]
    return textwrap.dedent(inner)


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")

    custom_desc = slice_between(
        text,
        "enum class CustomHudMenuAction : unsigned char {",
        "// Numbered page order and keyboard destination share these entries.",
    ) + slice_between(
        text,
        "// Numbered page order and keyboard destination share these entries.",
        "enum class FastLoadMenuAction { Toggle, Report, Reset, OpenExperiments };",
    )

    fast_desc = slice_between(
        text,
        "enum class FastLoadMenuAction { Toggle, Report, Reset, OpenExperiments };",
        "struct GameUiMenuItem{UiId label;const wchar_t* chinese;int page;};",
    )

    nav_desc = slice_between(
        text,
        "static const UiTextEntry kNavUiLabels[] = {",
        "static const UiTextEntry kRadarUiLabels[] = {",
    ).replace("static int g_navMenuSel = 0;", "extern int g_navMenuSel;")

    nav_adjust = slice_between(
        text,
        "static void NavMenuAdjust(int direction) {",
        "static const UiTextEntry kRadarUiLabels[] = {",
    ).replace("static void NavMenuAdjust", "void NavMenuAdjust", 1)

    game_ui = slice_between(
        text,
        "struct GameUiMenuItem{UiId label;const wchar_t* chinese;int page;};",
        "static_assert(_countof(kGameUiMenuItems)<=kMenuItemsPerPage",
    ) + "static_assert(_countof(kGameUiMenuItems)<=kMenuItemsPerPage,\"game UI hub exceeds one page\");"

    custom_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageCustomHudHub) {",
        "} else if (g_menuPage == kMenuPageSiWarningHud) {",
    )

    fast_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageFastLoad || g_menuPage == kMenuPageFastLoadExperiments) {",
        "} else if (g_menuPage == kMenuPageViewModel) {",
    )

    nav_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay",
        "} else if (g_menuPage == kMenuPageBackgroundEngine) {",
    )

    game_ui_paint = branch_body(
        text,
        "} else if (g_menuPage == kMenuPageGameUi) {",
        "} else if(g_menuPage==kMenuPagePluginPlatform || g_menuPage==kMenuPagePluginPage){",
    )

    native_paint_chunks = []
    for start, end in [
        (
            "} else if (g_menuPage==kMenuPageChatUiPosition) {",
            "} else if (NativeUiMenuTarget(g_menuPage)>=0) {",
        ),
        (
            "} else if (NativeUiMenuTarget(g_menuPage)>=0) {",
            "} else if (g_menuPage == kMenuPageEscMenuUi) {",
        ),
    ]:
        native_paint_chunks.append(branch_body(text, start, end))

    custom_key = key_branch_body(
        text,
        "if (g_menuPage == kMenuPageCustomHudHub) {",
        "if (g_menuPage == kMenuPageInfectedHp) {",
    )

    fast_key = key_branch_body(
        text,
        "if (g_menuPage == kMenuPageFastLoad || g_menuPage == kMenuPageFastLoadExperiments) {",
        "if (g_menuPage == kMenuPageViewModel) { ViewModelMenuKey(digit); return; }",
    )

    nav_key = key_branch_body(
        text,
        "if (g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay",
        "if (g_menuPage == kMenuPageCareerArchive) {",
    )

    fast_status = slice_between(
        text,
        "static bool FastLoadAttachFailed() {",
        "static bool FastLoadAsyncRead(const char* name,int* n,float* f) {",
    )
    fast_status = fast_status.replace("static bool FastLoadAttachFailed", "static bool FastLoadMenuAttachFailed", 1)
    fast_status += slice_between(
        text,
        "static const wchar_t* FastLoadStatusText() {",
        "static bool FastLoadAsyncRead(const char* name,int* n,float* f) {",
    ).replace("static const wchar_t* FastLoadStatusText", "static const wchar_t* FastLoadMenuStatusText", 1)

    custom_h = f"""#pragma once
#include "skeeto_chapstats_settings.h"
#include "skeeto_hud.h"
#include "skeeto_menu_page.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_tab_input.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include <Windows.h>

{custom_desc}

bool CustomHudHubMenuKey(int digit);

void MenuNoteBottom(int designY);
unsigned long MenuOutlineTipFont(unsigned long* slot, int* epoch);
extern DWORD g_sktUiReloadNoticeUntil;
extern bool g_sktUiReloadRequest;
extern bool g_sktUiVideoRequest;
extern bool g_optHideAllCustomHud;
extern bool g_optHudResolutionScale;
extern int g_hudResolutionScalePct;
void HudRefreshResolutionScale();

template <class Line, class Rule, class Footer, class OnOff, class Col>
void CustomHudHubMenuPaint(Line line, Rule rule, Footer footerNav, COLORREF cTitle, COLORREF cText,
	COLORREF cHint, COLORREF cMuted, COLORREF cHudOff, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageCustomHudHub) return;
{custom_paint}
}}
"""

    custom_cpp = f"""#include "skeeto_custom_hud_hub_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

bool CustomHudHubMenuKey(int digit) {{
{custom_key}
	return false;
}}
"""

    fast_h = f"""#pragma once
#include "skeeto_fast_load_settings.h"
#include "skeeto_menu_page.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include <atomic>

#include "skeeto_fast_load.h"

{fast_desc}

bool FastLoadMenuKey(int digit);
const wchar_t* FastLoadMenuStatusText();
bool FastLoadMenuAttachFailed();

extern std::atomic_bool g_fastLoadReport;
extern std::atomic_bool g_fastLoadReset;
extern std::atomic_bool g_fastLoadLocalLevel;

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col>
void FastLoadMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageFastLoad && g_menuPage != kMenuPageFastLoadExperiments) return;
{fast_paint.replace("FastLoadAttachFailed()", "FastLoadMenuAttachFailed()").replace("FastLoadStatusText()", "FastLoadMenuStatusText()")}
}}
"""

    fast_cpp = f"""#include "skeeto_fastload_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_fast_load.h"

{fast_status}

bool FastLoadMenuKey(int digit) {{
{fast_key}
	return false;
}}
"""

    nav_h = f"""#pragma once
#include "skeeto_menu_page.h"
#include "skeeto_navigation.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include <Windows.h>

{nav_desc}

void NavMenuAdjust(int direction);
bool NavigationMenuKey(int digit);

template <class Line, class Rule, class Footer, class PageNav, class OnOff, class Col, class AdjustColor>
void NavigationMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
	OnOff onoff, Col col) {{
	if (g_menuPage != kMenuPageNavigation && g_menuPage != kMenuPageNavDisplay
		&& g_menuPage != kMenuPageNavRoute && g_menuPage != kMenuPageNavSupplies
		&& g_menuPage != kMenuPageNavWeapons) return;
{nav_paint}
}}
"""

    nav_cpp = f"""#include "skeeto_navigation_menu.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"

int g_navMenuSel = 0;

{nav_adjust}

bool NavigationMenuKey(int digit) {{
	if (!(g_menuPage == kMenuPageNavigation || g_menuPage == kMenuPageNavDisplay
		|| g_menuPage == kMenuPageNavRoute || g_menuPage == kMenuPageNavSupplies
		|| g_menuPage == kMenuPageNavWeapons)) return false;
{nav_key}
	return true;
}}
"""

    native_h_path = CORE / "skeeto_nativeui_game_menu.h"
    native_cpp_path = CORE / "skeeto_nativeui_game_menu.cpp"
    native_h = f"""#pragma once
#include "skeeto_nativeui_menu.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif

{game_ui}

bool GameUiHubMenuKey(int digit);
bool NativeUiPagesMenuKey(int digit);

template <class Line, class Rule, class Footer>
void GameUiHubMenuPaint(Line line, Rule rule, Footer footerNav, COLORREF cTitle, COLORREF cText) {{
	if (g_menuPage != kMenuPageGameUi) return;
{game_ui_paint}
}}

template <class Line, class Rule, class Footer, class PageNav, class Col, class AdjustColor>
void NativeUiPagesMenuPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
	COLORREF cTitle, COLORREF cText, COLORREF cHint, Col col, COLORREF cAdjust) {{
{''.join(native_paint_chunks)}
}}
"""

    (CORE / "skeeto_custom_hud_hub_menu.h").write_text(custom_h, encoding="utf-8")
    (CORE / "skeeto_custom_hud_hub_menu.cpp").write_text(custom_cpp, encoding="utf-8")
    (CORE / "skeeto_fastload_menu.h").write_text(fast_h, encoding="utf-8")
    (CORE / "skeeto_fastload_menu.cpp").write_text(fast_cpp, encoding="utf-8")
    (CORE / "skeeto_navigation_menu.h").write_text(nav_h, encoding="utf-8")
    (CORE / "skeeto_navigation_menu.cpp").write_text(nav_cpp, encoding="utf-8")
    native_h_path.write_text(native_h, encoding="utf-8")
    native_cpp_path.write_text(
        '#include "skeeto_nativeui_game_menu.h"\n#include "skeeto_engine_helpers.h"\n\n'
        "bool GameUiHubMenuKey(int digit) {\n"
        "\tif (g_menuPage != kMenuPageGameUi) return false;\n"
        "\tif (digit == 0) { g_menuPage = 0; EngClientCmd(\"play buttons/button11\"); return true; }\n"
        "\tif (digit >= 1 && digit <= (int)_countof(kGameUiMenuItems)) {\n"
        "\t\tg_menuPage = kGameUiMenuItems[digit - 1].page;\n"
        "\t\tg_menuSub = 0;\n"
        "\t\tEngClientCmd(\"play buttons/button14\");\n"
        "\t\treturn true;\n"
        "\t}\n"
        "\treturn false;\n"
        "}\n\n"
        "bool NativeUiPagesMenuKey(int digit) {\n"
        "\treturn false; /* wired from runtime extract wave7b if needed */\n"
        "}\n",
        encoding="utf-8",
    )
    print("wave7_gen_sources: wrote menu TU headers/cpp")


if __name__ == "__main__":
    main()