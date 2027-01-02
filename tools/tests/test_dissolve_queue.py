"""Run the production corpse queue with a controlled 32-bit clock and entity list."""
import _fixture_paths
import tempfile
from pathlib import Path
from test_support.harness import CORE, block, compile_run


TEST = r"""
#define NOMINMAX
#include <Windows.h>
#include <cstddef>
#include <cstdlib>
static DWORD nowMs;
#define GetTickCount() (nowMs)
#include "clientux/system/skeeto_corpse_dissolve.cpp"
#undef GetTickCount

#define CHECK(expr) do { if (!(expr)) { \
    fprintf(stderr, "line %d, tick %lu: %s\n", __LINE__, nowMs, #expr); exit(1); \
} } while (0)

struct Target { float origin[3]; const char* kind; uint8_t mode; uint32_t tint; int flags; };
int g_offRenderMode = offsetof(Target, mode), g_offClrRender = offsetof(Target, tint);
int g_offEffects = offsetof(Target, flags);
static bool liveFx[16];
static int deleted;
static Target* slots[128]{};
static void* emitted[16];
static int count;
static int currentUser;
static int cleanups;
std::atomic_bool g_run{true};
void* g_engine = slots;
void* g_entlist = slots;
bool g_optClientNoCorpseSi = false, g_optClientNoCorpseCi = false;
bool g_optClientCorpseDissolve = false, g_optClientCorpseDissolveCi = false;
int g_offHealthCommon = -1, g_offHealth = -1, g_offLifeStateCommon = -1, g_offLifeState = -1;
int g_offOrigin = offsetof(Target, origin), g_offOriginCommon = offsetof(Target, origin);
bool SkeetoFeaturesOn() { return true; }
bool EngInGame() { return true; }
int EngPlayerForUserID(int id) { return id > 0 && id == currentUser ? 5 : 0; }
bool PtrCommitted(const void* p) { return p != nullptr; }
bool EntReadable(void* p) { return p != nullptr; }
int EntHighestIndex() { return 127; }
void* EntGet(int i) { return i > 0 && i < 128 ? slots[i] : nullptr; }
const char* EntNetClassName(int i) { return EntGet(i) ? slots[i]->kind : nullptr; }
bool IsCommonInfectedClass(const char* s) { return s && !strcmp(s, "Infected"); }
bool IsWitchClass(const char* s) { return s && !strcmp(s, "Witch"); }
bool ClientUxIsPlayerSlot(int i) { return i > 0 && i <= 64; }
void ClientUxFireDestroyRagdolls() { ++cleanups; }
int EvInt(void* e, const char*, int def) { return e ? *static_cast<int*>(e) : def; }
void Log(const char*, ...) {}
void DissLog(const char*) {}
bool ClientUxDissolveResolve() { return true; }
bool DissIsFx(void* ptr) {
    for (auto& live : liveFx) if (ptr == &live) return live;
    return false;
}
static void DissDeleteFx(void* fx) {
    CHECK(DissIsFx(fx));
    *static_cast<bool*>(fx) = false;
    ++deleted;
}
bool DissReadOrigin(void* e, float out[3]) {
    if (!e) return false;
    memcpy(out, static_cast<Target*>(e)->origin, 3 * sizeof(float));
    return true;
}
int DissTeam(void*) { return 3; }
// @ragdoll_classes
static int lookups;
static void* g_dissModelInfo = &lookups;
static const void* findSprite(void* mi, const char*) {
    return ++lookups > 4 ? mi : nullptr;
}
static auto g_dissFindModel = findSprite;
#define GetTickCount() (nowMs)
// @production_effects
#undef GetTickCount

static void beginCase(DWORD start) {
    nowMs = start;
    ClientUxDissolveDrop();
    memset(slots, 0, sizeof(slots));
    count = cleanups = deleted = 0;
    g_optClientDissolveRagClean = false;
}
static void pump(DWORD t) {
    nowMs = t;
    ClientUxDissolvePump();
}

static void window(DWORD first) {
    beginCase(first - 50u);
    Target a{{100, 0, 0}, "Witch"}, b{{400, 0, 0}, "Witch"};
    slots[90] = &a;
    slots[91] = &b;
    DissEnqueue(3, 90);
    DissEnqueue(3, 90);
    DissEnqueue(3, 91);
    pump(first);
    CHECK(count == 1 && emitted[0] == &a);
    pump(first + 100u);
    CHECK(count == 1);
    pump(first + 101u);
    CHECK(count == 2 && emitted[1] == &b);
    pump(first + 202u);
    CHECK(count == 2);
}

static void recycledSlot() {
    beginCase(5000);
    Target victim{{3, 4, 5}, "Witch"}, replacement = victim;
    slots[89] = &victim;
    DissEnqueue(3, 89);
    slots[89] = &replacement;
    for (int i = 0; i < 15; ++i) {
        pump(nowMs + 100u);
        CHECK(count == 0);
    }
}

static void commonFallback() {
    beginCase(7000);
    Target victim{{3, 4, 5}, "Infected"}, neighbor = victim;
    Target farRag{{400, 4, 5}, "C_ClientRagdoll"}, nearRag{{10, 4, 5}, "C_ClientRagdoll"};
    slots[89] = &victim;
    DissEnqueue(2, 89);
    slots[89] = &neighbor;
    slots[90] = &farRag;
    pump(7016);
    CHECK(count == 0);
    slots[91] = &nearRag;
    pump(7056);
    CHECK(count == 1 && emitted[0] == &nearRag);
    CHECK(DissEffectsHoldRagdoll() && nearRag.mode == kRenderNone && nearRag.flags == kEfNoDraw);
    CHECK(!neighbor.flags && !farRag.flags);
    g_optClientDissolveRagClean = true;
    ClientUxDissolveRagCleanPump();
    CHECK(!cleanups);
    pump(7056 + 549);
    ClientUxDissolveRagCleanPump();
    CHECK(!cleanups && !deleted); // destroying the parent would remove the effect
    pump(nowMs + 1);
    CHECK(deleted == 1 && !DissEffectsHoldRagdoll());
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1); // first safe frame, no new interval
    g_optClientDissolveRagClean = false;
    nowMs += kDissRagCleanIntervalMs;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1);
}

static void commonSpacing() {
    beginCase(9000);
    Target a{{3, 4, 5}, "Infected"}, b{{17, 4, 5}, "Infected"}; // distinct deaths in the same crowd
    slots[89] = &a;
    slots[90] = &b;
    DissEnqueue(2, 89);
    DissEnqueue(2, 89);
    DissEnqueue(2, 90);
    CHECK(ClientUxDissolveStats().queued == 2 && ClientUxDissolveStats().attached == 0);
    pump(9016);
    CHECK(count == 1 && emitted[0] == &a);
    pump(9016 + 174);
    CHECK(count == 1);
    pump(9016 + 175);
    CHECK(count == 2 && emitted[1] == &b);
    pump(9016 + 350);
    CHECK(count == 2 && ClientUxDissolveStats().attached == 2);
    CHECK(DissEffectsCommonCount() == 2 && !a.flags && !b.flags);
    ClientUxDissolveShutdown(true);
    CHECK(deleted == 2 && !DissEffectsActiveCount() && !DissTargetBusy(&a));
    CHECK(ClientUxDissolveStats().queued == 0 && ClientUxDissolveStats().attached == 0);
}

static void playerLives() {
    beginCase(11000);
    currentUser = 256;
    Target si{{10, 20, 30}, "Hunter"};
    slots[5] = &si;
    DissEnqueue(1, 5, currentUser);
    ClientUxDissolveOnPlayerSpawn(&currentUser);
    pump(11032);
    CHECK(count == 0); // same slot and pointer, new life
    DissEnqueue(1, 5, currentUser);
    ++currentUser;
    pump(11064);
    CHECK(count == 0); // same slot, pointer and epoch, different user
    DissEnqueue(1, 5, currentUser);
    DissEnqueue(1, 5, currentUser);
    pump(11096);
    CHECK(count == 1 && emitted[0] == &si);
    pump(11197);
    CHECK(count == 1 && DissTargetBusy(&si));
    ClientUxDissolveOnPlayerSpawn(&currentUser);
    si.mode = 4; si.tint = 123; si.flags = 7; // render values from a new player life
    pump(nowMs + 1);
    CHECK(deleted == 1 && !DissTargetBusy(&si));
    CHECK(si.mode == 4 && si.tint == 123 && si.flags == 7);
    DissEnqueue(1, 5, currentUser);
    pump(nowMs + 32);
    CHECK(count == 2); // quick respawn: the previous duplicate window must not suppress this death
}

static void delayedSecondEvent() {
    beginCase(13000);
    g_optClientNoCorpseCi = true; // disabling common effects must not cancel SI
    g_optClientDissolveRagClean = true;
    currentUser = 350;
    Target si{{10, 20, 30}, "Hunter"}, rag{{10, 20, 30}, "C_ClientRagdoll"};
    slots[5] = &si;
    DissEnqueue(1, 5, currentUser);
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 0);
    pump(13032);
    CHECK(count == 1 && emitted[0] == &si);
    CHECK(!DissEffectsHoldRagdoll() && !si.mode && !si.flags);
    slots[90] = &rag;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1); // player owns the effect, not the separate ragdoll
    DissEnqueue(1, 5, currentUser);
    pump(13133);
    CHECK(count == 1); // duplicate must not fall through to the ragdoll
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1); // no extra command per frame
    nowMs = 13032 + kDissRagCleanIntervalMs;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 2);
    si.mode = 4; si.tint = 456; si.flags = 8;
    pump(13032 + 550);
    CHECK(deleted == 1 && !DissEffectsActiveCount() && !si.mode && !si.tint && !si.flags);
    g_optClientNoCorpseCi = false;
}

static void crowdedQueue() {
    beginCase(0xffffff60u);
    g_optClientDissolveRagClean = true;
    Target a{{3, 4, 5}, "Infected"}, b{{17, 4, 5}, "Infected"};
    slots[89] = &a;
    slots[90] = &b;
    DissEnqueue(2, 89);
    DissEnqueue(2, 90);
    ClientUxDissolveRagCleanPump();
    CHECK(!cleanups);
    pump(nowMs + 16);
    CHECK(count == 1 && g_dissPendingN == 1);
    CHECK(DissEffectsCommonCount() == 1);
    pump(nowMs + 34);
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1 && g_dissPendingN == 1); // backlog cannot starve cleanup
    nowMs += kDissRagCleanIntervalMs - 1;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1);
    pump(nowMs + 1);
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 2 && count == 2); // deadline crossed the tick wrap
    liveFx[0] = false; // engine already removed the first effect
    pump(nowMs + 1);
    CHECK(!deleted && DissEffectsCommonCount() == 1 && !a.flags && !a.mode);
    ClientUxDissolveDrop(); // no engine access on an invalid world
    CHECK(!deleted && !DissEffectsActiveCount() && !DissTargetBusy(&b));
}

static void ragCleanAtZero() {
    // A 200 ms interval ending exactly on the DWORD wrap still has a deadline.
    beginCase(0u - kDissRagCleanIntervalMs);
    g_optClientDissolveRagClean = true;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1);
    ++nowMs;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1);
    nowMs = 0xffffffffu;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1);
    nowMs = 0;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 2);

    g_engine = nullptr;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 2);
    g_engine = slots;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 3);
}

static void ragCleanDeferAtZero() {
    // A first frame at tick zero must not restart the target-selection grace period.
    beginCase(0);
    g_optClientDissolveRagClean = true;
    Target witch{{3, 4, 5}, "Witch"};
    slots[89] = &witch;
    DissEnqueue(3, 89);
    ClientUxDissolveRagCleanPump();
    CHECK(!cleanups);
    nowMs = kDissWitchDeferMs - 1;
    ClientUxDissolveRagCleanPump();
    CHECK(!cleanups);
    ++nowMs;
    ClientUxDissolveRagCleanPump();
    CHECK(cleanups == 1);
    ClientUxDissolveDrop();
}

int main() {
    g_optClientCorpseDissolve = true;
    g_optClientCorpseDissolveCi = true;
    CHECK(!ClientUxIsClientRagdollClass("CRagdollProp"));
    CHECK(!ClientUxIsClientRagdollClass("C_ClientRagdollMarker"));
    CHECK(ClientUxIsClientRagdollClass("C_ClientRagdoll2"));
    CHECK(ClientUxIsClientRagdollClass("client_ragdoll"));
    CHECK(ClientUxIsClientRagdollClass("C_InfectedRagdoll"));
    window(0x80001000u); // first activation after ~25 days of uptime
    window(0xffffffc0u); // second effect crosses the DWORD wrap
    window(1000u);
    recycledSlot();
    commonFallback();
    commonSpacing();
    playerLives();
    delayedSecondEvent();
    crowdedQueue();
    ragCleanAtZero();
    ragCleanDeferAtZero();
    nowMs = 0xfffffc00u;
    CHECK(!DissGlowModel() && lookups == 4);
    nowMs += 1999u;
    CHECK(!DissGlowModel() && lookups == 4);
    ++nowMs;
    CHECK(DissGlowModel() == g_dissModelInfo && lookups == 5);
    CHECK(DissGlowModel() == g_dissModelInfo && lookups == 5);
    puts("Dissolve queue timing and target identity OK");
}
"""


