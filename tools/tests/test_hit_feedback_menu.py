"""Exercise real feedback actions, persisted fields and deferred overlay cleanup on x86."""
import _fixture_paths
from pathlib import Path
import tempfile

from generate_skeeto_version import generate
from test_support.harness import CORE, CPP17, ROOT, block, check_fixture, compile_cpp, locate, write_cpp


def fixture():
    hit = locate("skeeto_hit_feedback.cpp").read_text(encoding="utf-8-sig")
    picker = locate("skeeto_feedback_picker.cpp").read_text(encoding="utf-8-sig")
    catalog = locate("skeeto_catalog_precache.cpp").read_text(encoding="utf-8-sig")
    return "\n".join([
        STUBS,
        block(catalog, r"^void PrecacheFeedbackSelectionInGame\("),
        block(hit, r"^void HitFeedbackToggleIcon\("),
        block(hit, r"^void HitFeedbackToggleBloodSplat\("),
        block(hit, r"^void HitFeedbackRequestOverlayClear\("),
        block(hit, r"^void HitFeedbackPumpBoundaryOverlayClear\("),
        block(picker, r"^static const char\* FeedbackPickerChannel\("),
        block(picker, r"^static bool FeedbackPickerVoice\("),
        block(picker, r"^void FeedbackPickerDigit\("),
        CASES,
    ])


STUBS = r'''
#include "menu/pages/skeeto_hit_feedback_menu.cpp"
#include "menu/shell/skeeto_menu_binding.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "settings/skeeto_settings_registry.h"
#include <cassert>
#include <string>

MenuBracketBinding g_menuBinding{};
int g_menuPage = kMenuPageHitFeedback, g_menuSub, choice, g_optSfxVol = kSoundVolumeMax;
bool g_optBossHitActiveOnly, g_optCfThrowVoice, g_optSound;
std::atomic_bool g_paintLoading, g_mapEnterGameThreadResetPending, g_overlayBoundaryClearPending;
std::atomic<unsigned> g_bloodSplatDue;
DWORD g_overlayClearAt;
int g_feedbackPickerRole, g_feedbackPickerItems[kDlcMaxStyles + 2], g_feedbackPickerCount = 1;
unsigned g_feedbackPickerGeneration;
unsigned g_feedbackPickerText;
int g_feedbackPickerPreview;
bool inGame = true, loading;
void* g_engine = &inGame;
int enters, loads;
std::string events;
void note(const char* event) {
    if (!events.empty()) events += ' ';
    events += event;
}
bool EngInGame() { ++enters; return inGame; }
bool EngDrawingLoading() { ++loads; return loading; }
void PrecacheSelectedParticles(const char* why) { note(why); }
static void HitFeedbackClearOverlay() { assert(g_overlayClearAt); g_overlayClearAt = 0; note("clear"); }
void HitFeedbackResetStyleStreaks() { note("reset"); }
void HitFeedbackResetChannelStreak(const char*, bool) { assert(!g_feedbackPickerPreview); note("channel"); }
void HitFeedbackBloodSplatReset() { g_bloodSplatDue = 0; }
void HitFeedbackSetHeadHitEnabled(bool enabled) { g_optHitHead = enabled; }
void AttackClearUnusedTrackers() { note("track"); }
void Log(const char*, ...) { note("log"); }
void SaveSettings() { note("save"); }
void EngClientCmd(const char* cmd) { assert(!strcmp(cmd,"play buttons/button14")); note("click"); }
void MenuNavigate(int,int,int,int) { assert(false); }
void MenuNoteBottom(int) { std::abort(); }
bool FeedbackCatalogAwaitingWorkshop() { std::abort(); }
const char* DlcChannelNameAt(const char*, int) { std::abort(); }
int DlcIndexOfSelected(const char*) { std::abort(); }
std::atomic_bool g_cfThrowVoiceReady;
int MenuChoiceDigit() { return choice; }
bool MenuSelectChoice(int) { assert(false); return false; }
void FeedbackPickerPreparePage() { note("collect"); }
const char* FeedbackPickerId(int) { return "pack"; }
void AudioMixerToggleFeedback() { assert(false); }
bool AudioMixerEdit(int,int,AudioMixerInput) { assert(false); return false; }
void CfThrowVoiceInvalidate() { assert(false); }
bool SkeetoParticlePlatformEffectiveEnabled() { return false; }
int SkeetoParticlePlatformCmdOverride() { return 0; }
int DlcStyleLimit() { return 64; }
void DlcSetStyleLimit(int) {}
unsigned DlcCatalogGeneration() { return 1; }
const char* DlcCycleChannel(const char* channel,int) { note(channel); return "pack"; }
const char* DlcGetSelected(const char*) { return "off"; }
const char* DlcGetSoundSelected(const char*) { return "follow"; }
void DlcSetSelected(const char*,const char*) { note("visual"); }
void DlcSetSoundSelected(const char*,const char*) { note("voice"); }
'''

