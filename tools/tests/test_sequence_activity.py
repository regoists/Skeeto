"""Exercise the real x86 sequence reader and its four classification policies."""
import _fixture_paths  # noqa: F401
from pathlib import Path
import tempfile

from test_support.harness import CPP17, CORE, block, check_fixture, compile_cpp, write_cpp


def policies():
    def source(path):
        return (CORE / path).read_text(encoding="utf-8-sig")

    stagger = source("clientux/combat/skeeto_stagger_hud.cpp")
    tank = source("clientux/system/skeeto_tank_predict.cpp")
    rock = source("hud/world/skeeto_tank_rock_notice.cpp")
    reach = source("view/skeeto_xhair_runtime.cpp")
    return "\n".join((
        block(stagger, r"^static bool StaggerHudAnimSample\("),
        block(tank, r"^static void WorldTankPredictLearnAct\("),
        block(tank, r"^static bool WorldTankPredictActKnown\("),
        block(tank, r"^static bool WorldTankPredictIsPunchSeq\("),
        block(tank, r"^static bool WorldTankPredictIsThrowSeq\("),
        block(tank, r"^static int WorldTankPredictClassify\("),
        block(rock, r"^static int TankRockKindFromSeq\("),
        block(rock, r"^static int TankRockNoticeKindFromAnim\("),
        reach[reach.index("struct ReachSeqInfo {"):reach.index("static void ReachCopyName(")],
        "static bool ReachAnimFillSeqInfo(void*, const uint8_t*, void*, int, ReachSeqInfo*) { return false; }",
        block(reach, r"^static int ReachAnimPhaseFromActId\("),
        block(reach, r"^static bool ReachAnimSeqInfo\("),
    ))


