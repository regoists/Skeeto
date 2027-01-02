// Win32 x86. Exercise the real lookup and count readers without a game process.
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/skeeto_paint_pawn.h"
#include "bus/skeeto_paint_snapshot.h"
#include "clientux/loading/skeeto_load_chat.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_recv_table.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "chapstats/skeeto_chapstats_model.h"

#include <cassert>
#include <cstdio>

int g_offCkptZombieKills = 0;
int g_offCkptHeadshots = 0, g_offCkptIncaps = 4, g_offCkptDeaths = 8, g_offCkptReviveOther = 12;
int g_offCheckpointDamageToTank = 16, g_offCheckpointDamageToWitch = 20;

static int list, network;
struct LocalEntity { unsigned life; int team, observer; };
static LocalEntity pawn{};
static void* currentPawn = &pawn;
static int localQueries, pawnQueries, chatPumps;
int g_offLifeState = offsetof(LocalEntity, life);
int g_offTeam = offsetof(LocalEntity, team);
int g_offObserverMode = offsetof(LocalEntity, observer);
static bool connected, inGame, loading;
static int local;
void* g_engine = &list;
bool EngConnected() { assert(g_engine); return connected; }
bool EngInGame() { assert(g_engine); return inGame; }
bool EngDrawingLoading() { return loading; }
int EngLocal() { ++localQueries; return local; }
void LoadChatTimePump(bool load, bool play, bool session) {
    ++chatPumps;
    assert(load == loading && play == (g_engine && inGame) && session == (g_engine && connected));
    assert(g_paintConnected == session && g_paintInGame == (play && !load) && g_paintLoading == load);
}

void* g_entlist = &list;
static void* net = &network;
static ClientClass type{};
static ClientClass* result = &type;
static int queries, classCalls, dormantCalls;
static bool classFault, dormantFault, dormant;

static void* __fastcall Network(void* self, void*, int index) {
    assert(self == &list && index == 17);
    ++queries;
    return net;
}
static void* __fastcall Pawn(void* self, void*, int index) {
    assert(self == &list && index == 17);
    ++pawnQueries;
    return currentPawn;
}
static int __fastcall Highest(void* self, void*) {
    assert(self == &list);
    return 129;
}
static ClientClass* __fastcall Class(void* self, void*) {
    assert(self == &network);
    ++classCalls;
    if (classFault) RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
    return result;
}
static bool __fastcall Dormant(void* self, void*) {
    assert(self == &network);
    ++dormantCalls;
    if (dormantFault) RaiseException(EXCEPTION_ACCESS_VIOLATION, 0, 0, nullptr);
    return dormant;
}

static void* classMethod = (void*)Class;
static void* dormantMethod = (void*)Dormant;
bool IfaceAlive(void* instance) { return instance == &network; }
bool IsExec(void* fn) { return fn == (void*)Class || fn == (void*)Dormant; }
bool PtrCommitted(const void* address) { return skmem::Probe(address); }
void* VGet(void* instance, int slot) {
    if (instance == &list) {
        if (slot == 0) return (void*)Network;
        if (slot == 3) return (void*)Pawn;
        if (slot == 6) return (void*)Highest;
    }
    if (instance == &network) {
        if (slot == 1) return classMethod;
        if (slot == 7) return dormantMethod;
    }
    assert(false);
    return nullptr;
}

static void Networkables() {
    assert(EntHighestIndex() == 129 && EntGet(17) == &pawn);
    assert(!EntNetClassName(0) && !EntClientClass(2048) && queries == 0);
    type.name = "C_Witch";
    assert(EntNetClassName(17) == type.name && queries == 1 && classCalls == 1);
    assert(IsCommonInfectedClass(type.name) && IsWitchClass(type.name));
    assert(IsCommonInfectedClass("infected") && !IsWitchClass("infected"));
    assert(!IsCommonInfectedClass("SurvivorBot") && !IsWitchClass(nullptr));
    assert(!EntNetDormant(17) && dormantCalls == 1);
    dormant = true;
    assert(EntNetDormant(17) && dormantCalls == 2);
    classFault = dormantFault = true;
    assert(!EntNetClassName(17) && EntNetDormant(17));
    classFault = dormantFault = false;
    classMethod = dormantMethod = &pawn;
    assert(!EntClientClass(17) && !EntNetDormant(17));
    assert(classCalls == 2 && dormantCalls == 3);
    classMethod = (void*)Class;
    result = nullptr;
    assert(!EntNetClassName(17));
    net = nullptr;
    assert(!EntClientClass(17) && EntNetDormant(17));
    net = &network;
}

