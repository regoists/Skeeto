// Exercise the registered INI fields, actual menu keys and both ammo widgets together.
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <initializer_list>
#include <string>

static bool shift;
#define GetAsyncKeyState(key) (shift && (key) == VK_SHIFT ? 0x8000 : 0)
#include "menu/pages/skeeto_ammo_menu.cpp"
#undef GetAsyncKeyState

#include "hud/shared/skeeto_hud_finish.h"
#include "hud/team/skeeto_survivor_gear.h"
#include "hud/world/skeeto_map_hud.h"
#include "hud/ammo/skeeto_weapon_capacity.h"
#include "settings/skeeto_ammo_map_hud_settings.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_weapon_readout.h"
#include "bus/skeeto_feature_gate.h"
#include "hud/team/skeeto_idle_swap_hud.h"

#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_player_info.h"
#include "clientux/system/skeeto_reload_progress.h"
#include "view/skeeto_xhair_runtime.h"
#include "hud/ammo/skeeto_overlay_frame.h"

ReloadProgress ReloadProgressSample() { assert(false); return {}; }
bool HudOverlayGetAmmoArcConfig(int*, int*, int*, int*, bool*) { assert(false); return false; }
bool HudOverlayGetReloadRingConfig(int*, int*, int*, bool*) { assert(false); return false; }
void HudOverlaySetAmmoArc(int,int,int,int,int,int,float,float,float,int,int,int,int,int,bool) { assert(false); }
void HudOverlaySetReloadRing(int,int,int,int,int,int,const ReloadProgress&,bool) { assert(false); }
int g_localUserId, g_offUpgradeBitVec=-1, g_offUpgradedAmmo=-1;
static unsigned char* upgradeWeapon;
static int inventoryReads;
static bool connectedWeapon=true;
void* EntNetworkable(int index) { assert(index==10); return connectedWeapon ? upgradeWeapon : nullptr; }
void ReadSurvivorGear(void*, int, int, SurvivorGear& gear, DWORD) {
    assert(upgradeWeapon);
    ++inventoryReads;
    gear={}; gear.wep=TW_Smg; gear.priWepIdx=10;
}
int rounds, laserX, laserY;
bool skfinish::AmmoRound(Round, int, int, int) { ++rounds; return true; }
bool skfinish::LaserSight(int x, int y, int) { laserX=x; laserY=y; return true; }

bool g_optHudResolutionScale;
static int mapFontInvalidations;
void MapHudInvalidateFont() { ++mapFontInvalidations; }
int g_menuPage, g_menuSub, choice, saves, moves, cancelledHolds;
void MenuCancelHudHold() { ++cancelledHolds; }
void MenuNavigate(int page, int, int) { g_menuPage=page; }
int MenuChoiceDigit() { return choice; }
bool MenuSelectChoice(int digit) { choice=digit; return true; }
void SaveSettings() { ++saves; }
void RequestDeferredSettingsSave(std::uint32_t) { ++moves; }
void Log(const char*, ...) {}
void EngClientCmd(const char*) {}

std::atomic_bool g_run{true};
int held=10, clip=9, capacity=30, scans, reads, previews;
void* g_engine=&held;
bool quiet, preview, loading, screen=true, render=true;
bool HudMenuPage(int page) { ++previews; return preview && g_menuPage==page; }
bool HudLayoutSubPage() { return false; }
bool HudLayoutPeer(bool, int) { return false; }
bool IdleSwapHudQuietActive() { return quiet; }
bool MenuEnsureSurf() { return render; }
bool SkeetoFeaturesOn() { return true; }
bool EngInGame() { return true; }
bool EngDrawingLoading() { return loading; }
int EngLocal() { return 1; }
void* EntGet(int slot) {
    if (slot==10) return upgradeWeapon;
    assert(slot==1); return &held;
}
bool EntReadable(void* pawn) { return pawn && (pawn==&held || pawn==upgradeWeapon); }
int ReadActiveLocalGear(void*, int, SurvivorGear& gear) {
    ++scans;
    gear={};
    gear.wep=TW_Smg; gear.priWepIdx=10; gear.side=TW_Pistol; gear.sideWepIdx=11;
    return held;
}
void ReadWeaponAmmo(void*, int index, int kind, int* rounds, int* reserve) {
    assert((index==10 && kind==TW_Smg) || (index==11 && kind==TW_Pistol));
    ++reads;
    *rounds=clip;
    if (reserve) *reserve=180;
}
int WepClipCapResolve(int, int) { return capacity; }

