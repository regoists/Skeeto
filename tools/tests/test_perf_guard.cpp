// Production Paint pumps, settings reset and menu actions, with no live engine.
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cstring>
#include <thread>
#include <string>
#include "clientux/system/skeeto_bot_names.h"
#include "clientux/system/skeeto_no_corpse.h"
#include "menu/pages/skeeto_client_convenience_menu.h"
#include "settings/skeeto_client_visual_settings.h"
#include "menu/pages/skeeto_client_perf_menu.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "shared/ui_ids/client.generated.h"
#include "shared/ui_ids/scan.generated.h"
#include "shared/skeeto_client_perf_types.h"
#include "shared/skeeto_fcvar_bits.h"
#include "platform/skeeto_cache_offload.h"
#include "clientux/system/skeeto_force_cvars.h"
#include "settings/skeeto_perf_guard_settings.h"
#include "hud/satellite/skeeto_memory_hud.h"
#include "settings/skeeto_settings_registry.h"
#include "settings/skeeto_settings_save_schedule.h"

static DWORD now=1000;
DWORD TestTick() { return now; }
static std::atomic_bool g_run{true}, g_ready{true}, g_paintGameUiVisible{};
static std::atomic_bool g_memoryClearDcManual{}, g_memoryClearDcPending{};
static bool g_optLocalAllow0Lerp, g_hudPostMissionQuiet;
static std::string actions;
// Other fields and commands in the client visual settings module.
int g_clientFlashlightBrightnessQ;
bool g_optClientInfectedHp, g_optClientInfectedHpCompact, g_optClientDmgNum, g_optClientBotNames;
const BotNameDef kBotNameDefs[] = {{"a"},{"b"},{"c"},{"d"},{"e"},{"f"},{"g"},{"h"}};
void BotNameResetSettings() {}
void BotNameLoadUtf8Value(int, const char*) {}
void BotNameToUtf8(int, char* out, int) { *out = 0; }
void ClientDmgNumOnSizeChanged() { assert(false); }
void SpotlightVisionDestroy() { assert(false); }
void ClientUxApplyNoCorpseCvars(bool) { assert(false); }
void ClientUxApplyDirectorHud(bool) { assert(false); }
int g_menuPage, g_menuSub;
bool g_optHudResolutionScale = false;
bool SurfGetScreenSize(int*, int*) { assert(false); return false; }
static bool host=true, enabled=true, ingame=true, loading, g_engine=true, hidden;
static void* g_cvar=&g_run;
static int finds, writes, detects, vars, clears, unlocks, logs, reports, starts, pumps, queries;
static int saved, deferred, plays, choice, redraws;
static bool timed, nestedReport;
static const auto paint=std::this_thread::get_id();
bool ListenDetectHost() { ++detects; return host; }
static bool SkeetoFeaturesOn() { return enabled; }
static bool EngInGame() { ++queries; return ingame; }
static bool EngDrawingLoading() { ++queries; return loading; }
static bool HudCustomHidden() { return hidden; }
static void* CvarFind(const char*) { ++finds; return &vars; }
static bool CvarReadPair(void*,int* n,float* f) { *n=9; *f=9.f; return true; }
static void ClientUxForceWriteInt(const char*, int n) { ++writes; vars=n; }
static void ClientUxForceWriteFloat(const char*, float f) { ++writes; vars=int(f); }
void ClientUxApplyForceCvars(bool force) {
    assert(force);
    actions += g_optClientNoModelDecals ? "enable " : "disable ";
}
void CacheOffloadHudInvalidateFont() { ++redraws; }
static bool UnlockConCommand(const char* cmd,int clear,int flags) {
    assert(!strcmp(cmd,"r_cleardecals") && clear==0 && flags==kFCvarClientCmdCanExecute);
    ++unlocks;
    return true;
}
static void EngClientCmdUnrestricted(const char* cmd) {
    assert(!strcmp(cmd,"r_cleardecals") && unlocks==clears+1);
    ++clears;
}
void Log(const char* msg,...) {
    if (strstr(msg,"menu: forceCvar")) actions += "log ";
    if (!strcmp(msg,"crashguard: r_cleardecals interval=%ds")) ++logs;
}
void SaveSettings() { ++saved; actions += "save "; }
void RequestDeferredSettingsSave(std::uint32_t when) { assert(when==now+400u); ++deferred; }
void EngClientCmd(const char* cmd) {
    assert(!strcmp(cmd,"play buttons/button14") || !strcmp(cmd,"play buttons/button10") || !strcmp(cmd,"play buttons/button11"));
    ++plays;
    if (!strcmp(cmd,"play buttons/button14")) actions += "accept ";
}
int MenuChoiceDigit() { return choice; }
bool MenuSelectChoice(int digit) { choice=digit; return true; }
void MenuNavigate(int page, int sub, int, int) { g_menuPage=page; g_menuSub=sub; }
struct MenuChrome {};
static int normal, locked, hints;
int MenuHintGap() { return 5; }
int MenuDesignLineH() { return 20; }
int SurfWrapDesign(int y, COLORREF, const wchar_t*, int gap) { ++hints; return y + gap + 20; }
void MenuPagePaint::Line(int y, MenuRowStyle row, const wchar_t*, COLORREF) const {
    if (y==10) return;
    if (row.kind==MenuRowStyle::Toggle) ++normal;
    else { assert(row.ink==cMuted); ++locked; }
}
void MenuPagePaint::Rule() const {}
void MenuPagePaint::Footer() {}
namespace skeeto_cache {
void StartWorker(bool on,const wchar_t*) { assert(on); ++starts; }
void SetTimingEnabled(bool on) { timed=on; }
void Pump(bool playing,bool busy) { assert(playing==ingame && busy==loading); ++pumps; }
Snapshot ReadSnapshot() { return {}; }
void RequestReclaim() { assert(false); }
}
void SkCmd_CacheStatus(int*);
static void CacheOffloadReport() {
    assert(std::this_thread::get_id()==paint);
    ++reports;
    if (nestedReport) SkCmd_CacheStatus(nullptr);
}

