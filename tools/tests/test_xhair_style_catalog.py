import _fixture_paths
import re
import sys
import tempfile
import unittest
from pathlib import Path
from test_support.harness import CPP17, CORE, compile_cpp, write_cpp, check_fixture


ROOT = Path(__file__).resolve().parents[2]
from skeeto_core_paths import CORE, locate

STYLE = locate("skeeto_xhair_style.cpp")

FIXTURE = r'''
#include <Windows.h>
#include <gdiplus.h>
#include "view/skeeto_xhair_style.h"
#include <cassert>
#include <cstring>
#include <algorithm>
#include <string>
#include <utility>
#include <vector>

HWND g_gameHwnd = nullptr;

static void Load(FILE* f) {
    XhairResetSettingsDefaults();
    XhairLoadContext ctx;
    char line[256];
    while (fgets(line, sizeof(line), f)) XhairLoadSetting(line, ctx);
    XhairFinishLoading(ctx);
    ClampXhair();
}

static void LoadText(const char* text) {
    FILE* f = fopen("settings.ini", "w+");
    assert(f && fputs(text, f) >= 0);
    rewind(f);
    Load(f);
    assert(fclose(f) == 0);
}

static void CheckSettings() {
    const auto& s = g_xhairSettings;
    assert(!s.enabled && s.ringEnabled && s.hideAll && s.hideOnReach && g_optGunDebugSpread);
    assert(s.ringMode == 2 && s.ringAlpha == 100);
    assert(s.thirdPersonEnabled && s.thirdPersonStyle == 3 && s.thirdPersonSize == 60);
    assert(s.textureEnabled && s.textureFullscreen && s.textureSize == 145);
    assert(!strcmp(s.textureMaterial, "scope/test"));
    assert(s.style == 19 && XhairT().length == 24 && XhairT().dot == 7);
    assert(XhairT().size == 50 && XhairT().alpha == 10);
}

#ifdef SKEETO_TEST_XHAIR_ENGINE
static DWORD tick = 500;
#define GetTickCount() tick
#include "view/skeeto_xhair_engine.cpp"
#undef GetTickCount

void* g_cvar = nullptr;
static bool alive = false;
static int unlocks = 0;
static int reads = 0;
static int stockCrosshair = 1;
static std::vector<std::pair<std::string, int>> writes;
bool IfaceAlive(void*) { return alive; }
bool UnlockConCommand(const char*, int, int) { ++unlocks; return true; }
void Log(const char*, ...) {}
int CvarGetIntRange(const char* name, int, int, int fallback) {
    ++reads;
    if (!strcmp(name, "cl_crosshair_blue")) return fallback;
    if (!strcmp(name, "cl_crosshair_alpha")) return 192;
    if (!strcmp(name, "cl_crosshair_circle_mode")) return 2;
    if (!strcmp(name, "crosshair")) return stockCrosshair;
    return 0;
}
void CvarSetInt(const char* name, int value) {
    writes.emplace_back(name, value);
    if (!strcmp(name, "crosshair")) stockCrosshair = value;
}

static void CheckEngineCvars() {
    int engine = 0;
    XhairEngineUnlockCvars();
    assert(unlocks == 0);
    g_cvar = &engine;
    XhairEngineUnlockCvars();
    assert(unlocks == 8);

    XhairEngineSync(&engine, true, true);
    assert(writes.empty() && reads == 0 && !XhairEngineHasOverride());
    alive = true;
    XhairEngineSync(&engine, true, true);
    assert(unlocks == 8 && reads == 8 && writes.size() == 8 && XhairEngineHasOverride());
    assert(writes.front() == std::make_pair(std::string("crosshair"), 1));
    assert(writes[3] == std::make_pair(std::string("cl_crosshair_circle_alpha"), XhairRingAlphaEngine()));

    writes.clear();
    tick += 1499;
    XhairEngineSync(&engine, true, true);
    assert(writes.empty());
    ++tick;
    XhairEngineSync(&engine, true, true);
    assert(reads == 8 && writes.size() == 8);
    writes.clear();
    XhairEngineInvalidate();
    XhairEngineSync(&engine, true, true);
    assert(reads == 8 && writes.size() == 8);

    writes.clear();
    XhairEngineSync(&engine, false, true);
    assert(reads == 8 && writes.size() == 8 && XhairEngineHasOverride());
    assert(writes.front() == std::make_pair(std::string("crosshair"), 1));
    assert(writes[3] == std::make_pair(std::string("cl_crosshair_alpha"), 192));
    assert(writes.back() == std::make_pair(std::string("crosshair"), 0));
    assert(std::none_of(writes.begin(), writes.end(), [](const auto& x) { return x.first == "cl_crosshair_blue"; }));

    writes.clear();
    XhairEngineSync(&engine, false, false);
    assert(writes.size() == 7 && !XhairEngineHasOverride());
    assert(writes.front() == std::make_pair(std::string("crosshair"), 1));
    writes.clear();
    XhairEngineSync(&engine, false, false);
    XhairEngineNoteDisabled();
    assert(writes.empty() && reads == 8);
    XhairEngineSetCfOverride(&engine, true);
    writes.clear();
    XhairEngineSetCfOverride(&engine, false);
    assert(writes.size() == 1 && stockCrosshair == 1);

    // The suite keeps owning the stock switch across a CF handoff.
    for (int original : {0,1}) {
        stockCrosshair = original;
        writes.clear();
        XhairEngineSync(&engine, false, false, true);
        assert(XhairSuiteActive() && !stockCrosshair && writes.size()==1);
        XhairEngineSync(&engine, false, false, true);
        assert(writes.size()==1);
        XhairEngineSetCfOverride(&engine, true);
        assert(XhairSuiteActive() && !stockCrosshair);
        XhairEngineSetCfOverride(&engine, false);
        assert(XhairSuiteActive() && !stockCrosshair);
        XhairEngineSync(&engine, false, false);
        assert(!XhairSuiteActive() && !XhairEngineHasOverride() && stockCrosshair==original);
        for (auto& entry : writes) assert(entry.first=="crosshair");
    }

    // CF first, then the legacy ring, then CF releases before the ring.
    XhairEngineSetCfOverride(&engine, true);
    assert(stockCrosshair == 0);
    XhairEngineSync(&engine, true, true);
    assert(stockCrosshair == 0);
    XhairEngineSetCfOverride(&engine, false);
    assert(stockCrosshair == 1);
    XhairEngineSync(&engine, false, false);
    assert(stockCrosshair == 1 && !XhairEngineHasOverride());

    // Ring first, with an originally disabled stock crosshair. Disabling
    // the ring while CF owns the view must not restore the temporary 1.
    stockCrosshair = 0;
    XhairEngineSync(&engine, true, true);
    assert(stockCrosshair == 1);
    XhairEngineSetCfOverride(&engine, true);
    assert(stockCrosshair == 0);
    XhairEngineSync(&engine, false, false);
    assert(stockCrosshair == 0);
    XhairEngineSetCfOverride(&engine, false);
    assert(stockCrosshair == 0 && !XhairEngineHasOverride());
}
#endif

int main() {
    LoadText("");
    assert(!g_xhairSettings.enabled && g_xhairSettings.style == 1 && XhairT().dot == 3);
    LoadText("xhair_length=16\nxhair_dot=11\nxhair_style=2\n"
             "xhair_tex_mat=vgui/gfx/vgui/crosshair\nxhair_tex_full=1\n");
    assert(XhairT().length == 16 && XhairT().dot == 4);
    assert(!g_xhairSettings.textureMaterial[0] && !g_xhairSettings.textureFullscreen);

    LoadText("xhair=1\nxhair=0\nXHAIR=1\nxhair_ring=1\nxhair_ring_mode=1\nxhair_ring_alpha=999\n"
             "xhair_hide_all=1\nxhair_hide_on_reach=1\nxhair_gun_debug_spread=1\n"
             "xhair_thirdperson_fix=1\nxhair_tp_style=999\nxhair_tp_size=1\n"
             "xhair_style=19\nxhair_length=3\nxhair_p20=1,100,8,4,2,0,1,100\n"
             "xhair_p19=7,12,999,3,2,7,1,1\n"
             "xhair_tex=1\nxhair_tex_size=180\nxhair_tex_mat=scope/test\n"
             "xhair_tex_t0=scope/test,145,1\nxhair_tex_t1=scope/test,180,0");
    CheckSettings();
    FILE* f = fopen("settings.ini", "w+");
    assert(f);
    TexXhairRememberCurrent();
    XhairSavePrimarySettings(f);
    XhairSaveDebugSpreadSetting(f);
    XhairSaveVisibilitySettings(f);
    XhairSaveStyleSettings(f);
    rewind(f);
    Load(f);
    assert(fclose(f) == 0);
    CheckSettings();
    XhairResetCurrentStyle();
    assert(XhairT().length == 8 && XhairT().dot == 3 && XhairT().alpha == 100);

#ifdef SKEETO_TEST_XHAIR_ENGINE
    CheckEngineCvars();
#endif
    Gdiplus::GdiplusStartupInput in;
    ULONG_PTR token = 0;
    assert(Gdiplus::GdiplusStartup(&token, &in, nullptr) == Gdiplus::Ok);
    XhairSetDrawHeight(1080);
    for (int style = 0; style < kXhairStyleCount; ++style) {
        g_xhairSettings.style = style;
        XhairResetCurrentStyle();
        const int size = XhairWantWin();
        assert(size >= 32 && size <= 512);
        Gdiplus::Bitmap bmp(size, size, PixelFormat32bppPARGB);
        {
            Gdiplus::Graphics gfx(&bmp);
            gfx.Clear(Gdiplus::Color(0, 0, 0, 0));
            XhairDrawAll(gfx, size * .5f, size * .5f);
            assert(gfx.GetLastStatus() == Gdiplus::Ok);
        }
        Gdiplus::Color pixel;
        bool painted = false;
        for (int y = 0; y < size && !painted; ++y)
            for (int x = 0; x < size && !painted; ++x)
                painted = bmp.GetPixel(x, y, &pixel) == Gdiplus::Ok && pixel.GetAlpha() != 0;
        assert(painted);
    }
    Gdiplus::GdiplusShutdown(token);
}
'''