static void PaintSamples() {
    static_assert(std::is_const_v<std::remove_reference_t<decltype(g_paintPawn)>>);
    assert(!g_paintPawn.index && !g_paintPawn.IsActiveSurvivor());
    connected = inGame = true;
    local = 17;
    pawn = {0xff00, 2, 0}; // The life state occupies only the low byte.
    localQueries = pawnQueries = chatPumps = 0;
    PaintCacheLocalPawn();
    assert(g_paintPawn.index == 17 && g_paintPawn.IsActiveSurvivor());
    pawn.observer = 4; PaintCacheLocalPawn();
    assert(!g_paintPawn.IsActiveSurvivor() && g_paintPawn.observerMode == 4);
    pawn = {0, 1, 0}; PaintCacheLocalPawn();
    assert(!g_paintPawn.IsActiveSurvivor() && g_paintPawn.team == 1);
    pawn = {1, 2, 0}; PaintCacheLocalPawn();
    assert(!g_paintPawn.IsActiveSurvivor() && g_paintPawn.lifeState == 1);
    pawn.life = 0;
    g_offTeam = -1; PaintCacheLocalPawn();
    assert(g_paintPawn.lifeState == 0 && g_paintPawn.team == -1 && !g_paintPawn.IsActiveSurvivor());
    g_offTeam = offsetof(LocalEntity, team);
    currentPawn = nullptr; PaintCacheLocalPawn();
    assert(g_paintPawn.index == 17 && g_paintPawn.lifeState == -1 && g_paintPawn.observerMode == -1);
    currentPawn = &pawn;
    local = 0; PaintCacheLocalPawn();
    assert(!g_paintPawn.index && !g_paintPawn.IsActiveSurvivor());
    local = 17; PaintCacheLocalPawn();
    assert(g_paintPawn.IsActiveSurvivor());
    loading = true; PaintCacheLocalPawn();
    assert(!g_paintPawn.index && g_paintPawn.lifeState == -1 && g_paintPawn.team == -1);
    loading = inGame = connected = false; PaintCacheLocalPawn();
    g_engine = nullptr; PaintCacheLocalPawn();
    assert(chatPumps == 11 && localQueries == 8 && pawnQueries == 7);
}

static void Fields() {
    int values[kCkptZkN] = {1, 2, 3, 4, 5, 6, 7, 8, 1000000};
    int counts[kCkptZkN]{};
    assert(CkptZombieKillsReady() && CkptReadZombieKills(values, counts));
    assert(!std::memcmp(counts, values, sizeof(counts)));
    ChapStatsRec record{};
    record.st[kCsHs] = 3;
    ChapStatsApplyCheckpointFields(record, values);
    assert(record.st[kCsHs] == 3 && record.st[kCsIncap] == 2 && record.st[kCsDeath] == 3);
    assert(record.st[kCsRevive] == 4 && record.st[kCsTankDmg] == 5 && record.st[kCsWitchDmg] == 6);
    for (auto& value : values) {
        const int saved = value;
        value = -1;
        assert(!CkptReadZombieKills(values, counts));
        value = 1000001;
        assert(!CkptReadZombieKills(values, counts));
        value = saved;
        assert(!std::memcmp(values, counts, sizeof(values)));
    }
    g_offCkptZombieKills = skmem::kEntFieldMaxOff + 1;
    assert(!CkptZombieKillsReady() && !CkptReadZombieKills(values, counts));
    assert(EntReadIntOr(values, 4, -1) == 2 && EntReadIntOr(values, -1, -1) == -1);

    // The first byte is readable, but the field or the end of the sample isn't.
    SYSTEM_INFO info{};
    GetSystemInfo(&info);
    const auto size = info.dwPageSize;
    auto mem = (BYTE*)VirtualAlloc(nullptr, 2 * size, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    assert(mem);
    auto end = mem + size;
    DWORD old;
    assert(VirtualProtect(end, size, PAGE_NOACCESS, &old));
    g_offCkptZombieKills = 0;
    assert(EntReadable(end - 1) && EntReadIntOr(end - 1, 0, -8) == -8);
    assert(!CkptReadZombieKills(end - 16, counts));
    assert(!std::memcmp(values, counts, sizeof(values)));
    ChapStatsApplyCheckpointFields(record, end - 1);
    assert(record.st[kCsHs] == 3 && record.st[kCsIncap] == 2 && record.st[kCsDeath] == 3);
    result = (ClientClass*)(end - offsetof(ClientClass, name));
    assert(EntClientClass(17) == result && !EntNetClassName(17));
    assert(VirtualFree(mem, 0, MEM_RELEASE));
}

int main() {
    Networkables();
    PaintSamples();
    Fields();
    assert(!skmem::g_queries.load());
    std::puts("PASS entity list, class dispatch, dormancy, Paint observations, complete field reads and checkpoint samples");
}
