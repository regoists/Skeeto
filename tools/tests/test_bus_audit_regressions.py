"""Background handoff, server hooks, settings safety and Paint sampling regressions."""
import _fixture_paths
from pathlib import Path
import tempfile

from skeeto_core_paths import CLIENT_RUNTIME, locate
from test_support.harness import CPP17, CORE, block, check_fixture, compile_cpp, write_cpp


BACKGROUND = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
static std::atomic_bool g_backgroundCoreInitialized{false}, g_backgroundShutdownPending{false};
static bool g_backgroundScanAttempted=false, g_optBackgroundEngine=true, alive=false, enabled=false;
static int inits=0, shutdowns=0, staleCalls=0;
static bool tearingDown=false;
static void (*duringShutdown)()=nullptr;
static char g_gameL4d2Dir[8]{};
static void Log(const char*, ...) {}
static void SkeetoSafeMusicLifecyclePump() {}
static void SkeetoLastMusicLifecyclePump() {}
static void Touch() { if (tearingDown || !alive) ++staleCalls; }
static void SkeetoBackgroundInitialize(const char*, void (*)(const char*, ...)) { if (!alive) { alive=true; ++inits; } }
static void SkeetoBackgroundShutdown() {
    tearingDown=true;
    if (duringShutdown) { auto run=duringShutdown; duringShutdown=nullptr; run(); }
    tearingDown=false; alive=false; enabled=false; ++shutdowns;
}
static void SkeetoBackgroundSetMenuActive(bool) { Touch(); }
static void SkeetoBackgroundSetEnabled(bool on) { Touch(); enabled=on; }
static void SkeetoBackgroundSignalStop() { Touch(); }
static void SkeetoBackgroundPreloadLoose() { Touch(); }
static void BackgroundUseAssets();
static void BackgroundSyncVolumeFromConVar() {}
static void BackgroundRestoreOriginal() {}
PRODUCTION
static void BackgroundUseAssets() { if (BackgroundEnsureInitialized()) SkeetoBackgroundSetEnabled(true); }
static void Toggle(bool on) { g_optBackgroundEngine=on; BackgroundApplyConfig(); }
static void Off() { Toggle(false); BackgroundLifecyclePump(); }
int main() {
    Toggle(true); assert(alive && enabled);
    // Fast off -> on while the blocking shutdown is still running.
    duringShutdown=[] { Toggle(true); };
    Toggle(false); Toggle(true); BackgroundLifecyclePump();
    assert(shutdowns==1 && inits==2 && alive && enabled && g_backgroundCoreInitialized && !g_backgroundShutdownPending);
    Off(); assert(!alive && !g_backgroundCoreInitialized && !g_backgroundShutdownPending);
    Toggle(true);
    // on, then a newer off, both during shutdown: the off wins.
    duringShutdown=[] { Toggle(true); Toggle(false); };
    Off();
    assert(!alive && !enabled && !g_backgroundCoreInitialized && !g_backgroundShutdownPending);
    assert(!staleCalls);
}
'''

SERVER_HOOKS = r'''
#include <Windows.h>
#include <atomic>
#include <cassert>
static HMODULE module=(HMODULE)1;
static HMODULE TestModule(const char*) { return module; }
#define GetModuleHandleA TestModule
static std::atomic_bool g_run{true};
static void* table[8]; static void** object=table;
static void* GetIface(const char*, const char*) { return &object; }
static bool IfaceAlive(void*) { return true; }
static void Log(const char*, ...) {}
using ServerLevelInitFn=void(*)(); using ServerLevelShutdownFn=void(*)();
static ServerLevelInitFn g_origServerLevelInit; static ServerLevelShutdownFn g_origServerLevelShutdown;
static void* g_hookServerLevelInit; static void* g_hookServerLevelShutdown; static bool g_serverLevelHookLogged;
static void Hooked_ServerLevelInit() {} static void Hooked_ServerLevelShutdown() {}
PRODUCTION
static char trueInit, trueShutdown, foreignInit, foreignShutdown, newInit, newShutdown;
static void* table2[8];
int main() {
    table[2]=&trueInit; table[6]=&trueShutdown;
    EnsureServerGameHooks();
    void* ours2=table[2]; void* ours6=table[6];
    assert(ours2!=&trueInit && (void*)g_origServerLevelInit==&trueInit && (void*)g_origServerLevelShutdown==&trueShutdown);
    // A third party chains over us: leave it alone, never adopt it as our original.
    table[2]=&foreignInit; table[6]=&foreignShutdown;
    EnsureServerGameHooks(); EnsureServerGameHooks();
    assert(table[2]==&foreignInit && table[6]==&foreignShutdown);
    assert((void*)g_origServerLevelInit==&trueInit && (void*)g_origServerLevelShutdown==&trueShutdown);
    // Restored to the true original: install again.
    table[2]=&trueInit; table[6]=&trueShutdown;
    EnsureServerGameHooks();
    assert(table[2]==ours2 && table[6]==ours6 && (void*)g_origServerLevelInit==&trueInit);
    // New module, same vtable address, our hook still present: keep the original.
    module=(HMODULE)2; EnsureServerGameHooks();
    assert(table[2]==ours2 && (void*)g_origServerLevelInit==&trueInit);
    // New vtable: install and capture its original.
    table2[2]=&newInit; table2[6]=&newShutdown; object=table2;
    EnsureServerGameHooks();
    assert(table2[2]==ours2 && table2[6]==ours6);
    assert((void*)g_origServerLevelInit==&newInit && (void*)g_origServerLevelShutdown==&newShutdown);
}
'''

SETTINGS = r'''
#include <Windows.h>
#include <cassert>
#include <cstring>
#include <io.h>
#include <string>
#include "settings/skeeto_settings_file_read.h"
#include "settings/skeeto_settings_snapshot.h"
#include "settings/skeeto_settings_file_save.h"

