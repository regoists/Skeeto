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
#include <cstdio>
#include <cstring>
#include <intrin.h>
#include <limits>
#include "settings/skeeto_clientux_settings.h"
#include "shared/skeeto_recv_proxy.h"

float g_optWModelScaleSi = 1.f, g_optWModelScaleCommon = 1.f;
bool g_optWModelScale = true;
static std::atomic_bool g_run{true}, g_paintInGame{true};
static DWORD g_paintTid = 0;
static int g_offTeam = 0, g_offModelScale = 4;
static bool SkeetoFeaturesOn() { return true; }
static void Log(const char*, ...) {}

struct Ent { void** vt; float scale; unsigned long handle; const char* cls;
    char pad[0x6c0 - 16]; float (*matrices)[3][4]; float origin[3]; };
static Ent ents[2048];
static void* table[200];
static int highest = 700, classQueries = 0;
static Ent* slotAt[2048];
static int handleReads = 0, entLookups = 0, upstreamCalls = 0, boneScales = 0;
static float boneScale = 0.f;
static const void* unreadable = nullptr;
static int g_offOrigin = offsetof(Ent, origin), g_offOriginCommon = offsetof(Ent, origin);
static const unsigned long* __fastcall EntRef(void* self, void*) {
    ++handleReads;
    return self ? &((Ent*)self)->handle : nullptr;
}
static void* EntGet(int i) { ++entLookups; return i > 0 && i <= highest ? slotAt[i] : nullptr; }
static bool EntReadBlock(const void* e, int off, void* out, size_t n) { memcpy(out, (const char*)e + off, n); return true; }
namespace skviewmodel { struct Vec { float x, y, z; }; }
static void ViewModelScaleBones(float (*)[3][4], unsigned*, int, int, skviewmodel::Vec, float scale) { ++boneScales; boneScale = scale; }
static bool EntReadable(void*) { return true; }
static int EntHighestIndex() { return highest; }
static const char* EntNetClassName(int i) {
    ++classQueries;
    Ent* ent = (i > 0 && i <= highest) ? slotAt[i] : nullptr;
    return ent && ent->cls ? ent->cls : "";
}
static bool IsCommonInfectedClass(const char* n) { return !strcmp(n, "Infected"); }
static bool IsWitchClass(const char*) { return false; }
static bool ClientUxIsPlayerPawnClass(const char*) { return false; }
template<class T> static bool EntRead(const void* e, int off, T* out) {
    memcpy(out, (const char*)e + off, sizeof(T));
    return true;
}
static int writesOutsideEnts = 0;
template<class T> static void EntWrite(void* e, int off, T v) {
    bool known = false;
    for (int i = 0; i < 2048; ++i) if (e == (void*)&ents[i]) known = true;
    if (!known) ++writesOutsideEnts;
    memcpy((char*)e + off, &v, sizeof(T));
}
namespace skmem {
static bool Copy(void* out, const void* in, size_t n) { if (in == unreadable) return false; memcpy(out, in, n); return true; }
static void NoteFault(uintptr_t) {}
}
static void OriginalScale(const void*, void*, void* out) { *static_cast<float*>(out) = 0.55f; }
static void __fastcall Hooked_WModelBuild(void* self, void* edx, void* header,
    void* positions, void* rotations, const float* root, int mask, void* computed);
