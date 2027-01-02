"""Verify survivor temporary health uses live replicated data and native integer totals."""
import _fixture_paths
import tempfile
from pathlib import Path

from skeeto_core_paths import locate
from test_support.harness import compile_run, require_block


def main():
    netvars = locate("skeeto_netvars.cpp")
    for name, call in (
        ("skeeto_screenfade.cpp", "ClientReadTempHealth(e, hp)"),
        ("skeeto_team_roster.cpp", "ClientReadTempHealth(e, s.hp)"),
    ):
        source = locate(name).read_text(encoding="utf-8-sig")
        assert call in source, f"{name} must use the shared client read"
    tab = locate("skeeto_tab_board.cpp").read_text(encoding="utf-8-sig")
    assert "r.tempHp = dead ? 0 : s.tempHp;" in tab
    impl = require_block(netvars, r"int ClientReadTempHealth\(")
    team = locate("skeeto_team_roster.cpp")
    assert "TeamHudSampleHealthBuffer(s, e);" in team.read_text(encoding="utf-8-sig")
    sample = require_block(team, r"static void TeamHudSampleHealthBuffer\(")
    source = r"""
#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstddef>
using DWORD = unsigned long;
struct Sample { float buffer, updated; int maximum; };
struct TeamHudSlot { int hp, maxHp, tempHp; };
static int g_offMaxHealth = offsetof(Sample, maximum);
static int g_offHealthBuffer = offsetof(Sample, buffer);
static int g_offHealthBufferTime = offsetof(Sample, updated);
static float decay = 0.27f, now = 5.f;
static void* CvarFind(const char* name) {
    assert(!std::strcmp(name, "pain_pills_decay_rate"));
    return &decay;
}
static bool CvarReadPair(void* var, int*, float* out) { *out = *static_cast<float*>(var); return true; }
static bool EntRead(void* e, int off, int* out) {
    if(!e || off<0 || off>0x4000) return false;
    std::memcpy(out, (char*)e+off, sizeof(*out));
    return true;
}
static bool PtrCommitted(const void* ptr) { return ptr != nullptr; }
static DWORD GetTickCount() { return 1000; }
static float EngClientCurTime() { return now; }
""" + impl + sample + r"""
int main() {
    Sample s{10.f, 0.f}; // zero is a valid game timestamp
    assert(ClientReadTempHealth(&s, 50) == 8);
    decay = 0.f;
    now = 100.f;
    assert(ClientReadTempHealth(&s, 50) == 10);
    decay = 2.f;
    assert(ClientReadTempHealth(&s, 50) == 0);
    s = {10.f, 99.f};
    decay = 12.f;
    assert(ClientReadTempHealth(&s, 50) == 0);
    s = {10.9f, 100.f};
    assert(ClientReadTempHealth(&s, 50) == 10);
    s = {5.f, 101.f}; // same signed elapsed time as the native function
    decay = 1.f;
    assert(ClientReadTempHealth(&s, 50) == 6);
    auto check = [](int hp, int maximum, int expected, int cap) {
        Sample player{30.f, 90.f, maximum};
        TeamHudSlot slot{hp};
        TeamHudSampleHealthBuffer(slot, &player);
        assert(slot.hp == hp && slot.maxHp == cap && slot.tempHp == expected);
        assert(player.buffer == 30.f);
    };
    decay = .27f; // 27.3 temporary HP remain after ten seconds
    check(100, 100, 0, 100);
    check(80, 100, 20, 100);
    check(100, 140, 27, 140);
    check(120, 140, 20, 140);
    check(140, 140, 0, 140);
    check(150, 200, 27, 200);
    check(140, 100, 0, 100);
    check(140, 0, 27, 167);
    g_offMaxHealth = -1;
    check(100, 100, 27, 127);
    g_offHealthBufferTime = -1;
    assert(ClientReadTempHealth(&s, 50) == 5);
    g_offHealthBuffer = -1;
    assert(ClientReadTempHealth(&s, 50) == 0);
}
"""
    with tempfile.TemporaryDirectory(prefix="skeeto-temp-health-") as tmp:
        compile_run(source, Path(tmp))
    print("PASS temporary-health decay, per-survivor HUD limits, overheal and unknown limits")


if __name__ == "__main__":
    main()
