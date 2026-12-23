"""World-model scale: return to 1.00 restores every entity, and overlaid Build hooks stay chained."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import ROOT, block, compile_run

BOUNDARIES = r"""
#include <Windows.h>
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstring>

static float g_optWModelScaleSi = 1.f, g_optWModelScaleCommon = 1.f;
static bool g_optWModelScale = true;
static std::atomic_bool g_run{true}, g_paintInGame{true};
static DWORD g_paintTid = 0;
static int g_offTeam = 0, g_offModelScale = 4;
static bool SkeetoFeaturesOn() { return true; }
static float WModelScaleClamp(float v) { return v; }
static void Log(const char*, ...) {}

struct Ent { void** vt; float scale; };
static Ent ents[2048];
static void* table[200];
static int highest = 700, classQueries = 0;
static void* EntGet(int i) { return i > 0 && i <= highest ? &ents[i] : nullptr; }
static bool EntReadable(void*) { return true; }
static int EntHighestIndex() { return highest; }
static const char* EntNetClassName(int) { ++classQueries; return "Infected"; }
static bool IsCommonInfectedClass(const char* n) { return !strcmp(n, "Infected"); }
static bool IsWitchClass(const char*) { return false; }
static bool ClientUxIsPlayerPawnClass(const char*) { return false; }
template<class T> static bool EntRead(const void* e, int off, T* out) {
    memcpy(out, (const char*)e + off, sizeof(T));
    return true;
}
template<class T> static void EntWrite(void* e, int off, T v) { memcpy((char*)e + off, &v, sizeof(T)); }
namespace skmem {
static bool Copy(void* out, const void* in, size_t n) { memcpy(out, in, n); return true; }
}
using RecvVarProxyFn = void(*)();
static void Hooked_WModelBuild() {}
static void Upstream() {}
static HMODULE TestModule(const char* name) {
    assert(!strcmp(name, "client.dll"));
    return GetModuleHandleW(nullptr); // Fixture code stands for the engine's own code.
}
#define GetModuleHandleA TestModule
static void* Foreign() { return (void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "Sleep"); }
static bool IsExec(void*) { return true; }
static bool VtProtectWrite(void** slot, void* next, void**) { *slot = next; return true; }
static bool ViewModelConflictsWithBuildSlot(void**, int) { return false; }
static bool ViewModelUpstreamIsBuildHook(void*) { return false; }
static void WModelScaleEnsureProxies() {}
"""

CASES = r"""
static void Pump(int n) { while (n--) WModelScaleGamePump(); }
static void AssertScale(float want) {
    for (int i = 65; i <= highest; ++i)
        assert(want == 1.f ? g_wmsDesiredScale[i] == 1.f : g_wmsManaged[i] == 2 && g_wmsDesiredScale[i] == want);
}
int main() {
    g_paintTid = GetCurrentThreadId();
    for (auto& e : ents) e = { table, 1.f };
    void** slot = table + kWmsBuildVmt;
    *slot = (void*)&Upstream;
    WModelScaleClearManaged();

    // Change to 1.00 at every cursor phase while SI scaling keeps the scan alive.
    for (int phase = 0; phase < 4; ++phase) {
        g_optWModelScaleSi = 1.5f;
        g_optWModelScaleCommon = 2.f;
        Pump(6);
        AssertScale(2.f);
        Pump(phase);
        g_optWModelScaleCommon = 1.f;
        Pump(4); // 636 high indices at 256 per pump, from any starting cursor.
        AssertScale(1.f);
    }

    classQueries = 0;
    g_optWModelScaleCommon = 2.f;
    WModelScaleApplyOne(100, false);
    assert(classQueries == 1);

    // Ours on top: restored and forgotten.
    assert(*slot == (void*)&Hooked_WModelBuild);
    WModelScaleRemoveBuildHooks();
    assert(*slot == (void*)&Upstream && g_wmsBuildHookN == 0);

    // Overlaid: keep the upstream and never stack a second hook.
    assert(WModelScaleInstallBuildForEntity(&ents[100], "Infected"));
    *slot = Foreign();
    WModelScaleRemoveBuildHooks();
    assert(*slot == Foreign() && g_wmsBuildHookN == 1);
    assert((void*)g_wmsBuildHooks[0].original == (void*)&Upstream);
    assert(WModelScaleInstallBuildForEntity(&ents[100], "Infected"));
    assert(*slot == Foreign() && g_wmsBuildHookN == 1);
    *slot = (void*)&Hooked_WModelBuild;
    WModelScaleRemoveBuildHooks();
    assert(*slot == (void*)&Upstream && g_wmsBuildHookN == 0);

    // An earlier hook unloads and writes the engine function over ours: re-enabling reinstalls,
    // both after switching the feature off and after returning both scales to 1.00.
    for (int viaDefaults = 0; viaDefaults < 2; ++viaDefaults) {
        *slot = Foreign(); // Earlier hooker is our upstream.
        g_optWModelScale = true;
        g_optWModelScaleSi = g_optWModelScaleCommon = 2.f;
        Pump(4);
        assert(*slot == (void*)&Hooked_WModelBuild);
        // Overlay by a later hook so the record survives the restore.
        *slot = Foreign();
        if (viaDefaults) g_optWModelScaleSi = g_optWModelScaleCommon = 1.f;
        else g_optWModelScale = false;
        Pump(1);
        assert(g_wmsBuildHookN == 1);
        *slot = (void*)&Upstream;
        g_optWModelScale = true;
        g_optWModelScaleSi = g_optWModelScaleCommon = 2.f;
        Pump(4);
        assert(*slot == (void*)&Hooked_WModelBuild && g_wmsBuildHookN == 1);
        assert((void*)g_wmsBuildHooks[0].original == (void*)&Upstream);
        g_optWModelScale = false;
        Pump(1);
        assert(*slot == (void*)&Upstream && g_wmsBuildHookN == 0);
    }
    return 0;
}
"""

if __name__ == "__main__":
    impl = (ROOT / "src/skeeto/core/view/skeeto_wmodel_scale.cpp").read_text(encoding="utf-8")
    functions = block(impl, r"^enum class WModelScaleKind") + ";\n"
    for name in ("WModelScaleIsDedicatedSiClass", "WModelScaleIsBoneClass", "WModelScaleClassify",
                 "WModelScaleForKind"):
        functions += block(impl, rf"^static [\w ]+\b{name}\(") + "\n"
    state = impl[impl.index("static constexpr int kWmsMaxProps"):impl.index("static void WModelScaleClearManaged")]
    functions += state
    for name in ("WModelScaleClearManaged", "WModelScaleInstallBuildForEntity", "WModelScaleSlotBackToEngine",
                 "WModelScaleRemoveBuildHooks",
                 "WModelScaleWriteClientScale", "WModelScaleClearSlot", "WModelScaleApplyOne",
                 "WModelScaleRestorePass"):
        functions += block(impl, rf"^static [\w ]+\b{name}\(") + "\n"
    functions += block(impl, r"^void WModelScaleGamePump\(") + "\n"
    with tempfile.TemporaryDirectory(prefix="skeeto-wmodel-scale-") as temp:
        compile_run(BOUNDARIES + functions + CASES, Path(temp))
    print("PASS world-model scale: full common restore, one class query, chained Build hook")
