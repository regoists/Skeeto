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
SPREAD_SOURCES = [locate("skeeto_spread_art.cpp"), locate("skeeto_spread_effects.cpp")]

FIXTURE = r'''
#include <atomic>
#include <Windows.h>
#include <gdiplus.h>
#include "view/skeeto_xhair_style.h"
#include "view/skeeto_xhair_texture.h"
#include "platform/skeeto_game_files.h"
#include "settings/skeeto_settings_registry.h"
#include "test_support/settings_capture.h"
#include <cassert>
#include <cstring>
#include <algorithm>
#include <set>
#include <string>
#include <utility>
#include <vector>

std::atomic<HWND> g_gameHwnd{nullptr};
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
    assert(s.ringStyle == 4 && s.ringScale == 160 && s.ringMotion == 2);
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
    assert(WriteRegisteredSettingsForFixture(f));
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
    assert(g_xhairSettings.ringStyle == 0 && g_xhairSettings.ringScale == 100);
    assert(g_xhairSettings.ringMotion == 1);
    LoadText("xhair_ring_style=99\nxhair_ring_scale=1\nxhair_ring_motion=-1\n");
    assert(g_xhairSettings.ringStyle == 0 && g_xhairSettings.ringScale == 70);
    assert(g_xhairSettings.ringMotion == 1);
    LoadText("xhair_ring_style=8\n");
    assert(g_xhairSettings.ringStyle == 8);
    LoadText("xhair_ring_style=9\n");
    assert(g_xhairSettings.ringStyle == 0);
    for (int mode=3; mode<=6; ++mode) {
        LoadText(("xhair_ring_motion=" + std::to_string(mode) + "\n").c_str());
        assert(g_xhairSettings.ringMotion == mode);
        ReloadSettings();
        assert(g_xhairSettings.ringMotion == mode);
    }
    LoadText("xhair_ring_motion=7\n");
    assert(g_xhairSettings.ringMotion == 1);
    LoadText("xhair_ring_motion=0\n");
    assert(g_xhairSettings.ringMotion == 0);
    LoadText("xhair_length=16\nxhair_dot=11\nxhair_style=2\n"
             "xhair_tex_mat=vgui/gfx/vgui/crosshair\nxhair_tex_full=1\n");
    assert(XhairT().length == 16 && XhairT().dot == 4);
    assert(!g_xhairSettings.textureMaterial[0] && !g_xhairSettings.textureFullscreen);

    LoadText("xhair=1\nxhair=0\nXHAIR=1\nxhair_ring=1\nxhair_ring_mode=1\nxhair_ring_alpha=999\n"
             "xhair_ring_style=4\nxhair_ring_scale=999\nxhair_ring_motion=2\n"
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


SPREAD_ART = r'''
#include <Windows.h>
#include <gdiplus.h>
#include <algorithm>
#include <cassert>
#include <cmath>
#include <set>
#include <tuple>
#include <vector>
#include "view/skeeto_spread_art.h"
#include "view/skeeto_xhair_style.h"
using namespace spread_art;

using Pixel = std::tuple<int,int,int>;
using Mask = std::set<Pixel>;
constexpr int columns = Side / Tile;
static std::vector<Pixel> tiles[columns * columns];

static void CheckAtlas(int style, COLORREF color, bool accents) {
    static unsigned char rgba[Side * Side * 4];
    assert(Bake(rgba, color, style, accents));
    for (auto& tile : tiles) tile.clear();
    bool dyed = false;
    for (int y = 0; y < Side; ++y) for (int x = 0; x < Side; ++x) {
        auto* p = rgba + 4 * (y * Side + x);
        if (!p[3]) continue;
        const int u = x % Tile, v = y % Tile;
        assert(u && v && u < Tile - 1 && v < Tile - 1); // transparent gutter for filtering
        tiles[y / Tile * columns + x / Tile].emplace_back(u, v, p[3]);
        if (p[3] == 255 && p[0] == GetRValue(color) && p[1] == GetGValue(color)
                && p[2] == GetBValue(color)) dyed = true;
    }
    assert(dyed); // the texture upload expects RGBA, not GDI+ BGRA
}