if __name__ == "__main__":
    path = CORE / "clientux/system/skeeto_corpse_dissolve_effects.cpp"
    effects = path.read_text(encoding="utf-8-sig")
    logic = effects[effects.index("struct DissActive {"):effects.index("static void* (__cdecl* g_dissAlloc)")]
    logic += effects[effects.index("static const void* g_dissGlow ="):effects.index("void DissLog(")]
    for name in ("DissRemember", "DissRecentHit", "DissTargetBusy", "DissEffectsActiveCount",
                 "DissEffectsCommonCount", "DissEffectsHoldPlayer", "DissEffectsHoldRagdoll", "DissGlowModel",
                 "DissRestoreTarget", "DissHideTarget", "DissEffectsPump", "DissEffectsDrop", "DissEffectsShutdown"):
        logic += block(effects, rf"^(?:static )?(?:const void\*|bool|void|int) {name}\([^;]*?\) \{{", label=path) + "\n"
    # Substitute only native effect creation. Keep production identity guards,
    # slot registration, render snapshots, retirement and shutdown.
    apply = block(effects, r"^bool DissApply\(", label=path)
    logic += apply[:apply.index("const void* glow =")] + r"""
    CHECK(target && EntGet(targetIndex) == target && count < 16);
    const void* glow = nullptr;
    const int ms = 550;
    void* fx = &liveFx[count];
    liveFx[count] = true;
    emitted[count++] = target;
    """ + apply[apply.index("if (g_dissActiveN >= kDissActiveMax)"):]
    common = (CORE / "clientux/system/skeeto_corpse_common.cpp").read_text(encoding="utf-8-sig")
    checks = TEST.replace("// @ragdoll_classes", block(common, r"^bool ClientUxIsPlayerPawnClass\(")
                          + "\n" + common[common.index("bool ClientUxIsClientRagdollClass("):])
    with tempfile.TemporaryDirectory(prefix="skeeto-dissolve-") as tmp:
        compile_run(checks.replace("// @production_effects", logic), Path(tmp))
