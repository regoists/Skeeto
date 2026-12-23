"""Run the production Paint dispatch against a recording sink.

Each isolated consumer must run without an unrelated HUD opening the gate, and
the director panel and bug boxes must stay under the chapter panel, TAB and the
score overlay. The dispatch is compiled verbatim; every other call is a stub.
"""
import _fixture_paths
from pathlib import Path
import re
import tempfile

from skeeto_core_paths import CLIENT_RUNTIME
from test_support.harness import CPP17, check_fixture, compile_cpp, write_cpp

PRELUDE = r'''
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>
static std::map<std::string, int> on;       // stub return values
static std::vector<std::string> calls;
static int Call(const char* name) { calls.push_back(name); return on[name]; }
struct Any {
    int v = 0;
    operator int() const { return v; }
    Any& operator=(int n) { v = n; return *this; }
    int operator[](int) const { return v; }
    int load(int = 0) const { return v; }
};
struct Settings { int enabled = 0, hideAll = 0, scoreHud = 0; };
namespace std_order { enum { memory_order_relaxed }; }
STUBS
static void Dispatch() {
    calls.clear();
    const bool playableWorld = true, stockHudAvatars = false, hudOverlayFrame = false;
DISPATCH
}
static int Count(const char* name) { int n = 0; for (auto& c : calls) n += c == name; return n; }
static int At(const char* name) { for (int i = 0; i < (int)calls.size(); ++i) if (calls[i] == name) return i; return -1; }
static int Last(const char* name) { for (int i = (int)calls.size() - 1; i >= 0; --i) if (calls[i] == name) return i; return -1; }
static void Reset() {
    on.clear(); RESET
    on["MenuEnsureSurf"] = 1;
}
static void Under(const char* marker, const char* panel) {
    assert(Count(marker) == 1 && Count(panel) >= 1 && At(marker) < At(panel));
}
int main() {
    Reset(); Dispatch();
    assert(!Count("ListenDirectorPanelPaint") && !Count("PaintBug") && !Count("ClientUxLowAmmoPaintTick"));
    assert(Count("HitFeedbackBloodSplatPaint") == 1);   // polls its own due flag

    // Each consumer alone, with and without an unrelated clock opening the HUD block.
    for (int clock = 0; clock < 2; ++clock) {
        auto alone = [&](Any& option, const char* call) {
            Reset(); on["HudAnyCustomPaintWanted"] = clock; g_optClock = clock; option = 1; Dispatch();
            assert(Count(call) == 1 && Count("ClockPaintHud") == clock);
            option = 0; Dispatch(); assert(Count(call) == 0 && Count("ClockPaintHud") == clock);
        };
        alone(g_optGunFeel, "ClientUxLowAmmoPaintTick");
        alone(g_optGunReverb, "ClientUxLowAmmoPaintTick");
        alone(g_optLocalDirector, "ListenDirectorPanelPaint");
        Reset(); on["HudAnyCustomPaintWanted"] = clock; on["BugBoxesWanted"] = 1; Dispatch();
        assert(Count("PaintBug") == 1 && Count("HitFeedbackBloodSplatPaint") == 1);
    }
    // A remote client never reaches the host-only panel through another option.
    Reset(); on["HudAnyCustomPaintWanted"] = 1; Dispatch(); assert(!Count("ListenDirectorPanelPaint"));

    // Order: chapter panel, TAB and score stay on top, on the normal and preview paths.
    for (int preview = 0; preview < 2; ++preview) {
        Reset(); on["HudAnyCustomPaintWanted"] = 1; g_optLocalDirector = 1; on["BugBoxesWanted"] = 1;
        on["ChapStatsLiveWanted"] = 1; on["TabBoardShowing"] = 1; g_chapStatsSettings.scoreHud = 1;
        on["HudMenuPage"] = 0;
        previewPage = preview;
        Dispatch();
        for (const char* marker : {"ListenDirectorPanelPaint", "PaintBug"}) {
            Under(marker, "ChapStatsPaint");
            Under(marker, "TabBoardPaint");
            Under(marker, "ChapStatsScoreHudPaint");
        }
    }
    previewPage = 0;

    // Restrictions that silence both visuals.
    auto both = [&] { Reset(); on["HudAnyCustomPaintWanted"] = 1; g_optLocalDirector = 1; on["BugBoxesWanted"] = 1; };
    both(); on["HudCustomHidden"] = 1; Dispatch(); assert(!Count("ListenDirectorPanelPaint") && Count("PaintBug") == 1);
    both(); g_optPauseSampling = 1; Dispatch(); assert(Count("ListenDirectorPanelPaint") == 1 && !Count("PaintBug"));
    both(); g_hudPostMissionQuiet = 1; on["TabBoardShowing"] = 1; Dispatch();
    assert(!Count("ListenDirectorPanelPaint") && !Count("PaintBug") && !Count("HitFeedbackBloodSplatPaint"));
    assert(Count("TabBoardPaint") == 1);    // quiet TAB fallback
    both(); g_paintGameUiVisible = 1; Dispatch();
    assert(!Count("ListenDirectorPanelPaint") && !Count("PaintBug") && !Count("HitFeedbackBloodSplatPaint"));
    both(); on["MenuEnsureSurf"] = 0; Dispatch(); assert(!Count("PaintBug"));
    // Colour cache is flushed and invalidated around the navigation draw.
    both(); Dispatch();
    const int bug = At("PaintBug");
    assert(calls[bug - 2] == "SurfFillFlush" && calls[bug - 1] == "SurfDrawColorInvalidate"
        && calls[bug + 1] == "SurfDrawColorInvalidate");
    puts("dispatch: isolated consumers once, markers under chapter/TAB/score");
}
'''