#include "perf_guard.inc"

template<class Item, size_t N, class Action>
static int Digit(const Item (&rows)[N], Action action) {
    for (size_t i=0; i<N; ++i)
        if (rows[i].action==action) return int(i+1);
    assert(false);
    return 0;
}

static void Presets() {
    const int sound=Digit(kClientPerfMenuItems, kClientPerfSound);
    const int listen=Digit(kClientPerfMenuItems, kClientPerfListenNet);
    SkeetoSettingsResetAll();
    assert(redraws==1 && !finds && !writes && !detects);
    ClientPerfPump();
    assert(!finds && !writes && detects==1);
    now+=499; ClientPerfPump(); assert(detects==1);
    g_menuPage=kMenuPageClientPerf;
    host=false;
    assert(ClientPerfMenuKey(listen) && !g_optClientPerf[kClientPerfListenNet] && saved==0 && plays==1 && !writes);
    host=true;
    assert(ClientPerfMenuKey(sound) && g_optClientPerf[kClientPerfSound] && saved==1 && plays==2);
    assert(finds==4 && writes==4 && detects==3);
    now+=499; ClientPerfPump(); assert(writes==4);
    ++now; ClientPerfPump(); assert(writes==8);
    g_cvar=nullptr; ApplyMap(); assert(writes==8);
    g_cvar=&g_run; ClientPerfPump(); assert(writes==12); // Invalidation survived a blocked pump.
    assert(ClientPerfMenuKey(sound) && writes==16 && vars==9 && saved==2);
    finds=writes=0; ApplyMap(); assert(!finds && !writes);
    assert(ClientPerfMenuKey(listen) && writes==4);
    host=false; ApplyMap(); assert(writes==8 && vars==9);
    host=true; g_optLocalAllow0Lerp=true; ApplyMap(); assert(writes==11);
    g_run=false; ApplyMap(); assert(writes==11);
    g_run=true; ClientPerfPump(); assert(writes==14);
    enabled=false; ApplyMap(); assert(writes==17 && vars==9);
    enabled=true;
    SkeetoSettingsResetAll();
    ClientPerfPump();
    assert(writes==17 && !g_optClientPerf[kClientPerfListenNet]);
    assert(ClientPerfMenuKey(sound)); SkeetoSettingsResetAll(); ClientPerfPump();
    assert(writes==25 && vars==9); // One restoration after a settings reset.
    MenuChrome chrome;
    MenuPagePaint page{chrome,false,0,1,2,3};
    host=false; ClientPerfMenuPaint(page);
    assert(normal==4 && locked==1 && hints==6);
    host=true; ClientPerfMenuPaint(page);
    assert(normal==9 && locked==1 && hints==12);
    const int before=saved;
    assert(ClientPerfMenuKey(0) && g_menuPage==kMenuPageSkeetoScript && g_menuSub==2 && saved==before);
    g_menuSub=0;
}