FIXTURE = r"""
#include "bus/engine/skeeto_sequence_activity.h"
#include "bus/helpers/skeeto_memread.h"
#include <Windows.h>
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <string>

static int scans, execChecks, calls, resolutions, faults;
static int hits = 1, lastSequence = -1;
static bool executable = true, failCall, metadata;
static uint8_t body[96]{};
struct Entity {
    int sequence;
    float cycle;
    int activity;
    void* header;

    int Query(int seq) {
        assert(seq >= 0 && seq <= 4096);
        ++calls;
        lastSequence = seq;
        if (failCall) RaiseException(0xe0123456, 0, 0, nullptr);
        return activity;
    }
};

int CountPat(const char* module, const char* pattern, uintptr_t* out, int capacity) {
    assert(!strcmp(module, "client.dll") && pattern && *pattern && capacity == 2);
    ++scans;
    auto method = &Entity::Query;
    static_assert(sizeof(method) == sizeof(*out));
    memcpy(out, &method, sizeof(method));
    if (metadata) *out = reinterpret_cast<uintptr_t>(body); // Only read by metadata tests.
    return hits;
}
bool IsExec(void* value) { ++execChecks; return value && executable; }
bool PtrCommitted(const void* value) { return value != nullptr; }
void Log(const char* format, ...) {
    if (strstr(format, "resolver hits")) ++resolutions;
    if (strstr(format, "call fault")) ++faults;
}

static int g_offAnimSequence = offsetof(Entity, sequence);
static int g_offAnimCycle = offsetof(Entity, cycle);
static int g_reachHdrOff = offsetof(Entity, header);
static int g_tankRockActByKind[4]{};
static constexpr int kWorldTankPredictPunchActCap = 8, kWorldTankPredictThrowActCap = 8;
static int g_wtpPunchActs[kWorldTankPredictPunchActCap]{}, g_wtpPunchActN;
static int g_wtpThrowActs[kWorldTankPredictThrowActCap]{}, g_wtpThrowActN;
PRODUCTION_POLICIES

int main(int argc, char** argv) {
    assert(argc == 2);
    const std::string mode = argv[1];
    using namespace sequence_activity;
    int studio[96]{0x54534449, 48, 123};
    void* header[]{studio, nullptr, nullptr};
    Entity e{33, .5f, 621, header};
    int act = -1;
    float fraction = -1.f;
    auto shove = [&] { return StaggerHudAnimSample(&e, fraction); };
    ReachSeqInfo info{};

    // No eager scan when client property binding did not complete.
    assert(!Available() && !shove() && !Read(&e, 0).id && !scans && !calls);
    if (mode == "header" || mode == "bad-header") {
        metadata = true;
        body[0x18] = 0x83;
        body[0x19] = 0xbe;
        const int value = mode == "header" ? 0x280 : 0x3001;
        memcpy(body + 0x1a, &value, sizeof(value));
        const int cached = StudioHeaderOffset();
        assert(cached == (mode == "header" ? value : -1));
        const int changed = 0x290;
        memcpy(body + 0x1a, &changed, sizeof(changed));
        assert(StudioHeaderOffset() == cached && !FindSequenceDescriptor());
        assert(scans == 1 && resolutions == 1 && !calls);
        return 0;
    }
    if (mode == "absent") hits = 0;
    if (mode == "ambiguous") hits = 2;
    if (mode == "denied") executable = false;
    ResolveOnce();
    ResolveOnce();
    assert(scans == 1 && resolutions == 1 && execChecks == (hits == 1));
    if (hits != 1 || !executable) {
        hits = 1;
        executable = true;
        ResolveOnce();
        assert(!Available() && !shove() && !FindSequenceDescriptor());
        assert(WorldTankPredictClassify(&e, 33, &act) == 1 && act == 0);
        assert(TankRockNoticeKindFromAnim(&e, 51) == 3);
        assert(!calls && scans == 1 && !faults);
        return 0;
    }

    assert(Available());
    assert(!Read(nullptr, 0).id && !Read(&e, -1).id && !Read(&e, 4097).id && !calls);
    if (mode == "normal") {
        assert(Read(&e, 0).id == 621 && Read(&e, 4096).id == 621);
        assert(shove() && lastSequence == 33 && fraction == .5f);
        e.activity = 643;
        e.cycle = 1.1f;
        assert(shove() && fraction == 0.f);
        e.activity = 644;
        assert(!shove());
        const int before = calls;
        e.cycle = 2.f;
        assert(!shove() && calls == before);
        e.activity = -1;
        assert(Read(&e, 0).id == -1 && Available());
        assert(WorldTankPredictClassify(&e, 35, &act) == 1 && act == 0);
        assert(TankRockNoticeKindFromAnim(&e, 49) == 1 && !g_tankRockActByKind[1]);
        e.activity = 810;
        assert(WorldTankPredictClassify(&e, 35, &act) == 1 && act == 810);
        assert(WorldTankPredictClassify(&e, 90, &act) == 1);
        e.activity = 820;
        assert(WorldTankPredictClassify(&e, 48, &act) == 2);
        assert(WorldTankPredictClassify(&e, 90, &act) == 2);
        assert(TankRockNoticeKindFromAnim(&e, 50) == 2);
        assert(TankRockNoticeKindFromAnim(&e, 90) == 2);
        assert(ReachAnimSeqInfo(&e, 42, &info) && info.phase == 1 && !strcmp(info.act, "id:820"));
        const int warm = calls;
        assert(ReachAnimSeqInfo(&e, 42, &info) && calls == warm);
        assert(scans == 1 && resolutions == 1 && !faults);
        return 0;
    }

    failCall = true;
    if (mode == "shove") assert(!shove() && lastSequence == 33 && fraction == -1.f);
    else if (mode == "tank") assert(WorldTankPredictClassify(&e, 33, &act) == 1 && !act);
    else if (mode == "rock") assert(TankRockNoticeKindFromAnim(&e, 49) == 1);
    else if (mode == "reach") assert(ReachAnimSeqInfo(&e, 42, &info) && !info.phase);
    else assert(false);
    assert(!Available() && calls == 1 && faults == (mode == "shove"));
    failCall = false;
    ResolveOnce();
    assert(!shove() && !Read(&e, 1).fault && !Read(&e, 1).id);
    assert(WorldTankPredictClassify(&e, 90, &act) == 0 && !act);
    assert(!TankRockNoticeKindFromAnim(&e, 90));
    assert(StudioHeaderOffset() == -1 && !FindSequenceDescriptor());
    assert(!Available() && calls == 1 && scans == 1 && resolutions == 1 && faults == (mode == "shove"));
}
"""


def main():
    with tempfile.TemporaryDirectory(prefix="skeeto-activity-") as temp:
        work = Path(temp)
        cpp = write_cpp(work / "fixture.cpp", FIXTURE.replace("PRODUCTION_POLICIES", policies()))
        exe = work / "activity.exe"
        compile_cpp([cpp, CORE / "bus/engine/skeeto_sequence_activity.cpp"], exe,
                    flags=(*CPP17, "/O2", "/Oy-"), includes=[CORE])
        # A fresh process per mode preserves the production one-shot lifetime.
        for mode in ("normal", "absent", "ambiguous", "denied", "header", "bad-header",
                     "shove", "tank", "rock", "reach"):
            check_fixture(exe, mode, timeout=10)
    with tempfile.TemporaryDirectory(prefix="skeeto-stagger-") as temp:
        exe = Path(temp) / "stagger.exe"
        compile_cpp([Path(__file__).with_name("stagger_hud.cpp"),
                     CORE / "settings/skeeto_settings_registry.cpp",
                     CORE / "settings/skeeto_settings_fields.cpp"],
                    exe, flags=(*CPP17, "/O2", "/Oy-"), includes=[CORE])
        check_fixture(exe)
    print("PASS sequence resolution, four consumer policies, fault isolation and stagger lifetime")


if __name__ == "__main__":
    main()