def main():
    runtime = CLIENT_RUNTIME.read_text(encoding="utf-8-sig")
    start = runtime.index("\tconst bool gameUiVisible = g_paintGameUiVisible")
    end = runtime.index("\t// Rainie can start on mission_lost", start)
    dispatch = re.sub(r"//[^\n]*", "", runtime[start:end])
    dispatch = dispatch.replace("skeeto_nav::", "").replace("std::memory_order_relaxed", "0")
    # The score preview page is the only menu page the order cases select.
    dispatch = dispatch.replace("HudMenuPage(kMenuPageChapStatsScoreHud)", "(previewPage != 0)")
    keywords = {"if", "for", "while", "switch", "sizeof", "return", "drawMarkers"}
    functions = sorted(set(re.findall(r"\b([A-Za-z_]\w*)\s*\(", dispatch)) - keywords - {"load"})
    variables = sorted(set(re.findall(r"(?<![\w.])(g_\w+|k[A-Z]\w+|HudPart\w+)\b(?!\s*\()", dispatch))
                       | {"g_optPauseSampling", "g_hudPostMissionQuiet", "g_optClock"})
    settings = sorted(name for name in variables if name.endswith("Settings"))
    plain = [name for name in variables if name not in settings]
    stubs = [f"static Any {name};" for name in plain]
    stubs += [f"static Settings {name};" for name in settings]
    stubs.append("static int previewPage = 0;")
    stubs += [f'template<class... A> static int {name}(A&&...) {{ return Call("{name}"); }}'
              for name in functions if name != "HudWantsDraw"]
    # Same contract as production: an enabled option draws (no menu preview here).
    stubs.append("static bool HudWantsDraw(int option, int) { return option != 0; }")
    reset = " ".join(f"{name} = 0;" for name in plain) + " " + " ".join(f"{name} = {{}};" for name in settings)
    source = PRELUDE.replace("STUBS", "\n".join(stubs)).replace("RESET", reset).replace("DISPATCH", dispatch)
    with tempfile.TemporaryDirectory(prefix="skeeto-independent-dispatch-") as temp:
        folder = Path(temp)
        exe = folder / "dispatch.exe"
        compile_cpp([write_cpp(folder / "dispatch.cpp", source)], exe, flags=CPP17)
        check_fixture(exe)
    print("PASS isolated consumers and marker paint order on the production dispatch")


if __name__ == "__main__":
    main()
