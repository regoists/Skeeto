#include <Windows.h>
#include <cassert>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <initializer_list>
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_memread.h"
#include "shared/skeeto_fcvar_bits.h"

struct FakeVar {
    char header[0x14]{};
    int flags = kFCvarReplicated;
    void* secondary = nullptr;
    FakeVar* parent = this;
    const char* defaultValue = nullptr;
    const char* text = nullptr;
    int capacity = 0;
    float number = 0;
    int integer = 0;

    void Set(const char* value) {
        text = value;
        capacity = value ? static_cast<int>(strlen(value) + 1) : 0;
    }
};
static_assert(offsetof(FakeVar, parent) == 0x1c && offsetof(FakeVar, text) == 0x24);
static_assert(offsetof(FakeVar, capacity) == 0x28 && offsetof(FakeVar, integer) == 0x30);

static int first, second;
static FakeVar mode, difficulty;
static void* liveMode = &mode;
static void* liveDifficulty = &difficulty;
static unsigned modeFinds, difficultyFinds, execChecks, pageChecks;
static bool executable = true;
void* g_cvar = &first;

static void* __fastcall Find(void* registry, void*, const char* key) {
    assert(registry == g_cvar);
    if (!strcmp(key, "mp_gamemode")) {
        ++modeFinds;
        return liveMode;
    }
    assert(!strcmp(key, "z_difficulty"));
    ++difficultyFinds;
    return liveDifficulty;
}
void* VGet(void* instance, int slot) {
    assert(instance == g_cvar && slot == 12);
    return reinterpret_cast<void*>(Find);
}
bool IsExec(void* entry) { ++execChecks; return entry != nullptr && executable; }
bool IfaceAlive(void*) { return false; }
bool PtrCommitted(const void* p) { ++pageChecks; return skmem::PlausibleAddress(p); }
void Log(const char*, ...) { assert(false); }
void EngClientCmd(const char*) { assert(false); }

static DWORD tick;
#define GetTickCount() tick
#include "bus/helpers/skeeto_cvar.cpp"
#undef GetTickCount

static void CheckCurrentMode() {
    mode.defaultValue = "coop";
    for (const char* token : {"coop", "realism", "versus", "survival", "scavenge", "holdout",
                              "mutation12", "teamplay_alt", "community-1"}) {
        mode.Set(token);
        const auto sample = ReadMatchMode();
        assert(sample.Is(token));
        assert(sample.IsCampaign() == (!strcmp(token, "coop") || !strcmp(token, "realism")));
    }
    char mutableName[] = "ReALiSm";
    mode.Set(mutableName);
    const auto captured = ReadMatchMode();
    strcpy_s(mutableName, "versus");
    assert(captured.Is("realism") && ReadMatchMode().Is("versus"));
    for (const char* invalid : {static_cast<const char*>(nullptr), "", " coop", "x\ty", "mp_gamemode;bad",
                                "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdef"}) {
        mode.Set(invalid);
        assert(!ReadMatchMode().name[0]);
    }
    mode.Set("custom");
    mode.capacity = 3;
    assert(!ReadMatchMode().name[0]);
    mode.Set("coop");
    mode.flags |= 1 << 5; // protected text
    assert(!ReadMatchMode().name[0]);
    mode.flags = kFCvarReplicated;
    assert(modeFinds == 1 && pageChecks == 0);
}

static void CheckDifficulty() {
    // One failed lookup at tick zero, then the same cadence across wrap.
    difficulty.defaultValue = "Normal";
    difficulty.Set("Impossible");
    tick = 0;
    liveDifficulty = nullptr;
    assert(ReadMatchDifficulty() == MatchDifficulty::Unavailable);
    tick = 5000;
    assert(ReadMatchDifficulty() == MatchDifficulty::Unavailable && difficultyFinds == 1);
    tick = 0xffffff00u;
    assert(ReadMatchDifficulty() == MatchDifficulty::Unavailable && difficultyFinds == 2);
    liveDifficulty = &difficulty;
    tick += 5000;
    assert(ReadMatchDifficulty() == MatchDifficulty::Unavailable && difficultyFinds == 2);
    ++tick;
    assert(ReadMatchDifficulty() == MatchDifficulty::Expert);
    difficulty.Set("eaSY");
    assert(ReadMatchDifficulty() == MatchDifficulty::Easy);
    difficulty.Set("NORMAL");
    assert(ReadMatchDifficulty() == MatchDifficulty::Normal);
    difficulty.Set("Hard");
    assert(ReadMatchDifficulty() == MatchDifficulty::Hard);
    difficulty.Set("Unknown");
    assert(ReadMatchDifficulty() == MatchDifficulty::Unavailable);
    assert(difficultyFinds == 3);

    // The linked registration cannot manufacture replication on the root.
    FakeVar root;
    root.Set("easy");
    difficulty.parent = &root;
    difficulty.Set("hard");
    assert(ReadMatchDifficulty() == MatchDifficulty::Easy);
    root.flags = 0;
    assert(ReadMatchDifficulty() == MatchDifficulty::Unavailable);
    root.flags = kFCvarReplicated;
    difficulty.flags |= 1 << 12;
    assert(ReadMatchDifficulty() == MatchDifficulty::Unavailable);
    difficulty.flags = kFCvarReplicated;
    assert(ReadMatchDifficulty() == MatchDifficulty::Easy && difficultyFinds == 3);
    difficulty.parent = &difficulty;
}

static void CheckBoundaries() {
    auto* bytes = static_cast<char*>(VirtualAlloc(nullptr, 8192, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    assert(bytes);
    DWORD access;
    assert(VirtualProtect(bytes + 4096, 4096, PAGE_NOACCESS, &access));
    // The first byte is readable but the full field or string is not.
    bytes[4095] = 'N';
    g_cvar = &second;
    difficulty.text = bytes + 4095;
    difficulty.capacity = 7;
    assert(ReadMatchDifficulty() == MatchDifficulty::Unavailable);
    liveMode = bytes + 4096 - offsetof(FakeVar, parent) - 2;
    assert(!ReadMatchMode().name[0]);
    liveMode = &mode;
    mode.parent = nullptr;
    assert(!ReadMatchMode().name[0]);
    mode.parent = &difficulty;
    difficulty.parent = &mode;
    assert(!ReadMatchMode().name[0]);
    mode.parent = &mode;
    difficulty.parent = &difficulty;
    mode.Set("versus");
    assert(ReadMatchMode().Is("versus"));
    assert(VirtualFree(bytes, 0, MEM_RELEASE));

    g_cvar = nullptr;
    assert(!ReadMatchMode().name[0] && ReadMatchDifficulty() == MatchDifficulty::Unavailable);
    g_cvar = &first;
    executable = false;
    const unsigned before = modeFinds;
    assert(!ReadMatchMode().name[0] && !ReadMatchMode().name[0]);
    assert(before == modeFinds);
    executable = true;
    assert(ReadMatchMode().Is("versus"));
}

int main() {
    CheckCurrentMode();
    CheckDifficulty();
    CheckBoundaries();
    assert(!pageChecks);
    puts("PASS current modes, replicated difficulty, alias identity, bounded copies and lookup retries");
}