static void Limits() {
    const int cache=Digit(kCrashGuardMenuItems, CrashGuardMenuAction::CycleCacheLimit);
    const int index=Digit(kCrashGuardMenuItems, CrashGuardMenuAction::CycleIndexBuffer);
    g_menuPage=kMenuPageCrashGuard;
    saved=plays=deferred=0;
    assert(CrashGuardHubMenuKey(cache));
    for (int mb : {512,1024,2048,0})
        assert(CrashGuardHubMenuAdjust(1) && g_crashGuard.cacheMb==mb);
    assert(CrashGuardHubMenuKey(index));
    for (int count : {131072,65535,32768,0})
        assert(CrashGuardHubMenuAdjust(-1) && g_crashGuard.indexCount==count);
    assert(!saved && plays==8 && deferred==8);
    deferred=0;
    SkeetoSettingsLoadLine("crashguard_datacache_mb=2048");
    SkeetoSettingsLoadLine("crashguard_index_buffer_size=65535");
    SkeetoSettingsLoadLine("crashguard_clear_decals_interval=120");
    assert(g_crashGuard.cacheMb==2048 && g_crashGuard.indexCount==65535 && g_crashGuard.clearDecalsInterval==120);
    SkeetoSettingsLoadLine("crashguard_datacache_mb=-1");
    SkeetoSettingsLoadLine("crashguard_index_buffer_size=99999");
    SkeetoSettingsLoadLine("crashguard_clear_decals_interval=15");
    assert(!g_crashGuard.cacheMb && !g_crashGuard.indexCount && g_crashGuard.clearDecalsInterval==60);
}

static void Decals() {
    const int toggle=Digit(kClearDecalsMenuItems, ClearDecalsMenuAction::ToggleEnabled);
    const int interval=Digit(kClearDecalsMenuItems, ClearDecalsMenuAction::CycleInterval);
    g_menuPage=kMenuPageClearDecals;
    saved=plays=queries=0;
    CrashGuardClearDecalsPump();
    assert(!queries && !clears);
    assert(CrashGuardHubMenuKey(toggle) && saved==1 && plays==1 && !clears);
    for (int gate=0;gate<5;++gate) {
        g_run=gate!=0; enabled=gate!=1; g_engine=gate!=2; ingame=gate!=3; loading=gate==4;
        CrashGuardClearDecalsPump();
        assert(!clears && !logs);
    }
    loading=false; CrashGuardClearDecalsPump();
    assert(clears==1 && logs==1 && unlocks==1);
    now+=59999; CrashGuardClearDecalsPump(); assert(clears==1);
    ++now; CrashGuardClearDecalsPump(); assert(clears==2 && logs==1);
    assert(CrashGuardHubMenuKey(interval) && choice==interval && saved==1);
    assert(CrashGuardHubMenuAdjust(-1) && g_crashGuard.clearDecalsInterval==30 && saved==2);
    now+=30000; CrashGuardClearDecalsPump(); assert(clears==3 && logs==2);
    assert(CrashGuardHubMenuKey(toggle) && CrashGuardHubMenuKey(toggle));
    CrashGuardClearDecalsPump(); assert(clears==4 && logs==2);
    assert(CrashGuardHubMenuKey(toggle) && CrashGuardHubMenuKey(toggle) && CrashGuardHubMenuKey(toggle));
    CrashGuardClearDecalsPump(); assert(clears==4);
    SkeetoSettingsResetAll();
    assert(!g_crashGuard.autoClearDecals && g_crashGuard.clearDecalsInterval==60);
    SkeetoSettingsLoadLine("crashguard_auto_clear_decals=1");
    now=0xffffff00u; CrashGuardClearDecalsPump(); assert(clears==5 && logs==3);
    now+=59999; CrashGuardClearDecalsPump(); assert(clears==5);
    ++now; CrashGuardClearDecalsPump(); assert(clears==6 && logs==3);
}