using Parts = std::multiset<std::tuple<int,float,float,bool,bool>>;
static Parts CheckLayout(const Layout& pose, int radius, bool effect = false) {
    assert(pose.count > 0 && pose.count <= _countof(pose.pieces) && pose.half > 0);
    assert(pose.count <= (effect ? 21 : 13));
    Parts parts;
    int onRim = 0;
    for (int i = 0; i < pose.count; ++i) {
        const auto& p = pose.pieces[i];
        assert(p.tile >= 0 && p.tile < _countof(tiles) && !tiles[p.tile].empty());
        const double distance = std::hypot(p.dx, p.dy);
        assert(distance <= radius + (effect ? 2.5 : 2) * pose.half);
        assert(p.alpha > 0 && p.alpha <= 255);
        if (!effect || !p.tile) assert(p.alpha == 255);
        if (p.tile && std::abs(distance - radius) <= 1.001) ++onRim;
        parts.emplace(p.tile, p.dx, p.dy, p.mirror, p.flip);
    }
    // At very small spreads, the tips leave room for the aiming dot.
    if (radius >= 48) assert(onRim >= 4);
    return parts;
}

// Compare composed silhouettes, independent of atlas indices, palette and draw order.
static Mask Silhouette(const Layout& pose) {
    Mask shape;
    for (int i = 0; i < pose.count; ++i) {
        const auto& p = pose.pieces[i];
        for (auto [u,v,alpha] : tiles[p.tile]) {
            // Pixel centers, in units of 1/Tile screen pixel.
            const int x = (2*u + 1 - Tile) * (p.mirror ? -1 : 1);
            const int y = (2*v + 1 - Tile) * (p.flip ? -1 : 1);
            shape.emplace(std::lround(p.dx * Tile) + x * pose.half,
                          std::lround(p.dy * Tile) + y * pose.half, alpha * p.alpha);
        }
    }
    return shape;
}

static void CheckSymmetry(const Mask& shape) {
    for (auto [x,y,a] : shape) assert(shape.count({-y,x,a}));
}

// At minimum spread the inner four tips still clear the center by five design units.
static std::set<std::pair<float,float>> Anchors(const Layout& pose, int radius) {
    const float rim = (std::max)(float(radius), 5.f * pose.half / 16.f);
    std::set<std::pair<float,float>> anchors;
    for (int i=0; i<pose.count; ++i) {
        const auto& p = pose.pieces[i];
        if (!p.tile) continue;
        const float distance = std::hypot(p.dx,p.dy);
        assert(distance >= rim - .001f);
        if (std::abs(distance - rim) < .001f) {
            assert(p.alpha == 255);
            anchors.emplace(p.dx,p.dy); // a glint can recolor the tile in place
        }
    }
    assert(anchors.size() == 4);
    return anchors;
}

static void CheckEffect(int style, int mode, int radius, int scale, const Mask& base) {
    const auto rest = Arrange(style,radius,1080,scale,true,mode,0.f);
    CheckLayout(rest,radius);
    assert(Silhouette(rest) == base);
    const auto anchors = Anchors(rest,radius);
    bool faded = false, changed = false;
    // Sample the short, style-dependent glint fades as well as the peaks.
    for (int frame=1; frame<16; ++frame) {
        const float phase = frame / 16.f;
        const auto pose = Arrange(style,radius,1080,scale,true,mode,phase);
        CheckLayout(pose,radius,true);
        assert(Anchors(pose,radius) == anchors);
        const auto shape = Silhouette(pose);
        CheckSymmetry(shape);
        changed |= shape != base;
        for (int i=0; i<pose.count; ++i) faded |= pose.pieces[i].alpha < 255;
    }
    assert(changed);
    if (mode >= 4) assert(faded);
}