static void __fastcall Upstream(void*, void*, void*, void*, void*, const float*, int, void*) { ++upstreamCalls; }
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
    assert(WModelScaleClamp(std::numeric_limits<float>::quiet_NaN()) == 1.f);
    assert(WModelScaleClamp(-5.f) == 0.1f && WModelScaleClamp(8.f) == 5.f);
    assert(WModelScaleClamp(1.875f) == 1.875f);
    g_paintTid = GetCurrentThreadId();
    table[2] = (void*)&EntRef;
    for (int i = 0; i < 2048; ++i) {
        ents[i] = { table, 1.f, (unsigned long)i | (1u << 12), "Infected" };
        slotAt[i] = &ents[i];
    }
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
    // Same entity still restores, including a non-default field left on the client.
    g_optWModelScale = true;
    g_optWModelScaleSi = g_optWModelScaleCommon = 2.f;
    Pump(4);
    ents[100].scale = 1.7f;
    g_optWModelScale = false;
    Pump(1);
    assert(ents[100].scale == 1.f && g_wmsManaged[100] == 0 && g_wmsHandle[100] == 0);

    // Slot reuse: A was scaled, then B occupies the same index with its own scale.
    // Disable, reset, scan and the recv proxy must not write 1.0 onto B.
    auto reuse = [&](const char* cls) {
        static Ent replacement;
        replacement = { table, 0.8f, 100u | (2u << 12), cls };
        g_optWModelScale = true;
        g_optWModelScaleSi = g_optWModelScaleCommon = 2.f;
        Pump(4);
        assert(g_wmsWasActive && g_wmsManaged[100] == 2 && g_wmsHandle[100] == (int)ents[100].handle);
        writesOutsideEnts = 0;
        slotAt[100] = &replacement;
        static uint8_t propTag;
        g_wmsProps[0].prop = &propTag;
        g_wmsProps[0].original = &OriginalScale;
        g_wmsPropN = 1;
        g_wmsProxyArmed = true;
        RecvProxyDataPod data{};
        data.recvProp = &propTag;
        data.objectId = 100;
        float out = 0.f;
        HookedModelScaleProxy(&data, &replacement, &out);
        assert(out == 0.55f);
        g_optWModelScale = false;
        Pump(1);
        assert(replacement.scale == 0.8f && writesOutsideEnts == 0);
        slotAt[100] = &ents[100];
        g_wmsPropN = 0;
        g_wmsProxyArmed = false;
    };
    reuse("Infected");
    reuse("C_TerrorPlayer");

    // Scan sees a different class in the reused slot and still leaves B alone.
    {
        static Ent survivor{ table, 0.8f, 100u | (3u << 12), "C_TerrorPlayer" };
        g_optWModelScale = true;
        g_optWModelScaleSi = g_optWModelScaleCommon = 2.f;
        Pump(4);
        writesOutsideEnts = 0;
        slotAt[100] = &survivor;
        Pump(4);
        assert(survivor.scale == 0.8f && writesOutsideEnts == 0 && g_wmsManaged[100] == 0);
        slotAt[100] = &ents[100];
    }

    // One Build reads the identity once: one handle read, one entity lookup.
    {
        static float matrices[2][3][4];
        static unsigned flags[2];
        struct { char pad[0x9c]; int count; } studio{ {}, 2 };
        struct { void* raw; char pad[0x2c - 4]; unsigned* flags; } header{ &studio, {}, flags };
        g_optWModelScale = true;
        g_optWModelScaleSi = 1.5f;
        g_optWModelScaleCommon = 2.f;
        Pump(4);
        assert(*slot == (void*)&Hooked_WModelBuild);
        auto build = [&](Ent& ent) {
            ent.matrices = matrices;
            handleReads = entLookups = upstreamCalls = boneScales = 0;
            writesOutsideEnts = 0;
            Hooked_WModelBuild(&ent, nullptr, &header, nullptr, nullptr, nullptr, 0, nullptr);
            assert(upstreamCalls == 1);
        };
        build(ents[100]);
        assert(handleReads == 1 && entLookups == 1 && boneScales == 1 && boneScale == 2.f);
        printf("managed bone draw: %d handle read, %d entity lookup\n", handleReads, entLookups);

        // Same index, new serial: never draws with the old record; later takes its own.
        static Ent next;
        next = { table, 1.f, 100u | (4u << 12), "Infected" };
        slotAt[100] = &next;
        build(next);
        assert(boneScales == 0 && handleReads == 1 && entLookups == 1);
        build(ents[100]);   // the replaced pointer no longer owns the index
        assert(boneScales == 0);
        g_optWModelScaleCommon = 3.f;
        Pump(4);
        build(next);
        assert(boneScales == 1 && boneScale == 3.f && g_wmsHandle[100] == (int)next.handle);

        // Unmanaged entity, unreadable vtable slot, invalid handle and disabled feature.
        WModelScaleClearSlot(100);
        build(next);
        assert(boneScales == 0 && handleReads == 1 && entLookups == 1);
        Pump(4);
        unreadable = table + 2;
        build(next);
        assert(boneScales == 0 && handleReads == 0 && entLookups == 0);
        unreadable = nullptr;
        next.handle = 0xFFFFFFFFul;
        build(next);
        assert(boneScales == 0 && entLookups == 0);
        next.handle = 100u | (4u << 12);
        g_optWModelScale = false;
        build(next);
        assert(boneScales == 0 && handleReads == 0 && entLookups == 0 && writesOutsideEnts == 0);
        Pump(1);
        slotAt[100] = &ents[100];
    }

    // Empty slot and a failed handle read clear bookkeeping without a write.
    {
        g_optWModelScale = true;
        g_optWModelScaleSi = g_optWModelScaleCommon = 2.f;
        Pump(4);
        slotAt[100] = nullptr;
        g_optWModelScale = false;
        Pump(1);
        assert(g_wmsManaged[100] == 0);
        slotAt[100] = &ents[100];
        g_optWModelScale = true;
        Pump(4);
        ents[100].scale = 1.7f;
        ents[100].handle = 0;
        writesOutsideEnts = 0;
        g_paintInGame = false;
        Pump(1);
        assert(ents[100].scale == 1.7f && g_wmsManaged[100] == 0);
        ents[100].handle = 100u | (1u << 12);
        ents[100].scale = 1.f;
        g_paintInGame = true;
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
    for name in ("WModelScaleClearManaged", "WModelScaleReadHandle", "WModelScaleOwns",
                 "HookedModelScaleProxy",
                 "WModelScaleInstallBuildForEntity", "WModelScaleSlotBackToEngine",
                 "WModelScaleRemoveBuildHooks",
                 "WModelScaleWriteClientScale", "WModelScaleClearSlot", "WModelScaleApplyOne",
                 "WModelScaleRestorePass", "WModelScaleFindBuildOriginal", "WModelScaleIndexOf"):
        functions += block(impl, rf"^static [\w ]+\b{name}\(") + "\n"
    functions += block(impl, r"^void WModelScaleGamePump\(") + "\n"
    functions += block(impl, r"^static void __fastcall Hooked_WModelBuild\(void\* self, void\*, ") + "\n"
    with tempfile.TemporaryDirectory(prefix="skeeto-wmodel-scale-") as temp:
        compile_run(BOUNDARIES + functions + CASES, Path(temp))
    print("PASS world-model scale: full common restore, one class query, chained Build hook")