int width=1920, height=1080, mainPx, smallPx, failWeight, fills, outlines, magazines;
int cellCount, litCount, meters, fallbacks;
std::wstring digits;
bool SurfGetScreenSize(int* w, int* h) { *w=width; *h=height; return screen; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont& slot, int size, int weight, int flags, const char*) {
    assert(flags==(kFontFlagAntiAlias|kFontFlagDropShadow));
    assert(weight==800 || weight==650);
    (weight==800 ? mainPx : smallPx)=size;
    slot.px=size;
    return weight==failWeight ? 0 : weight;
}
int SurfTextWFont(unsigned long, const wchar_t* text) { return static_cast<int>(wcslen(text))*8; }
void SurfTextAt(unsigned long font, int, int, COLORREF, const wchar_t*) {
    assert(font==800 || (font==650 && failWeight!=650));
    ++fallbacks;
}
void SurfColor(int, int, int, int) {}
void SurfFill(int, int, int, int) { ++fills; }
void SurfOutline(int, int, int, int) { ++outlines; }
namespace skfinish {
int DigitsWidth(int, const wchar_t* text) { return static_cast<int>(wcslen(text))*8; }
bool Digits(int, int, int, COLORREF, const wchar_t* text, int) {
    digits+=text;
    return failWeight!=650;
}
void Meter(int, int, int, int, float, COLORREF, int) { ++meters; }
void Magazine(int, int, int, int, int, int cells, int lit, COLORREF) {
    ++magazines; cellCount=cells; litCount=lit;
}
}

static std::string snapshot() {
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(),out.Size()};
}

static bool load(std::initializer_list<const char*> lines) {
    SkeetoSettingsResetAll();
    AmmoMapHudSettingsLoadBegin();
    for (const char* line : lines) SkeetoSettingsLoadLine(line);
    return AmmoMapHudSettingsLoadEnd();
}

static void frame() {
    digits.clear();
    reads=scans=previews=fills=outlines=meters=magazines=fallbacks=0;
    if (g_menuPage==kMenuPageAmmoGfxHud) AmmoGfxHudPaint();
    else AmmoHudPaintHud();
}

static void migration() {
    const auto defaults=snapshot();
    for (bool modernFirst : {false, true}) {
        SkeetoSettingsResetAll();
        AmmoMapHudSettingsLoadBegin();
        const auto modern=[] {
            for (auto line : {"ammo_gfx_style=0","ammo_gfx_pos=2","ammo_gfx_scale=125"})
                SkeetoSettingsLoadLine(line);
        };
        if (modernFirst) modern();
        for (auto line : {"ammo_seg_on=1","ammo_seg_scale=80","ammo_arc_pos=1"})
            SkeetoSettingsLoadLine(line);
        if (!modernFirst) modern();
        assert(!AmmoMapHudSettingsLoadEnd());
        assert(snapshot().find("ammo_gfx_style=0\nammo_gfx_pos=2\nammo_gfx_scale=125\n")!=std::string::npos);
    }
    assert(load({"ammo_seg_on=1","ammo_seg_scale=80","ammo_arc_scale=90"}));
    assert(snapshot().find("ammo_gfx_style=1\nammo_gfx_pos=3\nammo_gfx_scale=80\n")!=std::string::npos);
    assert(load({"ammo_seg_on=1","ammo_seg_scale=80","ammo_arc_scale=90","ammo_gfx_mode=2"}));
    assert(snapshot().find("ammo_gfx_style=0\nammo_gfx_pos=3\nammo_gfx_scale=90\n")!=std::string::npos);
    assert(!load({"ammo_gfx_style=2","ammo_gfx_pos=-10","ammo_gfx_scale=250","ammo_seg_ox=9000"}));
    assert(snapshot().find("ammo_gfx_style=0\nammo_gfx_pos=0\nammo_gfx_scale=200\nammo_seg_ox=7680\n")!=std::string::npos);
    assert(!load({"ammo_gfx_style=99","ammo_gfx_pos=8","ammo_gfx_scale=-1","ammo_seg_oy=-9"}));
    assert(snapshot().find("ammo_gfx_style=0\nammo_gfx_pos=3\nammo_gfx_scale=50\n")!=std::string::npos);
    assert(!load({}) && snapshot()==defaults);
}