static void CheckMotion() {
    Motion reactive{};
    const float rest = reactive.update(1,1,0,1080,1000);
    const float first = reactive.update(1,1,48,1080,1016);
    assert(reactive.update(1,1,48,1080,1016) == first); // second Paint, same instant
    float peak = first;
    for (unsigned t=1032; t<=1200; t+=16)
        peak = reactive.update(1,1,48,1080,t);
    assert(peak>first && first>rest);
    for (unsigned t=1208; t<=5000; t+=16)
        reactive.update(1,1,48,1080,t);
    assert(reactive.turn==0.f); // a wide stationary weapon also settles square
    assert(reactive.update(1,0,48,1080,5016) == 0.f);

    // Equal wall time at two frame rates, with different spreads.
    Motion fast{}, slow{};
    for (unsigned t=2000; t<=2400; t+=8) fast.update(2,2,12,1080,t);
    for (unsigned t=2000; t<=2400; t+=16) slow.update(2,2,48,1080,t);
    // Viewfinder moves 28 degrees in 400 ms, independent of the spread sample.
    assert(std::abs(fast.turn-28.f/90.f) < .0001f);
    assert(std::abs(fast.turn-slow.turn) < .0001f);
    assert(fast.update(3,2,12,1080,2416) == 0.f);
    assert(slow.update(2,2,48,1080,3000) == 0.f); // returning after a long absence
    for (unsigned t=3100; t<=4400; t+=100) slow.update(2,2,0,1080,t);
    assert(std::abs(slow.turn-8.f/90.f) < .0001f); // 98 degrees wraps at a quarter turn

    constexpr unsigned durations[] = {600,640,550,550};
    for (int mode=3; mode<=6; ++mode) {
        const unsigned duration = durations[mode-3];
        Motion event{};
        assert(event.update(1,mode,48,1080,1000) == 0.f);
        assert(event.update(1,mode,48,1080,1016) == 0.f);
        assert(event.update(1,mode,12,1080,1032) == 0.f);
        assert(event.update(1,mode,48,1080,1048) == 0.f);
        // A second widening must not restart an active burst. Holding a
        // wide spread after it has finished must not start another one.
        for (unsigned dt=10; dt<=720; dt+=10) {
            const int radius = dt<100 ? 48 : 64;
            const float phase = event.update(1,mode,radius,1080,1048+dt);
            assert(phase == (dt<duration ? float(dt)/duration : 0.f));
            assert(event.update(1,mode,radius,1080,1048+dt) == phase);
        }
        assert(event.update(1,mode,12,1080,1784) == 0.f);
        event.update(1,mode,48,1080,1800);
        assert(event.update(1,mode,48,1080,1864) > 0.f);
        assert(event.update(1,mode,60,1080,2700) == 0.f);
        assert(event.update(1,mode,60,1080,2716) == 0.f);
        assert(event.update(2,mode,100,1080,2732) == 0.f);
        assert(event.update(2,mode,100,1080,2748) == 0.f);
        const int next = mode==6 ? 3 : mode+1;
        assert(event.update(2,next,120,1080,2764) == 0.f);
        assert(event.update(2,next,120,1080,2780) == 0.f);
    }
}

