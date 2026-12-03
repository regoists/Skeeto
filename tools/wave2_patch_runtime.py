"""Apply paint/key forwarding patches to skeeto_client_runtime.cpp (Phase E wave 2)."""
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
path = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
text = path.read_text(encoding="utf-8")

# Remove hit feedback menu descriptor block (moved to skeeto_hit_feedback_menu.h)
start = text.index("enum class HitFeedbackMenuAction : unsigned char {")
end = text.index("enum class SkeetoScriptMenuAction : unsigned char {")
text = text[:start] + text[end:]

HIT_LAMBDA = """\tauto hitOutlinePageTip = [&](const wchar_t* tip) {
\t\tMenuNoteBottom(g_menuContentBottom + MenuDesignLineH() + 10);
\t\tif (!g_menuLayoutDry) {
\t\t\tstatic unsigned long s_hitPageTipFont = 0;
\t\t\tstatic int s_hitPageTipFontEpoch = 0;
\t\t\tconst unsigned long useFont = MenuOutlineTipFont(&s_hitPageTipFont, &s_hitPageTipFontEpoch);
\t\t\tconst int tipY = MenuSy(g_menuFrameDesignH - MenuFooterReserve() - MenuDesignLineH());
\t\t\tconst int tipX = MenuSx(14);
\t\t\tconst int tipMaxR = MenuSx(MenuFrameDesignW() - 14);
\t\t\tint drawX = tipX;
\t\t\tconst int tipW = SurfTextWFont(useFont, tip);
\t\t\tif (drawX + tipW > tipMaxR) drawX = tipMaxR - tipW;
\t\t\tif (drawX < tipX) drawX = tipX;
\t\t\tSurfTextAt(useFont, drawX, tipY, RGB(255, 56, 56), tip);
\t\t}
\t};
\tauto menuPaintHitFeedback = [&]() -> bool {
\t\treturn HitFeedbackMenuPaint(line, rule, footerNav, hitOutlinePageTip,
\t\t\tcTitle, cText, cHint, cMuted, cSection, cAdjust);
\t};
"""

m0 = "\tauto menuPaintHitFeedback = [&]() -> bool {"
m1 = "\t// Pages A: discovery through panel-style pages (short else-if ladder)."
i0 = text.index(m0)
i1 = text.index(m1)
text = text[:i0] + HIT_LAMBDA + text[i1:]

def replace_page_block(page_if: str, replacement: str, next_marker: str, label: str) -> None:
    global text
    a = text.index(page_if)
    b = text.index(next_marker, a + 1)
    text = text[:a] + replacement + text[b:]

replace_page_block(
    "\t\t} else if (g_menuPage == kMenuPageElimHud) {",
    "\t\t} else if (g_menuPage == kMenuPageElimHud) {\n"
    "\t\t\tElimHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);\n",
    "\t\t} else if (g_menuPage == kMenuPageElimLines) {",
    "elim paint",
)
replace_page_block(
    "\t\t} else if (g_menuPage == kMenuPageElimLines) {",
    "\t\t} else if (g_menuPage == kMenuPageElimLines) {\n"
    "\t\t\tElimHudLinesMenuPaint(line, rule, footerNav, cTitle, cText, cHint);\n",
    "\t\t} else if (g_menuPage == kMenuPageCustomHudHub) {",
    "elim lines paint",
)
replace_page_block(
    "\t\tif (g_menuPage == kMenuPageSpeed) {",
    "\t\tif (g_menuPage == kMenuPageSpeed) {\n"
    "\t\t\tSpeedHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);\n",
    "\t\tif (g_menuPage == kMenuPageRoundTimer) {",
    "speed paint",
)
replace_page_block(
    "\t\tif (g_menuPage == kMenuPageRoundTimer) {",
    "\t\tif (g_menuPage == kMenuPageRoundTimer) {\n"
    "\t\t\tRoundTimerHudMenuPaint(line, rule, footerNav, cTitle, cText, cHint, cMuted, cHudOff, cAdjust);\n",
    "\t\tif (g_menuPage == kMenuPageTeamHealth) {",
    "timer paint",
)

# Key handler blocks inside MenuProcessKeyImpl only
impl_a = text.index("static void MenuProcessKeyImpl(int digit) {")
impl_b = text.index("static void MenuProcessKey(int digit) {", impl_a)
impl = text[impl_a:impl_b]


def replace_in_impl(old_start: str, new_block: str, end_marker: str) -> str:
    a = impl.index(old_start)
    b = impl.index(end_marker, a + len(old_start))
    return impl[:a] + new_block + impl[b:]


