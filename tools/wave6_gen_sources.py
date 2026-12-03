"""Generate menu_shell_pages and xhair_menu TUs from skeeto_client_runtime.cpp (pre-patch)."""
from __future__ import annotations

from pathlib import Path
import textwrap

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
CORE = ROOT / "src/skeeto/core"


def slice_block(text: str, start: str, end: str) -> str:
    a = text.index(start)
    b = text.index(end, a + len(start))
    return text[a:b]


def paint_body(text: str, branch: str, next_branch: str) -> str:
    a = text.index(branch)
    b = text.index(next_branch, a + 1)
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
    inner = inner[: i - 1] if depth == 0 else inner
    return textwrap.dedent(inner)


def key_body(text: str, branch: str, next_branch: str) -> str:
    impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
    impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
    impl = text[impl_a:impl_b]
    a = impl.index(branch)
    b = impl.index(next_branch, a + 1)
    chunk = impl[a:b]
    inner = chunk.split("{", 1)[1].rsplit("}", 1)[0]
    return textwrap.dedent(inner)


def adjust_fn(text: str, name: str) -> str:
    a = text.index(f"static void {name}(int dir)")
    b = text.index("\nstatic void MenuAdjustUiBgAlpha", a)
    fn = text[a:b].replace(f"static void {name}", f"static void {name}_impl", 1)
    return fn