static void gauge() {
    g_menuPage=kMenuPageAmmoGfxHud;
    preview=true;
    frame(); assert(!scans && !fills && !magazines);
    assert(!AmmoHudMenuKey(3));
    assert(AmmoHudMenuKey(1) && !saves && AmmoHudMenuAdjust(1) && saves==1);
    frame(); assert(previews==1 && magazines==1 && cellCount==30 && litCount==9 && outlines==1);
    assert(scans==1 && reads==1 && !fills);
    capacity=100; clip=15;
    frame(); assert(cellCount==50 && litCount==8);
    AmmoSegHudNudgeScreen(3,-2); assert(moves==1);
    assert(AmmoHudMenuKey(3) && saves==2 && !g_ammoGauge.absolute);
    assert(AmmoHudMenuKey(1) && AmmoHudMenuAdjust(1) && saves==3);
    assert(AmmoHudMenuKey(3));
    for (int i=0;i<4;++i) {
        assert(AmmoHudMenuAdjust(1));
        assert(snapshot().find("ammo_gfx_pos="+std::to_string(i)+"\n")!=std::string::npos);
        frame(); assert(previews==1 && scans==1 && reads==1 && fills && !magazines);
    }
    assert(AmmoHudMenuKey(2) && AmmoHudMenuAdjust(-1));
    assert(snapshot().find("ammo_gfx_scale=90\n")!=std::string::npos);
    held=12; frame(); assert(scans==1 && !reads && fills && outlines==1);
    preview=false; frame(); assert(scans==1 && !reads && !fills);
    quiet=true; frame(); assert(!scans); quiet=false;
    loading=true; frame(); assert(!scans); loading=false;
    screen=false; frame(); assert(!scans); screen=true;
    held=11; clip=0; frame(); assert(reads==1 && fills);
    assert(AmmoHudMenuKey(1) && AmmoHudMenuAdjust(1));
    frame(); assert(!scans && !fills && !magazines);
    assert(AmmoHudMenuKey(0) && g_menuPage==kMenuPageCustomHudHub);
}

static void numbers() {
    g_menuPage=kMenuPageExtraAmmoHud;
    assert(!load({"ammohud_layout_font=12","ammohud_font=40","ammohud_scale=109"}));
    const auto inactive=snapshot();
    frame(); assert(!scans && snapshot()==inactive && g_ammoHud.layoutFont==12);
    assert(AmmoHudMenuKey(1));
    render=false; frame(); assert(!scans && g_ammoHud.layoutFont==12); render=true;
    screen=false; frame(); assert(!scans && g_ammoHud.layoutFont==12); screen=true;
    failWeight=800; frame(); assert(!scans && g_ammoHud.layoutFont==40);
    failWeight=650; held=10; clip=30; capacity=50;
    frame(); assert(mainPx==44 && smallPx==33 && meters==1 && fallbacks==2);
    failWeight=0; frame(); assert(digits==L"30/ 180" && !fallbacks && meters==1);
    assert(AmmoHudMenuKey(4));
    shift=true; assert(AmmoHudMenuAdjust(1)); shift=false;
    frame(); assert(mainPx==46 && g_ammoHud.font==42 && g_ammoHud.layoutFont==42);
    assert(AmmoHudMenuAdjust(-1)); frame(); assert(mainPx==44 && g_ammoHud.scale==105);
    assert(AmmoHudMenuKey(2)); frame(); assert(digits==L"30");
    held=11; frame(); assert(!reads && digits.empty());
    assert(AmmoHudMenuKey(3) && AmmoHudMenuKey(1));
    frame(); assert(reads==1 && digits==L"30" && meters==1);
    assert(AmmoHudMenuKey(5) && !g_ammoHud.absolute);
    assert(!load({"ammohud_font=-1","ammohud_scale=500"}));
    assert(g_ammoHud.layoutFont==10 && g_ammoHud.font==10 && g_ammoHud.scale==200);
    assert(!load({"ammohud_font=90","ammohud_layout_font=0"}));
    assert(g_ammoHud.font==72 && g_ammoHud.layoutFont==10);
    SkeetoSettingsResetAll();
    assert(g_ammoHud.layoutFont==36 && g_ammoHud.font==36 && !g_ammoHud.enabled);
}

static void upgrades() {
    g_menuPage=kMenuPageUpgradeAmmoHud;
    assert(!load({"upgradeammo_hud_scale=98","upgradeammo_hud_align=99"}));
    assert(!g_upgradeAmmoHud.Wanted() && g_upgradeAmmoHud.align==5 && g_upgradeAmmoHud.scale==100);
    UpgradeAmmoHudPaint();
    assert(!rounds && !g_upgradeAmmoHud.absolute);
    preview=true;
    screen=false;
    UpgradeAmmoHudPaint();
    assert(!rounds && !g_upgradeAmmoHud.absolute);
    screen=true;
    const int initialMoves=moves;
    UpgradeAmmoHudPaint();
    assert(rounds==2 && laserX==758 && laserY==576);
    assert(g_upgradeAmmoHud.absolute && g_upgradeAmmoHud.x==laserX && g_upgradeAmmoHud.y==laserY);
    assert(moves==initialMoves);
    const auto pinned=snapshot();
    width=240; height=180;
    UpgradeAmmoHudPaint();
    assert(laserX==94 && laserY==152 && snapshot()==pinned);
    width=1920; height=1080;
    assert(AmmoHudMenuKey(1) && AmmoHudMenuKey(2) && AmmoHudMenuKey(3));
    assert(g_upgradeAmmoHud.Wanted() && g_upgradeAmmoHud.laser);
    UpgradeAmmoHudNudgeScreen(5,-6);
    assert(moves==initialMoves+1);
    rounds=0;
    UpgradeAmmoHudPaint();
    assert(!rounds && laserX==763 && laserY==570);
    assert(AmmoHudMenuKey(4) && !g_upgradeAmmoHud.Wanted());
    assert(AmmoHudMenuKey(5) && AmmoHudMenuAdjust(1) && g_upgradeAmmoHud.scale==105);
    assert(AmmoHudMenuKey(6) && !g_upgradeAmmoHud.absolute && g_upgradeAmmoHud.align==4);
    assert(!g_upgradeAmmoHud.x && !g_upgradeAmmoHud.y && !g_upgradeAmmoHud.Any());
    preview=false;
}