int main() {
    CheckMotion();
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token = 0;
    assert(Gdiplus::GdiplusStartup(&token, &input, nullptr) == Gdiplus::Ok);
    for (int invalid : {-1, 0, kXhairRingStyleCount})
        assert(!Arrange(invalid, 12, 1080, 100, true, 1, 0.f).count);
    std::set<Mask> shapes;
    for (int style = 1; style < kXhairRingStyleCount; ++style) {
        CheckAtlas(style, RGB(245, 83, 31), false);
        CheckAtlas(style, RGB(17, 164, 239), false);
        for (int height : {480, 900, 1080, 1440, 2160, 4320}) {
            for (int radius : {0, 2, 13, 48, 512}) {
                int previous = 0;
                for (int scale : {kXhairRingScaleMin, 100, kXhairRingScaleMax}) {
                    const auto open = Arrange(style, radius, height, scale, false, 1, 0.f);
                    const auto dot = Arrange(style, radius, height, scale, true, 1, 0.f);
                    assert(open.half > previous && open.half == dot.half);
                    previous = open.half;
                    auto marked = CheckLayout(dot, radius);
                    for (const auto& part : CheckLayout(open, radius)) {
                        auto match = marked.find(part);
                        assert(match != marked.end());
                        marked.erase(match);
                    }
                    assert(marked.size() == 1);
                    const auto& [tile,x,y,mirror,flip] = *marked.begin();
                    assert(!tile && !x && !y);
                }
            }
        }
        const auto shape = Silhouette(Arrange(style, 48, 1080, 100, false, 1, 0.f));
        assert(shape != Silhouette(Arrange(style, 2, 1080, 100, false, 1, 0.f)));
        assert(shapes.insert(shape).second);
        for (int radius : {0, 48}) {
            for (float turn : {0.f, .17f, .5f, .79f, .999f}) {
                const auto pose = Arrange(style, radius, 1080, 100, false, 1, turn);
                CheckLayout(pose, radius);
                const auto rotated = Silhouette(pose);
                CheckSymmetry(rotated);
                if (radius == 48 && turn == .17f) assert(rotated != shape);
            }
        }
        const auto closed = Silhouette(Arrange(style,0,1080,70,true,0,0.f));
        const auto open = Silhouette(Arrange(style,48,1080,160,true,0,0.f));
        for (int mode=3; mode<=6; ++mode) {
            if (mode == 4) CheckAtlas(style, RGB(17,164,239), true);
            CheckEffect(style,mode,0,70,closed);
            CheckEffect(style,mode,48,160,open);
        }
    }
    Gdiplus::GdiplusShutdown(token);
}
'''


SPREAD_PAINT = r'''
#include <Windows.h>
#include <gdiplus.h>
#include <cassert>
#include <cmath>
#include "shared/skeeto_animation_clock.h"
static unsigned clockMs=1000;
#define SkeetoAnimationMs() clockMs
#include "view/skeeto_spread_sight.cpp"
#undef SkeetoAnimationMs

