#include "view/skeeto_scene_view.h"
#include "settings/skeeto_client_visual_settings.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include <cmath>
#include <cstdio>
#include <intrin.h>

namespace {
using Apply = void(__thiscall*)(void*, float*, float*, float);
void** shakeSlot = nullptr;
Apply original = nullptr;
int punchOffset = -1;
uintptr_t playerReturn[2]{};
std::atomic_bool suppress{false};
bool installed = false, conflict = false;

void ApplySceneEffects(void* self, float* origin, float* angles, float amount, uintptr_t caller) {
    if (!suppress.load(std::memory_order_acquire) || !g_run.load(std::memory_order_relaxed)
        || GetCurrentThreadId() != g_paintTid) {
        original(self, origin, angles, amount);
        return;
    }
    // Only these player calls have already added m_vecPunchAngle. Other
    // clients of ApplyShake (notably viewmodels) must not subtract it again.
    if (angles && amount == 1.f && (caller == playerReturn[0] || caller == playerReturn[1])) {
        const int index = EngLocal();
        void* pawn = index > 0 ? EntGet(index) : nullptr;
        float punch[3]{};
        if (pawn && skmem::Copy(punch, static_cast<uint8_t*>(pawn) + punchOffset, sizeof(punch))
            && std::isfinite(punch[0]) && std::isfinite(punch[1]) && std::isfinite(punch[2])) {
            for (int i=0; i<3; ++i) angles[i] -= punch[i];
        }
    }
    // Keep the original call chain alive. No entity, user command or aim writes.
    original(self, origin, angles, 0.f);
}

void __fastcall ApplyViewShake(void* self, void*, float* origin, float* angles, float amount) {
    ApplySceneEffects(self, origin, angles, amount, reinterpret_cast<uintptr_t>(_ReturnAddress()));
}

bool Swap(void* before, void* after) {
    DWORD old = 0;
    if (!VirtualProtect(shakeSlot, sizeof(void*), PAGE_READWRITE, &old)) return false;
    const bool changed = InterlockedCompareExchangePointer(shakeSlot, after, before) == before;
    DWORD ignored = 0;
    VirtualProtect(shakeSlot, sizeof(void*), old, &ignored);
    return changed;
}

void Stabilize(bool want) {
    if (want == installed || !shakeSlot || conflict) return;
    if (!want) suppress.store(false, std::memory_order_release);
    auto* hook = reinterpret_cast<void*>(&ApplyViewShake);
    auto* native = reinterpret_cast<void*>(original);
    if (want) {
        HMODULE pinned = nullptr;
        if (!GetModuleHandleExA(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN,
                reinterpret_cast<LPCSTR>(hook), &pinned)) { conflict = true; return; }
    }
    if (!Swap(want ? native : hook, want ? hook : native)) {
        conflict = true;
        Log("scene view: ApplyShake slot unavailable, leaving chain intact");
        return;
    }
    installed = want;
    suppress.store(want, std::memory_order_release);
}

// These values are sampled numerically in viewpostprocess.cpp. Restore only
// our own writes. A map or another user setting can change the baseline.
struct Pin {
    const char* name;
    bool held = false;
    float before = 0, applied = 0;
    void Set(bool want, float target) {
        if (!want && !held) return;
        void* var = CvarFind(name);
        float value = 0;
        if (!var || !CvarReadPair(var,nullptr,&value) || !std::isfinite(value)) return;
        if (held && value != applied) held = false;
        if (!want && !held) return;
        if (!held) before = value;
        const float next = want ? target : before;
        if (value != next && !CvarPokePair(var,static_cast<int>(next),next)) return;
        applied = next;
        held = want;
    }
};
Pin bob{"cl_viewbob"}, scale{"mat_force_tonemap_scale"}, dynamic{"mat_dynamic_tonemapping"},
    algorithm{"mat_tonemap_algorithm"}, target{"mat_force_tonemap_percent_target"},
    rate{"mat_hdr_manual_tonemap_rate"}, bloom{"mat_bloom_scalefactor_scalar"},
    disableBloom{"mat_disable_bloom"}, width{"mat_exposure_center_region_x"}, height{"mat_exposure_center_region_y"};

// r_minlightmap is material-thread managed. Its native callback schedules
// a lightmap rebuild. Never poke its numeric cache or rebuild on key repeat.
struct LightFloor {
    bool held = false, sent = false;
    float before = 0;
    int requested = -1, applied = -1;
    DWORD changed = 0;
    DWORD issued = 0;
    void Set(bool want, int level, DWORD now) {
        if (!want && !held) return;
        auto* var = CvarFind("r_minlightmap");
        float current = 0;
        if (!var || !CvarReadPair(var,nullptr,&current) || !std::isfinite(current)) return;
        if (!held) { before = current; held = true; }
        if (want && requested != level) { requested = level; changed = now; }
        if (want && (now - changed < 250 || (applied == level && current == level))) return;
        if (want && applied == level && sent && now - issued < 1500) return;
        const float next = want ? static_cast<float>(level) : before;
        if ((want && current != next) || (!want && sent && (current == applied || current == before))) {
            char command[64]{};
            snprintf(command,sizeof(command),"r_minlightmap %.8g",static_cast<double>(next));
            EngClientCmdUnrestricted(command);
            sent = true;
            issued = now;
        }
        if (want) applied = level;
        else *this = {};
    }
} floorLight;
} // namespace