static void Datacache() {
    const int autoClear=Digit(kCrashGuardMenuItems, CrashGuardMenuAction::ToggleAutoClearDatacache);
    const int manual=Digit(kCrashGuardMenuItems, CrashGuardMenuAction::ClearDatacacheNow);
    g_menuPage=kMenuPageCrashGuard;
    saved=plays=0;
    assert(CrashGuardHubMenuKey(autoClear) && g_optClientAutoClearDatacache);
    assert(CrashGuardHubMenuKey(manual) && g_memoryClearDcManual && saved==1 && plays==2);
    g_memoryClearDcPending=true;
    assert(CrashGuardHubMenuKey(autoClear) && !g_optClientAutoClearDatacache);
    assert(!g_memoryClearDcPending && g_memoryClearDcManual && saved==2 && plays==3);
    assert(CrashGuardHubMenuKey(autoClear));
    assert(g_optClientAutoClearDatacache && !g_memoryClearDcPending && g_memoryClearDcManual);
}

static void ModelDecals() {
    const int guard=Digit(kCrashGuardMenuItems, CrashGuardMenuAction::ToggleNoModelDecals);
    const int pin=Digit(kForceCvarMenuItems, ForceCvarMenuAction::ToggleNoModelDecals);
    actions.clear();
    SkeetoSettingsResetAll();
    assert(!g_optClientNoModelDecals);
    g_menuPage=kMenuPageCrashGuard;
    assert(CrashGuardHubMenuKey(guard) && g_optClientNoModelDecals);
    g_menuPage=kMenuPageForceCvar;
    assert(ForceCvarMenuKey(pin) && !g_optClientNoModelDecals);
    assert(actions=="enable save accept disable save log accept ");
    actions.clear();
    SkeetoSettingsLoadLine("client_no_model_decals=1");
    assert(g_optClientNoModelDecals && actions.empty());
    g_menuPage=kMenuPageCrashGuard;
    assert(CrashGuardHubMenuKey(guard) && !g_optClientNoModelDecals && actions=="disable save accept ");
}

static void Reports() {
    const int report=Digit(kCacheOffloadMenuItems, CacheOffloadMenuAction::Report);
    const int toggle=Digit(kCacheOffloadMenuItems, CacheOffloadMenuAction::Toggle);
    g_menuPage=kMenuPageCacheOffload;
    SkeetoSettingsResetAll();
    CacheOffloadBootstrap(L"test");
    assert(!starts);
    saved=plays=queries=redraws=0;
    CacheOffloadGamePump(); assert(!queries && !reports && !pumps);
    g_ready=false;
    std::thread command([] { for (int i=0;i<8;++i) SkCmd_CacheStatus(nullptr); });
    command.join();
    assert(CrashGuardHubMenuKey(report) && !reports && !saved && !deferred && plays==1);
    CacheOffloadGamePump(); assert(!reports && !queries);
    g_ready=true; g_run=false; CacheOffloadGamePump(); assert(!reports && !queries);
    g_run=true; nestedReport=true; CacheOffloadGamePump();
    assert(reports==1 && !queries && !pumps); // Explicit reports work without a launched worker.
    nestedReport=false; CacheOffloadGamePump(); CacheOffloadGamePump(); assert(reports==2);
    assert(CrashGuardHubMenuKey(toggle) && g_cacheOffload.enabled && deferred==1 && redraws==1 && !saved);
    CacheOffloadGamePump(); assert(!queries && !pumps);
    CacheOffloadBootstrap(L"test");
    assert(CrashGuardHubMenuKey(Digit(kCacheOffloadMenuItems, CacheOffloadMenuAction::ToggleHud)));
    CacheOffloadGamePump();
    assert(starts==1 && pumps==1 && timed);
    g_paintGameUiVisible=true; CacheOffloadGamePump(); assert(!timed && pumps==2);
    assert(CrashGuardHubMenuKey(toggle) && !g_cacheOffload.enabled && deferred==3 && !saved);
    g_paintGameUiVisible=false; CacheOffloadGamePump(); assert(!timed && pumps==3);
}

int main() {
    Presets();
    Limits();
    Decals();
    Datacache();
    Reports();
    ModelDecals();
}