void Log(const char*, ...) {}
static int defaultSaves=0, loaded=0;
static struct { int requests = 0; void QueueDefault() { ++requests; } } g_menuBinding;
static struct { bool enabled, score; } g_chapStatsSettings;
static void ChapStatsScoreLoad() {}
static void SkeetoGameRoot(char* out, size_t n) { strcpy_s(out, n, "."); }
static void SettingsFilePath(char* out, size_t n) { strcpy_s(out, n, "skeeto_setting.ini"); }
static void SaveStartupSettings(const char*) { ++defaultSaves; }
static void LoadHead() {
LOAD_HEAD
    ++loaded;
}
static void Write(const char* path, const std::string& text) {
    FILE* f = fopen(path, "wb");
    assert(f && fwrite(text.data(), 1, text.size(), f) == text.size() && fclose(f) == 0);
}
static std::string Read(const char* path) {
    FILE* f = fopen(path, "rb"); assert(f);
    std::string text; int c;
    while ((c = fgetc(f)) != EOF) text += static_cast<char>(c);
    fclose(f); return text;
}
static HANDLE Lock(const char* path) {
    HANDLE h = CreateFileA(path, GENERIC_READ, 0, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(h != INVALID_HANDLE_VALUE); return h;
}
int main() {
    const char* path = "skeeto_setting.ini";
    // Comment lines longer than the read buffer and notes beyond 4 KB survive whole.
    std::string notes = "# " + std::string(189, 'x') + "injected=1\r\n";
    notes += "  ; " + std::string(9000, 'y') + "\r\n";
    for (int i = 0; i < 200; ++i) notes += "// note " + std::to_string(i) + " " + std::string(30, 'z') + "\r\n";
    Write(path, "\xEF\xBB\xBF" + notes + "removed=1\r\n" + std::string(400, 'k') + "=1\r\n# last");
    notes += "# last\r\n";
    for (int round = 0; round < 2; ++round) {
        SkeetoSettingsSnapshot snapshot;
        snapshot.Print("key=1\n");
        assert(CommitSettingsSnapshot(path, snapshot) == SettingsCommitResult::Saved);
        assert(Read(path) == notes + "key=1\r\n");
    }
    // The loader never treats the tail of a long comment as a setting.
    {
        SettingsFileRead reader;
        assert(reader.Open(path) && !reader.Unreadable());
        const char* line = reader.Next();
        assert(line && !strcmp(line, "key=1\n") && !reader.Next());
        assert(!reader.ReadFailed());
    }
    // A last line without a newline is a clean end of file.
    Write(path, "key=1");
    {
        SettingsFileRead reader;
        assert(reader.Open(path) && reader.Next() && !reader.Next() && !reader.ReadFailed());
    }
    LoadHead();
    assert(loaded == 1 && !defaultSaves && !g_menuBinding.requests);
    DeleteFileA(path);
    const char* legacy = "hstm_killfeed_settings.ini";
    Write(legacy, "menu_default_bind=0\n");
    LoadHead();
    assert(loaded == 2 && !defaultSaves && !g_menuBinding.requests);
    DeleteFileA(legacy);
    // Only the absence of both files can queue the default binding.
    LoadHead();
    assert(defaultSaves == 1 && g_menuBinding.requests == 1 && !SettingsSavesBlocked() && loaded == 2);
    // An unreadable legacy file must not be replaced by defaults either.
    for (const char* locked : {"hstm_killfeed_settings.ini", "skeeto_setting.ini"}) {
        Write(locked, "key=1\n");
        HANDLE h = Lock(locked);
        LoadHead();
        assert(defaultSaves == 1 && g_menuBinding.requests == 1 && SettingsSavesBlocked() && loaded == 2);
        CloseHandle(h);
        // Readable again: the session latch still protects the user's file.
        SettingsFileSave later(path);
        assert(!later.Stream() && Read(locked) == "key=1\n");
        DeleteFileA(locked);
    }
}
'''

PARTIAL = r'''
#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <io.h>
#include <string>
#include "settings/skeeto_settings_file_read.h"
#include "settings/skeeto_settings_file_save.h"

void Log(const char*, ...) {}
static struct { int requests = 0; void QueueDefault() { ++requests; } } g_menuBinding;
static struct { bool enabled, score; } g_chapStatsSettings;
static void ChapStatsScoreLoad() {}
static void SkeetoGameRoot(char* out, size_t n) { strcpy_s(out, n, "."); }
static void SettingsFilePath(char* out, size_t n) { strcpy_s(out, n, "skeeto_setting.ini"); }
static int saves = 0;
static void SaveStartupSettings(const char*) { ++saves; }
static bool ElimHudSettingsNeedsSaveRewrite() { return true; }
static bool fault = false;
static int FaultFgetc(FILE* f) {
    if (!fault) return fgetc(f);
    _set_abort_behavior(0, _WRITE_ABORT_MSG);
    _set_invalid_parameter_handler([](const wchar_t*, const wchar_t*, const wchar_t*, unsigned, uintptr_t) {});
    _close(_fileno(f));
    return fgetc(f);
}
#define fgetc FaultFgetc
#include "settings/skeeto_settings_file_read.cpp"
#undef fgetc

static void LoadHead() {
LOAD_HEAD
}
static void FinishFailedRead(SettingsFileRead& settings, const char* path, bool migratedLegacySettings) {
    (void)migratedLegacySettings;
LOAD_PARTIAL
}

static void Write(const char* path, const std::string& text) {
    FILE* f = fopen(path, "wb");
    assert(f && fwrite(text.data(), 1, text.size(), f) == text.size() && fclose(f) == 0);
}
static std::string Read(const char* path) {
    FILE* f = fopen(path, "rb"); assert(f);
    std::string text; int c;
    while ((c = fgetc(f)) != EOF) text += static_cast<char>(c);
    fclose(f); return text;
}

static void FailAfterFirstKey(const char* name, const std::string& body) {
    Write(name, body);
    fault = false;
    SettingsFileRead settings;
    assert(settings.Open(name));
    assert(settings.Next() && !settings.ReadFailed());
    fault = true;
    while (settings.Next()) {}
    assert(settings.ReadFailed());
    const bool migratedLegacySettings = strcmp(name, "skeeto_setting.ini") != 0;
    FinishFailedRead(settings, name, migratedLegacySettings);
    assert(SettingsSavesBlocked());
    // Filesystem recovers; this session still must not rewrite.
    fault = false;
    SettingsFileSave later("skeeto_setting.ini");
    assert(!later.Stream());
    assert(Read(name) == body);
    if (migratedLegacySettings)
        assert(GetFileAttributesA("skeeto_setting.ini") == INVALID_FILE_ATTRIBUTES);
    DeleteFileA(name);
}

int main() {
    std::string body = "clock=1\n";
    while (body.size() < 20000) body += "pad=" + std::to_string(body.size()) + "\n";
    body += "clock_scale=125\n";
    FailAfterFirstKey("skeeto_setting.ini", body);
    // A fresh process would clear the latch; this fixture exits after one case
    // group only if the latch is process-wide. Legacy runs in the same process
    // after the primary case, which already blocked saves. Check the legacy
    // bytes and the absent primary before any save.
    FailAfterFirstKey("hstm_killfeed_settings.ini", body);
}
'''

RENDER_PROBE = r'''
#include <Windows.h>
#include <cassert>
static DWORD tick;
static LONGLONG timeUs;
static int reads;
static BOOL Counter(LARGE_INTEGER* p) { p->QuadPart=timeUs; ++reads; return TRUE; }
#define GetTickCount() tick
#define QueryPerformanceCounter Counter
#include "clientux/system/skeeto_render_probe.h"
using namespace render_probe;
int main() {
    { Paint p; p.Enter(NavPump); }
    assert(!reads);
    tick=0xffffff00u;
    sample.Start(tick,1000000,true);
    assert(g_renderProbeUntil.load()==tick+1800000u);
    auto paint=[](bool game,bool playing=true) {
        Paint p;
        p.gamePanel=game;
        p.playing=playing;
        p.Enter(Original); timeUs+=1000;
        p.Enter(NavPump); timeUs+=500;
        p.Enter(NavDraw); timeUs+=game ? 1500 : 0;
        p.Enter(Hud); timeUs+=game ? 2000 : 0;
        p.Enter(Cache); timeUs+=250;
        p.Enter(Other); timeUs+=250;
    };
    paint(true);
    // Each 50 ms interval includes an independent 2 ms UI-only pass.
    for (int i=0;i<20;++i) {
        paint(false);
        timeUs+=42500;
        paint(true);
    }
    auto& w=sample.worst;
    assert(sample.frames==41 && !sample.slowFrames && sample.maxTotal==5500);
    assert(w.elapsed==1000000 && w.intervals==20 && w.slow==20);
    assert(w.cost[NavPump]==20000 && w.cost[NavDraw]==30000 && w.cost[Hud]==40000);
    assert(w.cost[Original]==40000 && w.cost[Cache]==10000 && w.cost[Other]==10000);
    paint(false,false);
    timeUs+=5000000;
    paint(true);
    for (int i=0;i<100;++i) { timeUs+=4500; paint(true); }
    assert(w.intervals==20 && !sample.current.elapsed);
    timeUs+=500000;
    paint(true);
    assert(!sample.current.intervals);
    { Paint p; sample.Start(tick,1000000,false); } // reentrant console reset
    assert(!sample.frames && !w.intervals);
    tick+=10000u;
    { Paint p; assert(!p.active && !g_renderProbeUntil.load()); }
}
'''


def run(work, name, source, extra=()):
    folder = work / name
    folder.mkdir()
    exe = folder / f"{name}.exe"
    cpp = write_cpp(folder / f"{name}.cpp", source)
    compile_cpp([cpp, *extra], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)


def check_crosshair(work, bus):
    xhair = locate("skeeto_xhair_runtime.cpp").read_text(encoding="utf-8-sig")
    sight = locate("skeeto_xhair_menu.cpp").read_text(encoding="utf-8-sig")
    overlay = locate("skeeto_overlay_hud_menu.cpp").read_text(encoding="utf-8-sig")

    def runtime(name):
        return block(xhair, rf"^(?:static )?(?:bool|void) {name}\(")

    level = block(bus, r"^void __fastcall Hooked_LevelInitPreEntity\(")
    assert "XhairOnLevelInit();" in level
    action = block(overlay, r"^bool OverlayHudHubMenuKey\(")
    action = action.split("case OverlayHudEditAction::ToggleReloadHideXhair:", 1)[1].split("break;", 1)[0]
    production = "\n".join((
        xhair[xhair.index("static std::atomic_bool g_xhairWantShown"):xhair.index("static DWORD g_hudLayerRetryAt")],
        xhair[xhair.index("static constexpr int kReachLogLimit"):xhair.index("struct ReachSeqInfo")],
        runtime("XhairOnLevelInit"), runtime("XhairExtendSceneHide"), runtime("XhairOnReachSettingChanged"),
        runtime("XhairResetWindowOnBoundary"), runtime("XhairHideNow"), runtime("XhairKeepHiddenWhileLoading"),
        runtime("SkeetoXhairSuppressed"), runtime("ReachAnimRefreshSuppress"), runtime("ReloadOverlayRefreshXhairSuppress"),
        xhair[xhair.index("static bool s_spreadPrepared"):xhair.index("void XhairShutdown()")],
        runtime("XhairShutdown"),
        block(sight, r"^static void XhairToggleHideOnReachFromMenu\("),
        "static void ToggleReloadHide() {" + action + "}",
    ))
    write_cpp(work / "xhair_runtime.inc", production)
    exe = work / "xhair.exe"
    compile_cpp([Path(__file__).with_name("test_xhair_suppression.cpp")], exe, flags=CPP17, includes=[work, CORE])
    check_fixture(exe)


def main():
    bus = CLIENT_RUNTIME.read_text(encoding="utf-8-sig")
    bridge = locate("skeeto_mainui_background.cpp").read_text(encoding="utf-8-sig")
    background = "\n".join(block(bridge, pattern) for pattern in (
        r"^static bool BackgroundCoreWanted\(\) \{", r"^static bool BackgroundEnsureInitialized\(\) \{",
        r"^void BackgroundApplyConfig\(\) \{", r"^void BackgroundLifecyclePump\(\) \{"))
    # The host worker still drains the music lifecycles ahead of the background handoff.
    assert ("SkeetoSafeMusicLifecyclePump();\n\t\t\tSkeetoLastMusicLifecyclePump();\n\t\t\tBackgroundLifecyclePump();") in bus
    interfaces = locate("skeeto_interfaces.cpp").read_text(encoding="utf-8-sig")
    hooks = block(interfaces, r"^bool VtProtectWrite\([^;\n]+\) \{")
    hooks += "\n" + block(bus, r"^void EnsureServerGameHooks\(\) \{")
    load = block(bus, r"^static void LoadSettings\(\) \{")
    load_head = load[load.index("\tchar path[MAX_PATH]{};"):load.index("\tHitFeedbackSettingsLoadBegin();")]
    partial = load[load.index("\tsettings.Close();"):load.index("\tif (OverlayHudSettingsLoadEnd())")]
    rewrite = load[load.index("\tif (!settings.ReadFailed()"):load.index("\tif (g_chapStatsSettings.enabled")]
    paint = bus[bus.index("\tFeedbackCatalogPump();\n\tReachAnimRefreshSuppress();"):]
    assert "\n\tXhairTickAfterReachSample((mode & kPaintInGamePanels) != 0);" in paint[:500] and "\n\tXhairTick();" not in paint[:500]
    heartbeat = block(bus, r"^\s*if \(\+\+tick % 200 == 0 && g_paintInGame.load\([^\{]+?\{")
    assert "SkeetoFeaturesOn() && DebugLogWanted()" in heartbeat and "InputFocusSample(" in heartbeat
    with tempfile.TemporaryDirectory(prefix="skeeto-bus-audit-") as temp:
        work = Path(temp)
        run(work, "render_probe", RENDER_PROBE)
        run(work, "background", BACKGROUND.replace("PRODUCTION", background))
        run(work, "hooks", SERVER_HOOKS.replace("PRODUCTION", hooks))
        run(work, "settings", SETTINGS.replace("LOAD_HEAD", load_head),
            [locate("skeeto_settings_file_read.cpp"), locate("skeeto_settings_file_save.cpp")])
        run(work, "partial", PARTIAL.replace("LOAD_HEAD", load_head).replace(
            "LOAD_PARTIAL", partial + rewrite),
            [locate("skeeto_settings_file_save.cpp")])
        check_crosshair(work, bus)
    print("PASS background handoff, server hook ownership, settings preservation, crosshair sampling and lifecycle")


if __name__ == "__main__":
    main()