// Cold startup. Verify the getter and both player call sites before using
// the primary split-screen object's ApplyShake slot. See the binary guide.
void SceneViewResolve(int punch) {
    uintptr_t getter[2]{}, calls[3]{};
    if (punch <= 0 || punch > 0x4000 ||
        CountPat("client.dll","8B 0D ?? ?? ?? ?? 8B 01 8B 90 F8 01 00 00 FF D2 8D 04 80 C1 E0 04 05 ?? ?? ?? ?? C3",getter,2) != 1 ||
        CountPat("client.dll","E8 ?? ?? ?? ?? 8B 10 8B C8 8B 42 1C FF D0 E8 ?? ?? ?? ?? D9 E8 8B 10 51 D9 1C 24 57 8B C8 8B 42 20 53 FF D0",calls,3) != 2) return;
    for (int i=0; i<2; ++i) {
        int rel = 0, roll = 0;
        if (!skmem::Copy(&rel,reinterpret_cast<void*>(calls[i]+15),4) || calls[i]+19+rel != getter[0]
            || !skmem::Copy(&roll,reinterpret_cast<void*>(calls[i]-31),4) || roll != punch+8) return;
        playerReturn[i] = calls[i]+36;
    }
    void* object = nullptr;
    void** vt = nullptr;
    if (!skmem::Copy(&object,reinterpret_cast<void*>(getter[0]+23),sizeof(object))
        || !object || !skmem::Copy(&vt,object,sizeof(vt)) || !vt
        || !skmem::Copy(&original,vt+8,sizeof(original)) || !IsExec(reinterpret_cast<void*>(original))) return;
    punchOffset = punch;
    shakeSlot = vt+8;
}

bool SceneShakeAvailable() { return shakeSlot && !conflict; }

void SceneViewPump(bool live) {
    const auto& cfg = g_sceneView;
    const bool light = live && cfg.enabled && !g_optClientFullbright;
    const bool steady = live && cfg.steady;
    static bool lastLight = false, lastSteady = false;
    static DWORD last = 0;
    if (!light && !steady && !lastLight && !lastSteady) return;
    const DWORD now = GetTickCount();
    if (light == lastLight && steady == lastSteady && now-last < 100) return;
    last = now;
    lastLight = light;
    lastSteady = steady;
    Stabilize(steady);
    bob.Set(steady,0);
    floorLight.Set(light,cfg.floor,now);
    const bool automatic = light && cfg.automatic;
    const bool low = light && cfg.low;
    dynamic.Set(light,automatic ? 1.f : 0.f);
    scale.Set(light,automatic ? 0.f : cfg.exposure * .01f);
    algorithm.Set(automatic,1);
    target.Set(automatic,static_cast<float>(cfg.target));
    rate.Set(automatic,cfg.rate * .01f);
    width.Set(automatic && low,.5f);
    height.Set(automatic && low,.5f);
    disableBloom.Set(low,1);
    bloom.Set(light && !low,cfg.bloom * .01f);
}