CASES = r'''
std::string snapshot() {
    SkeetoSettingsSnapshot out;
    assert(SkeetoSettingsSaveAll(out));
    return {out.Data(), out.Size()};
}
void key(int page, int digit, const char* trace, int dir = 0) {
    g_menuSub = page;
    events.clear();
    enters = loads = 0;
    choice = digit;
    assert(dir ? HitFeedbackMenuAdjust(dir) : HitFeedbackMenuKey(digit));
    assert(events == (trace[0] ? std::string(trace) + " save click" : "save click"));
}
void load(std::initializer_list<const char*> lines) {
    SkeetoSettingsResetAll();
    HitFeedbackSettingsLoadBegin();
    for (const char* line : lines) SkeetoSettingsLoadLine(line);
    HitFeedbackSettingsLoadEnd();
    HitFeedbackClampStreakWindow();
}
int main() {
    const auto defaults = snapshot();
    assert(!g_optIcon && defaults.find("sfx_volume=100\nicon=0\nmenu_default_bind=") != std::string::npos);
    // Missing or unreadable files return after reset. Open files also run the load callbacks.
    g_optIcon = true;
    SkeetoSettingsResetAll();
    assert(!g_optIcon && snapshot() == defaults);
    load({"icon=0", "ICON=1", "icon=bad", "si_streak_window=60"});
    const auto loaded = snapshot();
    assert(g_optIcon && loaded.find("\nicon=1\n") != std::string::npos);
    assert(loaded.find("\nicon=") == loaded.rfind("\nicon="));
    assert(loaded.find("\nfeedback_streak_window=60\n") != std::string::npos);
    load({"icon=1"});
    assert(g_optIcon && !g_feedbackStreakWindowSec);
    load({});
    assert(!g_optIcon && snapshot() == defaults);

    key(0, 2, "menu-icon log");
    assert(g_optIcon && enters == 1 && loads == 1);
    key(0, 2, "log");
    assert(!g_optIcon && !g_overlayBoundaryClearPending && !enters);
    g_engine = nullptr;
    key(0, 2, "log");
    assert(!enters && !loads);
    g_engine = &inGame;
    inGame = false;
    key(0, 6, "ci reset log", 1);
    assert(enters == 1 && !loads);
    inGame = true; loading = true;
    key(0, 7, "si reset log", -1);
    assert(enters == 1 && loads == 1);
    loading = false;
    key(0, 6, "ci reset log menu-selection", 1);
    assert(enters == 1 && loads == 1);
    key(0, 7, "si reset log menu-selection", -1);
    assert(enters == 1 && loads == 1);
    key(0, 8, "menu-si-visual log", 1);
    key(1, 4, "track log menu-selection");
    key(1, 5, "menu-friendly-fire log");
    key(1, 9, "menu-head-hit");
    key(1, 8, "");
    g_bloodSplatDue = 123;
    key(1, 8, "");
    assert(!g_optBloodSplat && !g_bloodSplatDue);

    g_overlayClearAt = 123;
    key(0, 2, "log");
    assert(!g_optIcon && g_overlayBoundaryClearPending);
    g_paintLoading = true;
    HitFeedbackPumpBoundaryOverlayClear();
    g_paintLoading = false;
    g_mapEnterGameThreadResetPending = true;
    HitFeedbackPumpBoundaryOverlayClear();
    assert(g_overlayClearAt == 123 && g_overlayBoundaryClearPending);
    g_mapEnterGameThreadResetPending = false;
    events.clear();
    HitFeedbackPumpBoundaryOverlayClear();
    assert(!g_overlayClearAt && !g_overlayBoundaryClearPending && events == "clear");
    HitFeedbackRequestOverlayClear();
    HitFeedbackPumpBoundaryOverlayClear();
    assert(!g_overlayBoundaryClearPending && events == "clear");

    for (int expected : {3, 5, 8, 10, 20, 30, 60, 0}) {
        key(0, 5, "reset log", 1);
        assert(g_feedbackStreakWindowSec == expected);
    }
    g_feedbackStreakWindowSec = -42;
    key(0, 5, "reset log", -1);
    assert(g_feedbackStreakWindowSec == 60);
    load({"feedback_streak_window=59"});
    assert(g_feedbackStreakWindowSec == 0);

    g_menuPage = kMenuPageFeedbackPicker;
    events.clear();
    FeedbackPickerDigit(1);
    assert(events.empty()); // Stale digits cannot change the selection before the next paint.
    g_feedbackPickerGeneration = DlcCatalogGeneration();
    for (g_feedbackPickerRole = 0; g_feedbackPickerRole < 4; ++g_feedbackPickerRole) {
        events.clear();
        g_feedbackPickerPreview = 1;
        FeedbackPickerDigit(1);
        assert(events == (FeedbackPickerVoice() ? "voice channel save" : "visual feedback-picker channel save"));
    }
}
'''


def compile_fixture(work, source):
    generate(ROOT / "VERSION.txt", work / "skeeto_version.generated.h")
    exe = work / "feedback.exe"
    compile_cpp([write_cpp(work / "actions.cpp", source), locate("skeeto_menu_shell_settings.cpp"),
                 locate("skeeto_hit_feedback_settings.cpp"), locate("skeeto_settings_registry.cpp"),
                 locate("skeeto_settings_fields.cpp"), ROOT / "tools/test_support/menu_input_only.cpp"], exe, flags=CPP17, includes=[work, CORE])
    return exe


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="skeeto-feedback-menu-") as temp:
        work = Path(temp)
        check_fixture(compile_fixture(work, fixture()))
        picker = work / "picker.exe"
        compile_cpp([Path(__file__).with_name("test_feedback_picker.cpp"), locate("skeeto_feedback_picker.cpp")],
                    picker, flags=(*CPP17, "/O2", "/W4", "/WX"), includes=[CORE])
        check_fixture(picker)
    print("PASS feedback menu, precache gates, delayed clears, picker and settings")