static void upgradeReadBoundaries() {
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    const int end=static_cast<int>(info.dwPageSize);
    upgradeWeapon=static_cast<unsigned char*>(VirtualAlloc(nullptr, 2*end, MEM_RESERVE|MEM_COMMIT, PAGE_READWRITE));
    DWORD old=0;
    assert(upgradeWeapon && VirtualProtect(upgradeWeapon+end, end, PAGE_NOACCESS, &old));
    assert(!load({"upgradeammo_hud=1"}));
    auto paint=[] {
        rounds=inventoryReads=0; laserX=-1;
        digits.clear();
        skmem::ResetCounters();
        UpgradeAmmoHudPaint();
        assert(!skmem::g_queries.load());
    };
    g_offUpgradedAmmo=32;
    upgradeWeapon[32]=255;
    for (int bytes : {1,2,3,4}) {
        g_offUpgradeBitVec=end-bytes;
        upgradeWeapon[g_offUpgradeBitVec]=7;
        paint();
        assert(inventoryReads==1);
        if (bytes<4) {
            assert(skmem::g_faults.load()==1 && !rounds && laserX<0 && digits.empty());
        } else {
            assert(!skmem::g_faults.load() && rounds==2 && laserX>=0 && digits==L"255255");
        }
    }
    g_offUpgradeBitVec=16;
    upgradeWeapon[16]=1;
    g_offUpgradedAmmo=end-1;
    upgradeWeapon[end-1]=241;
    paint();
    assert(!skmem::g_faults.load() && rounds==1 && digits==L"241");
    ++g_offUpgradedAmmo;
    paint();
    assert(skmem::g_faults.load()==1 && rounds==1 && digits.empty());
    upgradeWeapon[16]=4;
    paint();
    assert(!skmem::g_faults.load() && !rounds && laserX>=0 && digits.empty());
    connectedWeapon=false;
    paint();
    assert(!skmem::g_faults.load() && !rounds && laserX<0);
    for (int invalid : {-1,0x4001}) {
        g_offUpgradeBitVec=invalid;
        paint();
        assert(!inventoryReads && !rounds && laserX<0);
    }
    assert(VirtualFree(upgradeWeapon, 0, MEM_RELEASE));
    upgradeWeapon=nullptr;
}

int main() {
    assert(!load({"maphud=1", "maphud_abs=1", "maphud_offset_y=1400", "maphud_font=30",
                  "ammohud_scale=87", "maphud_scale=103", "maphud_layout_font=26"}));
    assert(g_mapHud.enabled && g_mapHud.absolute && g_mapHud.y==1400);
    assert(g_mapHud.font==30 && g_mapHud.layoutFont==26 && g_mapHud.scale==105);
    assert(snapshot().find("maphud_font=30\nammohud_scale=85\nmaphud_scale=105\nmaphud_layout_font=26\n")!=std::string::npos);
    MapHudApplyEdit(MapHudEdit::AdjustFont, 1);
    MapHudApplyEdit(MapHudEdit::AdjustScale, -1);
    MapHudApplyEdit(MapHudEdit::ResetPosition, 0);
    assert(!g_mapHud.absolute && g_mapHud.align==4 && !g_mapHud.x && g_mapHud.y==8);
    assert(g_mapHud.font==32 && g_mapHud.layoutFont==26 && g_mapHud.scale==100 && mapFontInvalidations==1);
    assert(!load({"maphud_font=999", "maphud_layout_font=bad", "maphud_scale=-5", "maphud_align=42"}));
    assert(!g_mapHud.enabled && g_mapHud.font==72 && g_mapHud.layoutFont==72 && g_mapHud.scale==50 && g_mapHud.align==5);
    assert(!load({}));
    assert(g_mapHud.font==22 && g_mapHud.layoutFont==22 && g_mapHud.scale==100 && g_mapHud.align==4);
    migration();
    // Each page resets its position once. Other edits keep the active hold.
    gauge();
    assert(cancelledHolds==1);
    numbers();
    assert(cancelledHolds==2);
    upgrades();
    assert(cancelledHolds==3);
    upgradeReadBoundaries();
}
