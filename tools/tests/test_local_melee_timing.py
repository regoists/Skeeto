"""Exercise the listen-server melee cooldown policy without loading the engine."""
import _fixture_paths
import tempfile
from pathlib import Path

from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp


src = CORE / "clientux/listen/skeeto_listen_local.cpp"
source = src.read_text(encoding="utf-8-sig")


def fn(name):
    return block(source, rf"^static [^\n]+ {name}\(", label=src)


fixture = r'''
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>

static std::atomic_bool g_localMeleeHookActive{true};
static constexpr int kServerMeleeNextPrimary = 0;
static float weapon[] = {0.f, 1.4f};
static float now = 100.f;
static const char* stem = "frying_pan";
static int writes = 0;
static int weaponIndex = 12;

template<class T> static bool EntRead(void* ent, int offset, T* out) {
    if (!ent) return false;
    std::memcpy(out, static_cast<uint8_t*>(ent) + offset, sizeof(T));
    return true;
}
static float LocalMeleeServerCurTime() { return now; }
static int LocalMeleeServerEntIndex(void*) { return weaponIndex; }
static void TeamHudFillMeleeStem(int, char* out, int size) {
    sprintf_s(out, size, "%s", stem);
}
static void LocalMeleeServerWriteFloat(void* ent, int offset, float value) {
    ++writes;
    std::memcpy(static_cast<uint8_t*>(ent) + offset, &value, sizeof(value));
}
'''
fixture += fn("LocalMeleeStockPrimaryLimit") + "\n"
fixture += fn("LocalMeleeFixAfterSwing") + r'''
static void expect(bool condition, const char* label) {
    if (!condition) { std::fprintf(stderr, "FAIL: %s\n", label); std::exit(1); }
}

int main() {
    weapon[0] = now + 1.0f;
    LocalMeleeFixAfterSwing(weapon, true);
    expect(writes == 0 && weapon[0] == 101.f, "preserve stock pan's slower swing");

    weapon[0] = now + 1.5f;
    LocalMeleeFixAfterSwing(weapon, true);
    expect(writes == 1 && weapon[0] == 101.f, "limit stretched pan to stock upper bound");
    expect(weapon[1] == 1.4f, "don't rewrite playback");

    stem = "katana";
    weapon[0] = now + 0.725f;
    LocalMeleeFixAfterSwing(weapon, true);
    expect(writes == 1, "preserve shorter stock variants");
    weapon[0] = now + 1.5f;
    LocalMeleeFixAfterSwing(weapon, true);
    expect(writes == 2 && std::fabs(weapon[0] - now - 29.f / 35.f) < 0.0001f,
           "use katana's stock upper bound, not the pan's");

    stem = "custom_weapon";
    weapon[0] = now + 1.5f;
    LocalMeleeFixAfterSwing(weapon, true);
    expect(writes == 2, "do not guess the cooldown of an unrecognized weapon");

    stem = "frying_pan";
    weaponIndex = 0;
    LocalMeleeFixAfterSwing(weapon, true);
    expect(writes == 2, "skip an unresolved weapon entity");
    weaponIndex = 12;
    now = 0.f;
    LocalMeleeFixAfterSwing(weapon, true);
    expect(writes == 2, "skip when server time is unavailable");
    now = 100.f;
    LocalMeleeFixAfterSwing(weapon, false);
    expect(writes == 2, "leave secondary attack unchanged");
    g_localMeleeHookActive = false;
    LocalMeleeFixAfterSwing(weapon, true);
    expect(writes == 2, "leave disabled feature untouched");
    std::puts("Local melee cooldown policy passed");
}
'''

with tempfile.TemporaryDirectory(prefix="skeeto_melee_timing_") as temp:
    root = Path(temp)
    exe = root / "melee_timing.exe"
    compile_cpp([write_cpp(root / "melee_timing.cpp", fixture)], exe, flags=CPP17)
    check_fixture(exe)