impl = replace_in_impl(
    "\tif (g_menuPage == kMenuPageElimHud) {",
    "",
    "\tif (g_menuPage == kMenuPageCustomHudHub) {",
)
impl = replace_in_impl(
    "\tif (g_menuPage == kMenuPageSpeed) {",
    "",
    "\tif (g_menuPage == kMenuPageTeamHealth) {",
)
hit_a = impl.index("\t// Hit-feedback actions are indexed by the same descriptor order used by Paint.")
impl = impl[:hit_a].rstrip() + "\n}\n"
text = text[:impl_a] + impl + text[impl_b:]

sub = (
    "\tif (FpbMenuKey(digit)) return;\n"
    "\tif (ElimHudMenuKey(digit)) return;\n"
    "\tif (ElimHudLinesMenuKey(digit)) return;\n"
    "\tif (SpeedHudMenuKey(digit)) return;\n"
    "\tif (RoundTimerHudMenuKey(digit)) return;\n"
    "\tif (HitFeedbackMenuKey(digit)) return;\n"
)
if "\tif (ElimHudMenuKey(digit)) return;" not in text:
    text = text.replace("\tif (FpbMenuKey(digit)) return;\n", sub, 1)

adj_old = (
    "\tif (g_menuPage == kMenuPageElimHud) {\n"
    "\t\tif (MenuShiftHeld()) MenuAdjustElimFont(dir * kHudFontStep);\n"
    "\t\telse MenuBumpHudScale(&g_elimScale, dir * kHudScaleStep);\n"
    "\t\treturn;\n"
    "\t}\n"
    "\tif (g_menuPage == kMenuPageSpeed) {\n"
    "\t\tif (MenuShiftHeld()) MenuAdjustSpeedFont(dir * kHudFontStep);\n"
    "\t\telse MenuBumpHudScale(&g_speedScale, dir * kHudScaleStep);\n"
    "\t\treturn;\n"
    "\t}\n"
    "\tif (g_menuPage == kMenuPageRoundTimer) {\n"
    "\t\tif (MenuShiftHeld()) MenuAdjustTimerFont(dir * kHudFontStep);\n"
    "\t\telse MenuBumpHudScale(&g_timerScale, dir * kHudScaleStep);\n"
    "\t\treturn;\n"
    "\t}\n"
)
adj_new = (
    "\tif (ElimHudMenuAdjust(dir)) return;\n"
    "\tif (SpeedHudMenuAdjust(dir)) return;\n"
    "\tif (RoundTimerHudMenuAdjust(dir)) return;\n"
)
text = text.replace(adj_old, adj_new, 1)

sfx_old = """static void MenuAdjustSfxVol(int delta) {
\tif (!g_menuVisible) return;
\tif (g_menuPage != kMenuPageHitFeedback) return;
\tg_optSfxVol += delta;
\tMenuShellClampSfxVol();
\tAudioMixerPushConVars();
\tSaveSettings();
\tLog("menu: sfxVol=%d", g_optSfxVol);
\tEngClientCmd("play buttons/button14");
}"""
text = text.replace(
    sfx_old,
    "static void MenuAdjustSfxVol(int delta) { HitFeedbackMenuAdjustSfxVol(delta); }",
    1,
)

bridge = """
bool HitFeedbackMenuParticlePlatformEffective() { return SkeetoParticlePlatformEffectiveEnabled(); }
int HitFeedbackMenuParticlePlatformCmdOverride() { return g_skeetoParticlePlatformCmdOverride; }
bool HitFeedbackMenuCatalogRecoveryDone() { return g_feedbackCatalogRecoveryDone; }
void HitFeedbackMenuCycleStreakWindow() { CycleFeedbackStreakWindow(); }
void HitFeedbackMenuPrecache(const char* reason) {
\tif (g_engine && EngInGame() && !EngDrawingLoading())
\t\tPrecacheSelectedParticles(reason);
}
void HitFeedbackMenuOnKillFxEnabled() {
\tif (g_engine && EngInGame() && !EngDrawingLoading())
\t\tPrecacheSelectedParticles("menu-selection");
}
void HitFeedbackMenuOnIconDisabled() {
\tif (g_overlayClearAt)
\t\tg_overlayBoundaryClearPending.store(true, std::memory_order_release);
}
void HitFeedbackMenuOnBloodSplatDisabled() {
\tg_bloodSplatDue.store(0, std::memory_order_release);
}
void HitFeedbackMenuResetStyleStreaks() {
\tg_ciStreak = 0;
\tg_siStreak = 0;
\tg_ciStreakLastKillAt = 0;
\tg_siStreakLastKillAt = 0;
}
void HitFeedbackMenuNoteBottom(int designY) { MenuNoteBottom(designY); }

"""
if "HitFeedbackMenuParticlePlatformEffective" not in text:
    text = text.replace("BOOL APIENTRY ClientRuntimeDllMain(", bridge + "BOOL APIENTRY ClientRuntimeDllMain(", 1)

path.write_text(text, encoding="utf-8")
print("wave2 runtime patch ok")