def main() -> None:
    text = RUNTIME.read_text(encoding="utf-8")

    root_desc = slice_block(
        text,
        "enum class MenuRootAction : unsigned char {",
        "enum class FastLoadMenuAction {",
    )
    root_items = slice_block(
        text,
        "static constexpr MenuRootItem kMenuRootItems[] = {",
        'static_assert(MenuRootItemsValid(), "root menu item has an invalid navigation target");',
    )
    root_items = (
        "static constexpr int kMenuRootItemsPerPage = kMenuItemsPerPage;\n"
        + root_items
        + ";\n"
    )

    style_desc = slice_block(
        text,
        "enum class MenuStyleAction : unsigned char {",
        "enum class LocalDebugMenuAction : unsigned char {",
    )

    xhair_hub = slice_block(
        text,
        "enum class CrosshairHubMenuAction : unsigned char {",
        "enum class HelpDebugMenuAction : unsigned char {",
    )
    xhair_static = slice_block(
        text,
        "enum class StaticCrosshairMenuAction : unsigned char {",
        "enum class RingCrosshairMenuAction : unsigned char {",
    )
    xhair_ring = slice_block(
        text,
        "enum class RingCrosshairMenuAction : unsigned char {",
        "enum class TextureCrosshairMenuAction : unsigned char {",
    )
    xhair_tex = slice_block(
        text,
        "enum class TextureCrosshairMenuAction : unsigned char {",
        "enum class BackgroundEngineMenuAction : unsigned char {",
    )
    xhair_tp = slice_block(
        text,
        "enum class XhairTpMenuAction : unsigned char {",
        "enum class DissolveMenuAction : unsigned char {",
    )

    root_paint = paint_body(
        text,
        "} else if (g_menuPage == kMenuPageRoot) {",
        "} else if (g_menuPage == kMenuPageCrashGuard) {",
    )
    style_paint = paint_body(
        text,
        "} else if (g_menuPage == kMenuPageMenuStyle) {",
        "} else if (g_menuPage == kMenuPageElimHud) {",
    ).replace("UiBgRgb()", "MenuShellUiBgRgb()")
    hub_paint = paint_body(
        text,
        "} else if (g_menuPage == kMenuPageCrosshairHub) {",
        "} else if (g_menuPage == kMenuPageStaticCrosshair) {",
    )
    static_paint = paint_body(
        text,
        "} else if (g_menuPage == kMenuPageStaticCrosshair) {",
        "} else if (g_menuPage == kMenuPageRingCrosshair) {",
    )
    ring_paint = paint_body(
        text,
        "} else if (g_menuPage == kMenuPageRingCrosshair) {",
        "} else if (g_menuPage == kMenuPageTextureCrosshair) {",
    )
    tex_paint = paint_body(
        text,
        "} else if (g_menuPage == kMenuPageTextureCrosshair) {",
        "} else if (g_menuPage == kMenuPageMenuStyle) {",
    )
    tp_paint = paint_body(
        text,
        "if (g_menuPage == kMenuPageXhairThirdPerson) {",
        "if (g_menuPage == kMenuPageHoldSemiSetup) {",
    )

    shell_h = f"""#pragma once
#include "skeeto_career.h"
#include "skeeto_menu_discovery_host.h"
#include "skeeto_menu_page.h"
#include "skeeto_menu_shell_externs.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include "skeeto_workshop.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include <Windows.h>

{root_desc.strip()}
{root_items.strip()}

int MenuShellRootSubForTargetPage(int targetPage);

{style_desc.strip()}

static constexpr UiTextList<3> kUiAlignXNames = {{{{
\t{{UiId::Text_2e96fb4d, L"靠左"}},
\t{{UiId::Text_c06d0d93, L"居中"}},
\t{{UiId::Text_335ba971, L"靠右"}}
}};
static constexpr UiTextList<3> kUiAlignYNames = {{
\t{{UiId::Text_a447b0bb, L"靠上"}},
\t{{UiId::Text_c06d0d93, L"居中"}},
\t{{UiId::Text_bd5c81fa, L"靠下"}}
}};
static constexpr UiTextList<kUiBgCount> kUiBgNames = {{
\t{{UiId::Text_b51ef7b8, L"深灰"}},
\t{{UiId::Text_359bc4a7, L"纯黑"}},
\t{{UiId::Text_d2f5ca1f, L"深蓝"}},
\t{{UiId::Text_1479f777, L"墨绿"}},
\t{{UiId::Text_dc4f0e81, L"酒红"}},
\t{{UiId::Text_ac7748f5, L"浅灰"}}
}};
static constexpr UiTextList<kUiTextCount> kUiTextNames = {{
\t{{UiId::Text_ac7748f5, L"浅灰"}},
\t{{UiId::Text_d7bc4ab4, L"纯白"}},
\t{{UiId::Text_da569ec1, L"暖白"}},
\t{{UiId::Text_fe2623f2, L"浅青"}},
\t{{UiId::Text_de7eac77, L"浅黄"}}
}};
static constexpr UiTextList<kUiTitleCount> kUiTitleNames = {{
\t{{UiId::Text_f4e44b7a, L"金黄"}},
\t{{UiId::Text_d7bc4ab4, L"纯白"}},
\t{{UiId::Text_1935d3fa, L"橙色"}},
\t{{UiId::Text_0746d7b9, L"青色"}},
\t{{UiId::Text_a76ba54a, L"跟随文字"}}
}};
inline COLORREF MenuShellUiBgRgb() {{
\tstatic const COLORREF kRgb[kUiBgCount] = {{
\t\tRGB(32, 32, 36), RGB(0, 0, 0), RGB(18, 38, 88),
\t\tRGB(14, 56, 28), RGB(80, 20, 28), RGB(86, 86, 94)
\t}};
\tconst int i = g_uiBg;
\tif (i < 0 || i >= kUiBgCount) return kRgb[0];
\treturn kRgb[i];
}}
extern int g_menuFontTall;
extern float g_menuScale;

constexpr int MenuShellRootPageCount() {{ return MenuRootPageCount(); }}
constexpr int MenuShellStylePageCount() {{ return MenuStylePageCount(); }}

bool MenuShellRootKey(int digit);
bool MenuShellStyleKey(int digit);
void MenuShellStyleAdjustAlpha(int delta);
int MenuShellRootSubForTargetPage(int targetPage);

template <class Line, class Rule, class Footer, class PageNav>
void MenuShellRootPaint(Line line, Rule rule, Footer footerNav, PageNav pageNav,
\tCOLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cAccent) {{
\tif (g_menuPage != kMenuPageRoot) return;
\twchar_t buf[192]{{}};
{root_paint}
}}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void MenuShellStylePaint(Line line, Rule rule, Footer footerNav,
\tCOLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cSection, COLORREF cAdjust,
\tOnOff onoff, Col col) {{
\tif (g_menuPage != kMenuPageMenuStyle) return;
\twchar_t buf[192]{{}};
{style_paint}
}}
"""
    (CORE / "skeeto_menu_shell_pages.h").write_text(shell_h, encoding="utf-8")

    root_key = key_body(
        text,
        "\tif (g_menuPage == kMenuPageRoot) {",
        "\tif (g_menuPage == kMenuPageCrashGuard) {",
    )
    style_key = key_body(
        text,
        "\tif (g_menuPage == kMenuPageMenuStyle) {",
        "\tif (g_menuPage == kMenuPageCustomHudHub) {",
    ).replace("MenuInvalidateFont()", "MenuShellInvalidateFont()")

    shell_cpp = f"""#include "skeeto_menu_shell_pages.h"
#include "skeeto_engine_helpers.h"

extern void MenuShellInvalidateFont();
extern void MenuShellApplyLayeredAlpha();
extern void MenuShellLanguagePublish();
extern bool g_needDefaultMenuBind;
extern int g_soundVolumeMenuSel;
extern int g_soundVolumeAuxSel;

static int CycleWrap(int v, int lo, int hi) {{
\tint n = v + 1;
\tif (n > hi) n = lo;
\treturn n;
}}
static int CycleStep(int v, int lo, int hi, int step) {{
\tint n = v + step;
\tif (n > hi) n = lo;
\treturn n;
}}

bool MenuShellRootKey(int digit) {{
\tif (g_menuPage != kMenuPageRoot) return false;
{root_key}
\treturn true;
}}

bool MenuShellStyleKey(int digit) {{
\tif (g_menuPage != kMenuPageMenuStyle) return false;
{style_key}
\treturn true;
}}

void MenuShellStyleAdjustAlpha(int delta) {{
\tif (g_menuPage != kMenuPageMenuStyle) return;
\tg_uiBgAlpha += delta;
\tMenuShellClampStyle();
\tSaveSettings();
\tLog("menu: uiBgAlpha=%d", g_uiBgAlpha);
\tMenuShellApplyLayeredAlpha();
}}

int MenuShellRootSubForTargetPage(int targetPage) {{
\tfor (int i = 0; i < MenuRootItemCount(); ++i) {{
\t\tif (kMenuRootItems[i].targetPage == targetPage)
\t\t\treturn i / kMenuRootItemsPerPage;
\t}}
\treturn -1;
}}
"""
    (CORE / "skeeto_menu_shell_pages.cpp").write_text(shell_cpp, encoding="utf-8")

    xhair_h = f"""#pragma once
#include "skeeto_clientux_scan.h"
#include "skeeto_menu_page.h"
#include "skeeto_no_corpse.h"
#include "skeeto_proxy_bridge.h"
#include "skeeto_surf_helpers.h"
#include "skeeto_tex_xhair.h"
#include "skeeto_ui_text.h"
#include "skeeto_version.generated.h"
#include "skeeto_xhair_palette.h"
#include "skeeto_xhair_style.h"
#if !defined(SKEETO_CLIENT_RUNTIME_MENU_IDS)
#include "skeeto_menu_pages.h"
#endif
#include <Windows.h>

{xhair_hub.strip()}
{xhair_static.strip()}
{xhair_ring.strip()}
{xhair_tex.strip()}
{xhair_tp.strip()}

void XhairToggleHideOnReachFromMenu();
bool XhairMenuKey(int digit);
bool XhairMenuAdjust(int dir);

template <class Line, class Rule, class Footer, class OnOff, class Col>
void XhairHubMenuPaint(Line line, Rule rule, Footer footerNav,
\tCOLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, OnOff onoff, Col col) {{
\tif (g_menuPage != kMenuPageCrosshairHub) return;
\twchar_t buf[192]{{}};
{hub_paint}
}}

template <class Line, class Rule, class Footer, class OnOff, class Col, class LinePicked>
void XhairStaticMenuPaint(Line line, Rule rule, Footer footerNav,
\tCOLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
\tOnOff onoff, Col col, LinePicked linePicked) {{
\tif (g_menuPage != kMenuPageStaticCrosshair) return;
\twchar_t buf[192]{{}};
{static_paint}
}}

template <class Line, class Rule, class Footer, class OnOff, class Col, class LinePicked>
void XhairRingMenuPaint(Line line, Rule rule, Footer footerNav,
\tCOLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
\tOnOff onoff, Col col, LinePicked linePicked) {{
\tif (g_menuPage != kMenuPageRingCrosshair) return;
\twchar_t buf[192]{{}};
{ring_paint}
}}

template <class Line, class Rule, class Footer, class OnOff, class Col>
void XhairTextureMenuPaint(Line line, Rule rule, Footer footerNav,
\tCOLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
\tOnOff onoff, Col col) {{
\tif (g_menuPage != kMenuPageTextureCrosshair) return;
\twchar_t buf[192]{{}};
{tex_paint}
}}

template <class Line, class Rule, class Footer, class OnOff, class Col, class LinePicked>
void XhairTpMenuPaint(Line line, Rule rule, Footer footerNav,
\tCOLORREF cTitle, COLORREF cText, COLORREF cHint, COLORREF cMuted, COLORREF cAdjust,
\tOnOff onoff, Col col, LinePicked linePicked) {{
\tif (g_menuPage != kMenuPageXhairThirdPerson) return;
\twchar_t buf[192]{{}};
{tp_paint}
}}
"""
    (CORE / "skeeto_xhair_menu.h").write_text(xhair_h, encoding="utf-8")

    hub_key = key_body(text, "\tif (g_menuPage == kMenuPageCrosshairHub) {", "\tif (g_menuPage == kMenuPageStaticCrosshair) {")
    hub_key = hub_key.replace(
        "g_xhairSettings.hideOnReach = !g_xhairSettings.hideOnReach;",
        "XhairToggleHideOnReachFromMenu();",
    )
    static_key = key_body(text, "\tif (g_menuPage == kMenuPageStaticCrosshair) {", "\tif (g_menuPage == kMenuPageRingCrosshair) {")
    ring_key = key_body(text, "\tif (g_menuPage == kMenuPageRingCrosshair) {", "\tif (g_menuPage == kMenuPageTextureCrosshair) {")
    tex_key = key_body(text, "\tif (g_menuPage == kMenuPageTextureCrosshair) {", "\tif (g_menuPage == kMenuPageMenuStyle) {")
    tp_key = key_body(text, "\tif (g_menuPage == kMenuPageXhairThirdPerson) {", "\tif (g_menuPage == kMenuPageShotgunReload) {")

    adj_static = adjust_fn(text, "MenuAdjustStaticCrosshair")
    adj_ring = adjust_fn(text, "MenuAdjustRingCrosshair")
    adj_tex = adjust_fn(text, "MenuAdjustTextureCrosshair")
    adj_tp = adjust_fn(text, "MenuAdjustThirdPersonCrosshair")

    xhair_cpp = f"""#include "skeeto_xhair_menu.h"
#include "skeeto_engine_helpers.h"

extern void XhairNotifyChanged();
extern void XhairTick();
extern void TexXhairRefreshList();
extern int TexXhairIndexOf(const char* mat);
extern char g_texXhairList[kTexXhairMax][80];
extern int g_texXhairCount;
extern bool g_optGunDebugSpread;
extern char g_texXhairRecoveryBlockedMat[80];
extern int g_texXhairRecoveryCount;
extern DWORD g_texXhairCreateRetryAt;
extern int g_texXhairCreateFailures;

int g_staticXhairSel = 1;
int g_ringXhairSel = 1;
int g_texXhairSel = 1;
int g_tpXhairSel = 1;

extern bool g_reachAnimSuppress;
extern DWORD g_reachAnimHoldUntil;
extern int g_reachLogLeft;

void XhairToggleHideOnReachFromMenu() {{
\tg_xhairSettings.hideOnReach = !g_xhairSettings.hideOnReach;
\tif (!g_xhairSettings.hideOnReach) {{
\t\tg_reachAnimSuppress = false;
\t\tg_reachAnimHoldUntil = 0;
\t}} else {{
\t\tg_reachLogLeft = 64;
\t}}
\tSaveSettings();
\tLog("menu: xhairHideOnReach=%d", g_xhairSettings.hideOnReach ? 1 : 0);
}}

static void MenuAppendAdjust(wchar_t* buf, int cap) {{
\tif (!buf || cap < 8 || !buf[0]) return;
\twcsncat_s(buf, cap, UiText(UiId::TextXhairAdjustMark, L"  - / + 调节"), _TRUNCATE);
}}

static int CycleWrapDir(int v, int lo, int hi, int dir) {{
\tif (hi < lo) return lo;
\tif (v < lo || v > hi) v = lo;
\tif (dir < 0) return v <= lo ? hi : v - 1;
\treturn v >= hi ? lo : v + 1;
}}

{adj_static.replace('MenuAdjustStaticCrosshair_impl', 'MenuAdjustStaticCrosshair')}
{adj_ring.replace('MenuAdjustRingCrosshair_impl', 'MenuAdjustRingCrosshair')}
{adj_tex.replace('MenuAdjustTextureCrosshair_impl', 'MenuAdjustTextureCrosshair')}
{adj_tp.replace('MenuAdjustThirdPersonCrosshair_impl', 'MenuAdjustThirdPersonCrosshair')}

bool XhairMenuAdjust(int dir) {{
\tif (g_menuPage == kMenuPageStaticCrosshair) {{ MenuAdjustStaticCrosshair(dir); return true; }}
\tif (g_menuPage == kMenuPageRingCrosshair) {{ MenuAdjustRingCrosshair(dir); return true; }}
\tif (g_menuPage == kMenuPageTextureCrosshair) {{ MenuAdjustTextureCrosshair(dir); return true; }}
\tif (g_menuPage == kMenuPageXhairThirdPerson) {{ MenuAdjustThirdPersonCrosshair(dir); return true; }}
\treturn false;
}}

bool XhairMenuKey(int digit) {{
\tif (g_menuPage == kMenuPageCrosshairHub) {{
{hub_key}
\t\treturn true;
\t}}
\tif (g_menuPage == kMenuPageStaticCrosshair) {{
{static_key}
\t\treturn true;
\t}}
\tif (g_menuPage == kMenuPageRingCrosshair) {{
{ring_key}
\t\treturn true;
\t}}
\tif (g_menuPage == kMenuPageTextureCrosshair) {{
{tex_key}
\t\treturn true;
\t}}
\tif (g_menuPage == kMenuPageXhairThirdPerson) {{
{tp_key}
\t\treturn true;
\t}}
\treturn false;
}}
"""
    (CORE / "skeeto_xhair_menu.cpp").write_text(xhair_cpp, encoding="utf-8")

    # reach externs stay in runtime — export for xhair menu
    print("wave6_gen_sources: wrote shell + xhair TUs")


if __name__ == "__main__":
    main()