class XhairStyleCatalogChecks(unittest.TestCase):
    def test_x_variants_are_appended_with_factory_tunes_and_draw_cases(self):
        source = STYLE.read_text(encoding="utf-8-sig")
        count_match = re.search(r"kXhairStyleCount\s*=\s*(\d+)", STYLE.with_suffix(".h").read_text())
        self.assertIsNotNone(count_match)
        count = int(count_match.group(1))

        names_match = re.search(
            r"kXhairStyleNames\s*=\s*\{\{(.*?)\}\};", source, re.S
        )
        self.assertIsNotNone(names_match)
        names = re.findall(r"\{UiId::(\w+),\s*L\"[^\"]+\"\}", names_match.group(1))
        self.assertEqual(count, len(names))
        self.assertEqual(
            names[-4:],
            ["XhairStyleX", "XhairStyleXDot", "XhairStyleXRing", "XhairStyleXRingDot"],
        )

        factory_match = re.search(
            r"kXhairFactory\[kXhairStyleCount\]\s*=\s*\{(.*?)\n\};", source, re.S
        )
        self.assertIsNotNone(factory_match)
        tunes = re.findall(r"^\s*\{\s*\d+\s*,\s*\d+\s*,\s*\d+\s*,\s*\d+\s*,\s*\d+\s*,\s*\d+\s*,\s*\d+\s*,\s*\d+\s*\}", factory_match.group(1), re.M)
        self.assertEqual(count, len(tunes))

        draw_match = re.search(
            r"void XhairDrawAll\(.*?\n\}(?=\n\nint XhairStyleSig)",
            source,
            re.S,
        )
        self.assertIsNotNone(draw_match)
        draw = draw_match.group(0)
        self.assertIn("auto xCross = [&]()", draw)
        cases = {
            int(number): body
            for number, body in re.findall(
                r"case\s+(\d+):\s*//[^\n]*([\s\S]*?)(?=\n\s*case\s+\d+:|\n\s*default:)",
                draw,
            )
        }
        self.assertTrue(all(i in cases for i in range(16, 20)))
        for i in range(16, 20):
            self.assertIn("xCross();", cases[i])
        self.assertIn("maybeDot();", cases[17])
        self.assertIn("XhairCircleAA", cases[18])
        self.assertIn("XhairCircleAA", cases[19])
        self.assertIn("maybeDot();", cases[19])

    def test_settings_roundtrip_and_factory_render(self):
        with tempfile.TemporaryDirectory(prefix="skeeto-xhair-style-") as temp:
            work = Path(temp)
            cpp = write_cpp(work / "fixture.cpp", FIXTURE)
            exe = work / "fixture.exe"
            xhair_engine = locate("skeeto_xhair_engine.cpp")
            extra_flags = ("/DSKEETO_TEST_XHAIR_ENGINE",) if xhair_engine.is_file() else ()
            settings = locate("skeeto_settings_registry.cpp")
            extra = [settings, locate("skeeto_settings_fields.cpp")] if settings.is_file() else []
            ui_text = locate("skeeto_ui_text.cpp")
            compile_cpp([cpp, STYLE, *extra, ui_text], exe, flags=(*CPP17, *extra_flags),
                        includes=[CORE], libs=["user32.lib", "gdi32.lib", "gdiplus.lib"])
            check_fixture(exe, timeout=10)


if __name__ == "__main__":
    unittest.main()
