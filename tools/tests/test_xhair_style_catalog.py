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
#include "view/skeeto_xhair_texture.h"
#include "platform/skeeto_game_files.h"
#include "settings/skeeto_settings_registry.h"
#include <cassert>
#include <cstring>
#include <algorithm>
#include <set>
#include <string>
#include <utility>
#include <vector>

HWND g_gameHwnd = nullptr;
char g_gameL4d2Dir[MAX_PATH]{};
static int screenHeight=1080;
static bool workshop=false;
static std::vector<std::string> mounted;

bool SurfGetScreenSize(int* w, int* h) {
    *w=1920; *h=screenHeight;
    return true;
}
bool DlcGameFileExists(const char* name) {
    return workshop && (!strcmp(name,"materials/vgui/crosshair.vmt")
                     || !strcmp(name,"materials/vgui/hud/crosshair.vmt"));
}
int DlcForEachGameGlobLimited(const char* glob, int limit, void (*visit)(const char*, void*), void* ctx) {
    assert(!strcmp(glob,"materials/skeeto/xhair/*.vmt"));
    const int count=(std::min)(limit,int(mounted.size()));
    for (int i=0;i<count;++i) visit(mounted[i].c_str(),ctx);
    return count;
}

static void Load(FILE* f) {
    SkeetoSettingsResetAll();
    XhairSettingsLoadBegin();
    char line[256];
    while (fgets(line, sizeof(line), f)) SkeetoSettingsLoadLine(line);
    XhairSettingsLoadEnd();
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

using Group=TexXhairGroup;
static void Selection(Group expected,int index,int count) {
    const auto s=TexXhairCurrentSelection();
    assert(s.group==expected && s.index==index && s.count==count);
    if (index>=0) assert(s.name && *s.name);
}

static void ReloadSettings() {
    FILE* f=fopen("settings.ini","w+");
    assert(f);
    TexXhairRememberCurrent();
    assert(SkeetoSettingsSaveAll(f));
    rewind(f);
    Load(f);
    assert(fclose(f)==0);
}

// Fixture names are independent of the production classifier and any
// installed asset pack. Only the GAME enumeration and screen size are fake.
static void CheckTextureCatalog() {
    static_assert(kTexXhairMax==256);
    auto& cfg=g_xhairSettings;
    LoadText("");
    TexXhairRefreshList();
    assert(g_texXhairCount==0 && !TexXhairPickCurrent());
    assert(!TexXhairCycle(true,1) && !TexXhairCycle(false,-1));
    assert(!cfg.textureMaterial[0] && TexXhairCurrentSelection().index==-1);

    const char* presets[]={
        "anillo","biohazard","calavera","chevron","corazon","corchetes","cruz_fina","cruz_t",
        "cyberpunk","holo_roja","lust_tattoo","mil_dot","neon_cian_rosa","neon_cyber",
        "neon_doble","neon_sunset","neon_tri","pro","pro_amarilla","pro_amarilla_t",
        "pro_cian_gruesa","pro_clasica","pro_contorno","pro_larga_cian","pro_mas_blanco",
        "pro_micro_blanca","pro_micro_cian","pro_micro_verde","pro_punto_cuadrado",
        "pro_punto_halo","pro_rosa_contorno","pro_t_rosa","pro_verde_punto","pulso","punto",
        "rainbow_cross","red_circle","rgb_anillo","rgb_cruz","rgb_diamante","rgb_estrella",
        "rgb_giro","rgb_hexagono","rgb_latido","rgb_pro","rgb_punto","rgb_triangulo",
        "t_shape","tactica","vortice","vrchat"
    };
    const char* cod[]={
        "bo6_90splaid","bo6_christmas","bo6_occult","bo6_s2special","bo6_s35jcrafts",
        "bo6_s35ssword","bo6_s3brush","bo6_s3carver","bo6_s3comics","bo6_s3ev7a",
        "bo6_s45pday","bo6_s55beach","bo6_s55queen","bo6_s5alterego","bo6_s6upside",
        "bo6_tactvamp","bo6_transparent",
        "bo7_s3aghillie","bo7_s5dshake","bo7_s3bamboo","bo7_s4tarot","bo7_s5dronelab",
        "bo7_s45organ","bo7_s55cosmich","bo7_s15inventor","bo7_aerial","bo7_general",
        "bo7_s15science","bo7_s15soupedup","bo7_s1mechaeagle","bo7_s25guild",
        "bo7_s25milspace","bo7_s2cshift","bo7_s2darkbook","bo7_s2rechargue","bo7_s2teleport",
        "bo7_s35bloodflow","bo7_s35pyroman","bo7_s35silverzm","bo7_s35pcydon","bo7_spider",
        "bo7_s6wilder","bo7_s6ppatch","bo7_s6mayhem","bo7_s6lucky","bo7_s6clowns",
        "bo7_s6break","bo7_s6alien","bo7_s5bwred","bo7_s45slim"
    };
    static_assert(_countof(presets)==51 && _countof(cod)==50);
    for (auto stem:cod) mounted.emplace_back(std::string(stem)+".vmt");
    for (auto stem:presets) mounted.emplace_back(std::string(stem)+".vmt");
    mounted.insert(mounted.end(),{"PRO.VMT","BO6_S35SSWORD.vmt","pro_local.vmt","bo70_x.vmt","ignore.vtf"});
    workshop=true;
    TexXhairRefreshList();
    assert(g_texXhairCount==51+17+33+4);
    Selection(Group::Presets,-1,51);
    assert(!TexXhairCurrentSelection().name && !cfg.textureMaterial[0]);
    assert(TexXhairPickCurrent() && cfg.textureSize==80 && !cfg.textureFullscreen);

    // Walk every member, wrapping backwards from the first and forwards
    // from the last. Mounted workshop files must not pollute the presets.
    const std::set<std::string> large={
        "bo6_christmas","bo6_occult","bo6_s2special","bo7_s25guild","bo7_s35pyroman",
        "bo7_s4tarot","bo7_s6ppatch","bo7_s35pcydon"
    };
    auto walk=[&](Group group,int n) {
        std::set<std::string> seen;
        for (int i=0;i<n;++i) {
            Selection(group,i,n);
            assert(seen.insert(cfg.textureMaterial).second);
            const bool game=group==Group::Bo6 || group==Group::Bo7;
            const char* stem=strrchr(cfg.textureMaterial,'/')+1;
            assert(!strcmp(TexXhairCurrentSelection().name,game ? stem+4 : stem));
            assert(cfg.textureSize==(game ? large.count(stem) ? 150 : 110 : 80));
            assert(!cfg.textureFullscreen);
            assert(TexXhairCycle(false,1));
        }
        Selection(group,0,n);
        assert(TexXhairCycle(false,-1));
        Selection(group,n-1,n);
        assert(TexXhairCycle(false,1));
        return seen;
    };
    const auto base=walk(Group::Presets,51);
    for (auto stem:presets) assert(base.count(std::string("skeeto/xhair/")+stem));
    assert(TexXhairCycle(true,1));
    const auto bo6=walk(Group::Bo6,17);
    assert(TexXhairCycle(true,1));
    const auto bo7=walk(Group::Bo7,33);
    for (auto stem:cod)
        assert((stem[2]=='6' ? bo6 : bo7).count(std::string("skeeto/xhair/")+stem));
    assert(TexXhairCycle(true,1));
    const auto custom=walk(Group::Custom,4);
    for (auto key:{"vgui/crosshair","vgui/hud/crosshair","skeeto/xhair/pro_local","skeeto/xhair/bo70_x"})
        assert(custom.count(key));
    assert(TexXhairCycle(true,1));
    Selection(Group::Presets,0,51);
    assert(TexXhairCycle(true,-1));
    Selection(Group::Custom,0,4);

    // A workshop selection with only the legacy size/full keys survives
    // both a full lap and a trip to a different group.
    LoadText("xhair_tex_mat=vgui/hud/crosshair\nxhair_tex_size=230\nxhair_tex_full=1\n");
    assert(!strcmp(TexXhairPickCurrent(),"vgui/hud/crosshair"));
    for (int i=0;i<4;++i) assert(TexXhairCycle(false,-1));
    assert(!strcmp(cfg.textureMaterial,"vgui/hud/crosshair"));
    assert(cfg.textureSize==230 && cfg.textureFullscreen);
    assert(TexXhairCycle(true,1) && TexXhairCycle(true,-1));
    assert(!strcmp(cfg.textureMaterial,"vgui/hud/crosshair"));
    assert(cfg.textureSize==230 && cfg.textureFullscreen);

    // A single non-empty group must work as the first selection. At 1440p
    // the 110px style rounds to 150px, the large style to 200px.
    workshop=false;
    screenHeight=1440;
    LoadText("");
    mounted={"bo6_s35ssword.vmt","bo6_christmas.vmt"};
    TexXhairRefreshList();
    Selection(Group::Bo6,-1,2);
    assert(TexXhairCycle(false,1));
    assert(!TexXhairCycle(true,1));
    for (int i=0;i<2;++i) {
        Selection(Group::Bo6,i,2);
        assert(cfg.textureSize==(!strcmp(cfg.textureMaterial,"skeeto/xhair/bo6_christmas") ? 200 : 150));
        assert(TexXhairCycle(false,1));
    }
    screenHeight=1080;

    LoadText("xhair_tex_mat=skeeto/xhair/bo6_unmounted\n");
    Selection(Group::Bo6,-1,2);
    assert(!strcmp(cfg.textureMaterial,"skeeto/xhair/bo6_unmounted"));
    assert(TexXhairCycle(false,-1));
    Selection(Group::Bo6,0,2);

    // The old INI uses a material name, not a global index. Test it with
    // empty groups in both directions and a different mount order.
    mounted={"bo7_s3aghillie.vmt","pulso.vmt","bo7_s4tarot.vmt"};
    LoadText("xhair_tex_mat=skeeto/xhair/pulso\nxhair_tex_t63=skeeto/xhair/pulso,145,1\n");
    TexXhairRefreshList();
    Selection(Group::Presets,0,1);
    assert(!TexXhairCycle(false,-1));
    assert(cfg.textureSize==145 && cfg.textureFullscreen);
    assert(TexXhairCycle(true,-1));
    Selection(Group::Bo7,0,2);
    const std::string first=cfg.textureMaterial;
    assert(!cfg.textureFullscreen);
    cfg.textureSize=190;
    assert(TexXhairCycle(false,1));
    Selection(Group::Bo7,1,2);
    const std::string second=cfg.textureMaterial;
    assert(first!=second && cfg.textureSize!=190);
    cfg.textureSize=250;
    assert(TexXhairCycle(true,1));
    Selection(Group::Presets,0,1);
    assert(cfg.textureSize==145 && cfg.textureFullscreen);
    assert(TexXhairCycle(true,1));
    assert(cfg.textureMaterial==second && cfg.textureSize==250 && !cfg.textureFullscreen);
    ReloadSettings();
    std::reverse(mounted.begin(),mounted.end());
    TexXhairRefreshList();
    assert(TexXhairPickCurrent()==second && cfg.textureSize==250);
    assert(TexXhairCycle(false,-1));
    assert(cfg.textureMaterial==first && cfg.textureSize==190);

    // Exercise the actual tune writer and reader through the last slot.
    LoadText("");
    mounted.clear();
    for (int i=0;i<270;++i) mounted.emplace_back("workshop_"+std::to_string(i)+".vmt");
    TexXhairRefreshList();
    assert(g_texXhairCount==256 && TexXhairPickCurrent());
    for (int i=0;i<256;++i) {
        Selection(Group::Custom,i,256);
        cfg.textureSize=20+i;
        cfg.textureFullscreen=i%3==0;
        assert(TexXhairCycle(false,1));
    }
    ReloadSettings();
    for (int i=0;i<256;++i) {
        Selection(Group::Custom,i,256);
        assert(cfg.textureSize==20+i && cfg.textureFullscreen==(i%3==0));
        assert(TexXhairCycle(false,1));
    }
}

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
    ReloadSettings();
    CheckSettings();
    XhairResetCurrentStyle();
    assert(XhairT().length == 8 && XhairT().dot == 3 && XhairT().alpha == 100);

#ifdef SKEETO_TEST_XHAIR_ENGINE
    CheckEngineCvars();
#endif
    CheckTextureCatalog();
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
            # Compile the live catalog and selection code up to the renderer.
            # Binding/drawing needs the engine, which the offline test does not own.
            texture = locate("skeeto_xhair_texture.cpp").read_text(encoding="utf-8-sig")
            catalog = write_cpp(work / "catalog.cpp", texture[:texture.index("\nvoid TexXhairRebind(")])
            compile_cpp([cpp, STYLE, catalog, *extra, ui_text], exe, flags=(*CPP17, *extra_flags),
                        includes=[CORE], libs=["user32.lib", "gdi32.lib", "gdiplus.lib"])
            check_fixture(exe, timeout=10)


if __name__ == "__main__":
    unittest.main()
