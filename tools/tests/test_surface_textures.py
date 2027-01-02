"""Exercise the real Surface SEH guards and texture crosshair recovery on x86."""
import _fixture_paths  # noqa: F401
from pathlib import Path
import tempfile

from test_support.harness import CORE, CPP17, block, check_fixture, compile_cpp, write_cpp


def production():
    surface = (CORE / "bus/helpers/skeeto_surface_textures.cpp").read_text(encoding="utf-8-sig")
    texture = (CORE / "view/skeeto_xhair_texture.cpp").read_text(encoding="utf-8-sig")
    # Keep the real SEH, allocation budgets, cache and draw calls. Stub the
    # assembly upload and engine interfaces at their original boundaries.
    return "\n".join((
        surface[surface.index("constexpr int kHudMatMax"):surface.index("void __declspec(noinline) SurfSetTextureRGBA(")],
        surface[surface.index("bool SurfTryUploadRgba("):],
        texture[texture.index("unsigned int g_texXhairInvalidations"):texture.index("struct TexXhairCategory {")],
        block(texture, r"^static bool TexXhairMissingLatched\("),
        block(texture, r"^static void TexXhairRememberMissing\("),
        texture[texture.index("void TexXhairClearRetry() {"):],
    ))


FIXTURE = r"""
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_surface_textures.h"
#include "bus/helpers/skeeto_hud_mat_cache.h"
#include "view/skeeto_xhair_style.h"
#include "view/skeeto_xhair_texture.h"
#include <atomic>
#include <cassert>
#include <cstring>
#include <string>

static DWORD clockTick = 10;
#define GetTickCount() clockTick
static bool allowed = true, available = true, third, suppressed;
static int flushes, probes, missingLogs, creates, draws, binds, queries, faultQueries;
static bool failSet, failDraw, failBind, failCreate, fileMissing;
static int fileChecks, missingSlot;
static int left, top, right, bottom, lastId;

static void Fault() { RaiseException(0xe0123456, 0, 0, nullptr); }
struct Surface {
    int Create(bool procedural) { assert(!procedural); ++creates; if (failCreate) Fault(); return 100 + creates; }
    void Bind(int, const char*, int, bool) {
        ++binds;
        if (failBind) Fault();
    }
    void Size(int, int* w, int* h) {
        ++queries;
        if (faultQueries) { --faultQueries; Fault(); }
        *w = *h = 64;
    }
    void Set(int id) {
        lastId = id;
        if (failSet) Fault();
    }
    void Draw(int x, int y, int x1, int y1, float u, float v, float u1, float v1) {
        if (failDraw) Fault();
        assert(!u && !v && u1 == 1 && v1 == 1);
        left = x; top = y; right = x1; bottom = y1; ++draws;
    }
} surface;

template<class Method> void* Slot(Method method) {
    void* fn;
    static_assert(sizeof(fn) == sizeof(method));
    memcpy(&fn, &method, sizeof(fn));
    return fn;
}
static int uploads;
static bool failUpload;
void __declspec(noinline) SurfSetTextureRGBA(int id, const unsigned char* data, int w, int h, int filter) {
    assert(id == 7 && data[0] == 42 && w == 2 && h == 3 && filter == 1);
    ++uploads;
    if (failUpload) Fault();
}
void* g_surf = &surface;
static void* VGet(void* owner, int slot) {
    assert(owner == g_surf);
    if (slot == missingSlot) return nullptr;
    switch (slot) {
    case kVmtSurfCreateNewTextureID: return Slot(&Surface::Create);
    case kVmtSurfDrawSetTextureRGBA: return available ? Slot(&SurfSetTextureRGBA) : nullptr;
    case kVmtSurfDrawSetTextureFile: return Slot(&Surface::Bind);
    case kVmtSurfDrawGetTextureSize: return Slot(&Surface::Size);
    case kVmtSurfDrawSetTexture: ++probes; return Slot(&Surface::Set);
    case kVmtSurfDrawTexturedSubRect: ++probes; return available ? Slot(&Surface::Draw) : nullptr;
    default: assert(false); return nullptr;
    }
}
static bool IsExec(void* fn) { return fn != nullptr; }
static void Log(const char* format, ...) { if (strstr(format, "SubRect missing")) ++missingLogs; }
SurfPaintDrawingScope::SurfPaintDrawingScope() : previous(nullptr) {}
SurfPaintDrawingScope::~SurfPaintDrawingScope() = default;
bool SurfPaintDrawingScope::Touch() { return allowed; }
static SurfPaintDrawingScope drawing;
thread_local SurfPaintDrawingScope* g_surfPaintDrawingScope = &drawing;
void SurfFillFlush() { ++flushes; }
void SurfColor(int r, int g, int b, int a) { assert(r == 255 && g == r && b == r && a == r); }
bool SurfGetScreenSize(int* w, int* h) { *w = 801; *h = 601; return true; }
bool MenuEnsureSurf() { return g_surf != nullptr; }

static XhairSettings fixtureXhair;
const XhairSettings& g_xhairSettings = fixtureXhair;
static std::atomic_bool g_run{true}, g_xhairHideScene{false};
static void* g_engine = &surface;
static bool EngInGame() { return true; }
static bool EngDrawingLoading() { return false; }
static bool SkeetoXhairSuppressed() { return suppressed; }
static bool XhairThirdPersonActive() { return third; }
static bool DlcGameFileExists(const char*) { ++fileChecks; return !fileMissing; }
bool TexXhairIsVanillaTest(const char*) { return false; }
const char* TexXhairPickCurrent() { assert(false); return nullptr; }

PRODUCTION

static void Paint(DWORD elapsed = 0) {
    clockTick += elapsed;
    SurfDrawTexXhair();
}

int main(int argc, char** argv) {
    assert(argc == 2);
    const std::string test = argv[1];
    strcpy_s(fixtureXhair.textureMaterial, "skeeto/xhair/fixture");
    fixtureXhair.textureEnabled = true;
    fixtureXhair.textureSize = 81;

    if (test == "unavailable") {
        HudMatPaintScope paint;
        g_surf = nullptr;
        Paint();
        assert(SurfHudMat("absent") == -1 && !fileChecks);
        g_surf = &surface;
        for (int slot : {kVmtSurfCreateNewTextureID, kVmtSurfDrawSetTextureFile}) {
            missingSlot = slot;
            const int before = fileChecks;
            Paint();
            assert(fileChecks == before && !creates && !binds && !g_texXhairCreateFailures);
            assert(SurfHudMat(slot == kVmtSurfCreateNewTextureID ? "no-create" : "no-bind") == -1);
            assert(fileChecks == before + 1 && !g_hudMatCreateTotal && !g_surfTextureCreateFaults);
        }
        missingSlot = 0;
        HudMatOnLevelInit();
        assert(SurfHudMat("no-create") == 101);
        const int before = binds;
        missingSlot = kVmtSurfDrawSetTextureFile;
        HudMatOnUiReload();
        assert(binds == before && SurfHudMat("no-create") == 101);
        return 0;
    }
    if (test == "budget") {
        {
            HudMatPaintScope paint;
            assert(SurfHudMat("") == -1 && SurfHudMat(nullptr) == -1);
            assert(SurfHudMat("pack/a") == 101 && SurfHudMat("Pack/A") == 101);
            assert(SurfHudMat("pack/b") == 102 && SurfHudMat("pack/c") == -1);
            assert(fileChecks == 2 && creates == 2 && binds == 2 && queries == 2);
            Paint(); // caller-owned texture is outside both HUD budgets
            assert(g_texXhairId == 103 && g_hudMatCreateTotal == 2 && queries == 3);
        }
        assert(queries == 4);
        {
            HudMatPaintScope paint;
            assert(SurfHudMat("pack/c") == 104 && g_hudMatCreateTotal == 3);
        }
        assert(queries == 5);
        clockTick += 250;
        { HudMatPaintScope untouched; }
        assert(queries == 5);
        {
            HudMatPaintScope paint;
            assert(SurfHudMat("pack/a") == 101);
        }
        assert(queries == 6);
        return 0;
    }
    if (test == "charge") {
        {
            HudMatPaintScope paint;
            failCreate = true;
            assert(SurfHudMat("bad/create") == -1 && !g_hudMatCreateTotal);
            failCreate = false;
            failBind = true;
            assert(SurfHudMat("bad/bind") == -1 && g_hudMatCreateTotal == 1);
            failBind = false;
            assert(SurfHudMat("good") == 103 && SurfHudMat("defer") == -1);
            const auto counters = SurfTextureCounters();
            assert(counters.created == 2 && counters.createFaults == 2 && fileChecks == 3);
            assert(counters.cached == 3 && !counters.invalidations && !counters.queryFaults);
        }
        g_hudMatCreateTotal = kHudMatCreateLifeMax - 1;
        {
            HudMatPaintScope paint;
            failBind = true;
            assert(SurfHudMat("bad/last") == -1);
            failBind = false;
            assert(SurfHudMat("denied") == -1 && SurfHudMat("good") == 103);
            assert(creates == 4 && fileChecks == 4 && g_hudMatCreateTotal == kHudMatCreateLifeMax);
            Paint();
            assert(g_texXhairId == 105 && g_hudMatCreateTotal == kHudMatCreateLifeMax);
        }
        return 0;
    }
    if (test == "reload") {
        HudMatOnUiReload();
        assert(!binds);
        {
            HudMatPaintScope paint;
            assert(SurfHudMat("ok") == 101);
            fileMissing = true;
            assert(SurfHudMat("temporarily-missing") == -1);
            fileMissing = false;
            assert(SurfHudMat("temporarily-missing") == -1 && fileChecks == 2);
        }
        g_surf = nullptr;
        HudMatOnUiReload();
        assert(binds == 1);
        g_surf = &surface;
        HudMatOnLevelInit();
        assert(g_hudMatN == 1 && g_hudMat[0].rebind && !g_hudMat[0].tw);
        {
            HudMatPaintScope paint;
            assert(SurfHudMat("ok") == 101 && binds == 2 && g_hudMat[0].tw == 64);
            assert(SurfHudMat("temporarily-missing") == 102);
        }
        const int before = queries;
        HudMatOnUiReload();
        assert(binds == 5 && queries == before && !g_hudMat[0].rebind);
        failBind = true;
        HudMatOnUiReload();
        assert(binds == 7 && g_hudMat[0].id == -1 && g_hudMat[0].retry);
        assert(!g_hudMatInvalidations && !g_surfTextureCreateFaults);
        failBind = false;
        {
            HudMatPaintScope paint;
            assert(SurfHudMat("ok") == 103);
            HudMatOnLevelInit();
            failBind = true;
            assert(SurfHudMat("ok") == -1 && g_hudMatInvalidations == 1 && g_surfTextureCreateFaults == 1);
            failBind = false;
            assert(SurfHudMat("ok") == 104 && g_hudMatCreateTotal == 4);
        }
        return 0;
    }
    if (test == "health") {
        { HudMatPaintScope paint; assert(SurfHudMat("ok") == 101); }
        assert(queries == 2);
        faultQueries = 2;
        for (DWORD delay : {249u, 1u, 249u, 1u}) {
            clockTick += delay;
            HudMatPaintScope paint;
            assert(SurfHudMat("ok") == 101);
        }
        assert(queries == 4 && g_hudMatInvalidations == 1 && g_hudMat[0].retry);
        { HudMatPaintScope paint; assert(SurfHudMat("ok") == 102); }
        return 0;
    }
    g_hudMatN = 1;
    g_hudMat[0].id = 7;
    g_hudMat[0].tw = g_hudMat[0].th = 32;
    if (test == "upload") {
        unsigned char rgba[2 * 3 * 4] = {42};
        assert(!SurfTryUploadRgba(0, rgba, 2, 3));
        assert(!SurfTryUploadRgba(7, nullptr, 2, 3));
        assert(!SurfTryUploadRgba(7, rgba, 0, 3));
        assert(!SurfTryUploadRgba(7, rgba, 2, -1));
        g_surf = nullptr;
        assert(!SurfTryUploadRgba(7, rgba, 2, 3));
        g_surf = &surface; available = false;
        assert(!SurfTryUploadRgba(7, rgba, 2, 3) && !uploads);
        available = true; failUpload = true;
        assert(!SurfTryUploadRgba(7, rgba, 2, 3) && uploads == 1);
        failUpload = false;
        assert(SurfTryUploadRgba(7, rgba, 2, 3) && uploads == 2);
    } else if (test == "normal") {
        suppressed = true; Paint();
        suppressed = false; third = fixtureXhair.thirdPersonEnabled = true; Paint();
        third = false; g_xhairHideScene = true; Paint();
        assert(!creates && !draws && !probes);
        g_xhairHideScene = false;
        allowed = false; Paint();
        assert(creates == 1 && !probes && !draws && !g_texXhairInvalidations);
        allowed = true; Paint();
        assert(left == 360 && top == 260 && right == 441 && bottom == 341);
        fixtureXhair.textureSize = 955; Paint();
        assert(left == 100 && top == 0 && right == 701 && bottom == 601);
        fixtureXhair.textureFullscreen = true;
        for (int i = 0; i < 120; ++i) Paint();
        assert(!left && !top && right == 801 && bottom == 601);
        assert(draws == 122 && probes == 2 && queries == 1 && creates == 1 && flushes == 123);
        SurfDrawTextured(0, 1, 2, 3, 7);
        assert(lastId == 7 && draws == 123 && probes == 2);
    } else if (test == "missing") {
        available = false;
        for (int i = 0; i < 120; ++i) Paint();
        assert(!draws && creates == 1 && probes == 2 && missingLogs == 1 && !g_texXhairInvalidations);
        assert(!g_surfTextureDrawFaults && g_texXhairId == 101);
    } else if (test == "query") {
        Paint();
        faultQueries = 1;
        Paint(999); assert(queries == 1);
        Paint(1); assert(g_texXhairProbeMisses == 1 && creates == 1);
        Paint(1000); assert(!g_texXhairProbeMisses && creates == 1);
        for (int i = 0; i < 5; ++i) {
            faultQueries = 2;
            Paint(1000);
            assert(g_texXhairInvalidations == unsigned(i));
            Paint(1000);
        }
        assert(creates == 5 && g_texXhairInvalidations == 4 && g_surfTextureQueryFaults == 11);
        assert(g_texXhairId == 105 && !g_texXhairRecoveryBlockedMat[0]);
        failDraw = true; Paint();
        assert(g_texXhairId == -1 && g_texXhairRecoveryBlockedMat[0] && g_texXhairInvalidations == 5);
    } else if (test == "bind") {
        failBind = true;
        for (DWORD delay : {1000u, 5000u, 5000u, 30000u, 30000u, 30000u}) {
            Paint();
            const int count = creates;
            Paint(delay - 1); assert(creates == count); ++clockTick;
        }
        Paint();
        assert(creates == 6 && !draws && g_surfTextureCreateFaults == 6);
        assert(g_texXhairRecoveryBlockedMat[0] && !g_texXhairInvalidations);
        failBind = false; TexXhairClearRetry(); Paint();
        assert(creates == 7 && draws == 1);
    } else {
        failSet = test == "set"; failDraw = test == "draw";
        assert(failSet || failDraw);
        for (int i = 0; i < 6; ++i) Paint();
        assert(creates == 5 && !draws && probes == 2 && g_surfTextureDrawFaults == 5);
        assert(g_texXhairId == -1 && g_texXhairRecoveryBlockedMat[0] && g_texXhairInvalidations == 5);
        assert(g_hudMat[0].id == 7 && !g_hudMatInvalidations);
        SurfDrawTextured(0, 0, 1, 1, 7);
        assert(g_hudMat[0].id == -1 && g_hudMat[0].retry && g_hudMatInvalidations == 1);
        g_hudMat[0].id = 8;
        g_hudMatCreateTotal = kHudMatCreateLifeMax;
        assert(!SurfDrawTexturedUv(0, 0, 1, 1, 8, 0, 0, 1, 1));
        assert(g_hudMat[0].id == -1 && !g_hudMat[0].retry && g_hudMatInvalidations == 2);
        assert(g_texXhairInvalidations == 5 && g_surfTextureDrawFaults == 7);
        failSet = failDraw = false;
        strcpy_s(fixtureXhair.textureMaterial, "skeeto/xhair/replacement"); Paint();
        assert(creates == 6 && lastId == 106 && draws == 1);
    }
}
"""


def run():
    with tempfile.TemporaryDirectory(prefix="skeeto-surface-") as temp:
        root = Path(temp)
        source = write_cpp(root / "textures.cpp", FIXTURE.replace("PRODUCTION", production()))
        exe = root / "textures.exe"
        compile_cpp([source], exe, flags=(*CPP17, "/O2", "/Oy-"), includes=[CORE])
        for case in ("unavailable", "budget", "charge", "reload", "health", "upload", "normal", "missing", "bind", "query", "set", "draw"):
            check_fixture(exe, case, timeout=10)
    print("PASS Surface texture geometry, Paint/lifetime budgets, reload, health and fault recovery")


if __name__ == "__main__":
    run()