XhairSettings g_xhairSettings{};
bool g_optPauseSampling=false, g_freeCamFlying=false;
static bool cf=false, valid=false, suite=false, drawOk=true;
static int reads=0, uploads=0, draws=0, dots=0, epoch=1, rim=0;
static int opacity=0, painted[21];
static float scatter=2.f;
void* g_surf=&uploads;
bool CfXhairWanted(){ return cf; }
bool XhairSuiteActive(){ return suite; }
int XhairRingAlphaEngine(){ return 179; }
bool spread_sight::ReadLocalGun(Sample& s){
    ++reads; s={1.f, scatter, 90.f}; return valid;
}
void XhairGdiplusInit(){}
XhairGdiBorrow::XhairGdiBorrow():live(true){}
XhairGdiBorrow::~XhairGdiBorrow(){}
bool MenuEnsureSurf(){ return true; }
bool SurfGetScreenSize(int* w,int* h){ *w=1921; *h=1081; return true; }
int SurfUiFontEpoch(){ return epoch; }
static int creations=0;
struct Factory { int create(bool procedural){ assert(procedural); ++creations; return 55; } };
SurfRgbaTextureFactory SurfFindRgbaTextureFactory(){
    static Factory factory;
    auto method=&Factory::create;
    SurfRgbaTextureFactory f{};
    static_assert(sizeof(method)==sizeof(f.create));
    memcpy(&f.create,&method,sizeof(method)); f.surface=&factory; return f;
}
void SurfSetTextureRGBA(int id,const unsigned char*,int w,int h,int filter){
    assert(id==55 && w==512 && h==512 && filter==1); ++uploads;
}
bool SurfTryTextureSize(int,int* w,int* h){ *w=*h=Side; return true; }
void SurfColor(int r,int g,int b,int a){
    assert(r==255 && g==255 && b==255 && a>=0 && a<=179);
    opacity=a;
}
bool SurfDrawTexturedUv(int x,int y,int right,int bottom,int id,float,float,float,float){
    assert(id==55 && right>x && bottom>y);
    assert(draws < _countof(painted));
    if (g_xhairSettings.ringMotion<=2) assert(opacity==179);
    painted[draws++]=opacity;
    const double r=std::hypot((x+right)/2.-960,(y+bottom)/2.-540);
    if (r==0) { assert(opacity==179); ++dots; }
    // 1921 px, 3 degrees, 90 degree FOV, with a pixel for screen rounding.
    if (std::abs(r-(g_xhairSettings.ringMode==0 ? 64 : 25))<=2.) ++rim;
    return drawOk;
}
static void CheckEffectPaint(int mode,int expectedUploads){
    auto& s=g_xhairSettings;
    s.ringMotion=mode;
    Motion reference{};
    bool faded=false;
    for (int step=0; step<=8; ++step) {
        clockMs+=step<2 ? 16 : 100;
        scatter=step ? 7.f : 2.f;
        assert(SpreadSightPrepare() && uploads==expectedUploads);
        draws=dots=opacity=0;
        assert(SpreadSightDraw());
        const int radius=step ? 68 : 25; // 1921 px at 90 degree FOV in reduced mode
        const float phase=reference.update(s.ringStyle,mode,radius,1081,clockMs);
        const auto pose=Arrange(s.ringStyle,radius,1081,s.ringScale,true,mode,phase);
        assert(draws==pose.count && dots==1);
        for (int i=0; i<draws; ++i) {
            assert(painted[i]==std::lround(179.f*pose.pieces[i].alpha/255.f));
            faded |= painted[i]<179;
        }
    }
    if (mode>=4) assert(faded);
}
int main(){
    Gdiplus::GdiplusStartupInput input;
    ULONG_PTR token=0;
    assert(Gdiplus::GdiplusStartup(&token,&input,nullptr)==Gdiplus::Ok);
    auto& s=g_xhairSettings; s.ringStyle=1;
    for (bool* flag : {&cf,&g_optPauseSampling,&g_freeCamFlying}) {
        *flag=true; assert(!SpreadSightPrepare()); *flag=false;
    }
    assert(!reads && !SpreadSightPrepare() && reads==1 && !uploads);
    valid=true;
    for (int mode : {0,2}) {
        s.ringMode=mode;
        for (int scale : {70,160}) {
            s.ringScale=scale;
            for (int motion : {0,1,2}) {
                s.ringMotion=motion;
                assert(SpreadSightPrepare());
                draws=dots=rim=0; assert(SpreadSightDraw());
                assert(dots==1 && rim>=4 && draws<=13 && uploads==1);
            }
        }
    }
    for (bool* other : {&s.enabled,&s.textureEnabled,&suite}) {
        *other=true; dots=draws=0; assert(!SpreadSightDraw()); assert(!dots); *other=false;
    }
    s.ringStyle=2; assert(SpreadSightPrepare() && uploads==2);
    s.ringColor=2; assert(SpreadSightPrepare() && uploads==3);
    drawOk=false; draws=0; assert(!SpreadSightDraw()); assert(draws==1);
    assert(!SpreadSightPrepare() && uploads==3);
    ++epoch; drawOk=true; assert(SpreadSightPrepare() && uploads==4);
    CheckEffectPaint(3,4); // 0..3 share all rotation tiles
    for (int mode : {4,5,6}) CheckEffectPaint(mode,5);
    s.ringMotion=0; assert(SpreadSightPrepare() && uploads==6);
    s.ringMotion=2; assert(SpreadSightPrepare() && uploads==6);
    assert(creations==1);
    Gdiplus::GdiplusShutdown(token);
}
'''


class XhairStyleCatalogChecks(unittest.TestCase):
    def test_spread_surface(self):
        with tempfile.TemporaryDirectory(prefix="skeeto-spread-paint-") as temp:
            work = Path(temp)
            cpp = write_cpp(work / "paint.cpp", SPREAD_PAINT)
            exe = work / "paint.exe"
            compile_cpp([cpp, *SPREAD_SOURCES], exe, flags=CPP17,
                        includes=[CORE], libs=["gdiplus.lib"])
            check_fixture(exe, timeout=10)

    def test_spread_atlas_and_layout(self):
        with tempfile.TemporaryDirectory(prefix="skeeto-spread-art-") as temp:
            work = Path(temp)
            cpp = write_cpp(work / "spread.cpp", SPREAD_ART)
            exe = work / "spread.exe"
            compile_cpp([cpp, *SPREAD_SOURCES], exe, flags=(*CPP17, "/O2"),
                        includes=[CORE], libs=["gdiplus.lib"])
            check_fixture(exe, timeout=10)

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
