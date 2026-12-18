"""Run the ADS transition at known render times and check HUD fade boundaries."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, block, compile_run


def run():
    actions = (CORE / "view/skeeto_weapon_actions.cpp").read_text(encoding="utf-8-sig")
    source = r"""
#include "shared/skeeto_animation_clock.h"
#include <atomic>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>

struct AdsClock {
    using time_point = std::chrono::steady_clock::time_point;
    static inline time_point instant{};
    static time_point now() { return instant; }
};
struct { bool adsToggle = false; int adsBlendMs = 200; } g_weaponActions;
bool g_menuVisible = false, g_menuParked = false;
bool MenuPageOpen() { return false; }
struct ActiveWeapon { int idx = 1; void* ent = nullptr; };
bool ReadActiveWeapon(ActiveWeapon*) { return true; }
int WeaponKind(int) { return 1; }
bool TeamHudIsGun(int) { return true; }
bool WeaponReloading(void*) { return false; }
"""
    state = actions[actions.index("std::atomic<bool> g_adsKey"):actions.index("using SendWeaponAnimFn")]
    source += state.replace("using AdsClock = std::chrono::steady_clock;", "")
    for name in ("void AdsReset", "void AdsPump", "float WeaponActionsAdsBlend"):
        source += block(actions, "^" + name + r"\(") + "\n"
    source += r"""
int main() {
    using namespace std::chrono;
    for (int fps : {60, 144, 240, 360}) {
        AdsReset();
        g_adsKey = true;
        const auto first = AdsClock::time_point{} + seconds(1);
        AdsClock::instant = first;
        AdsPump(true);
        assert(WeaponActionsAdsBlend() == 0);
        for (int i=1; i<=fps/5; ++i) {
            const float before = WeaponActionsAdsBlend();
            AdsClock::instant = first + nanoseconds(1000000000LL*i/fps);
            AdsPump(true);
            const float t = 5.f*i/fps;
            assert(WeaponActionsAdsBlend() > before);
            assert(std::abs(WeaponActionsAdsBlend()-t*t*(3-2*t)) < .00001f);
        }
        AdsClock::instant = first + milliseconds(200);
        AdsPump(true);
        g_adsKey = false;
        AdsClock::instant += seconds(1);
        AdsPump(true);
        assert(std::abs(WeaponActionsAdsBlend()-.5f) < .00001f);
        AdsReset();
        assert(WeaponActionsAdsBlend() == 0);
    }
    for (unsigned duration : {2200u,4500u,5000u}) {
        assert(SkeetoNoticeAlpha(0,duration)==0);
        assert(SkeetoNoticeAlpha(50,duration)==127);
        assert(SkeetoNoticeAlpha(100,duration)==255);
        assert(SkeetoNoticeAlpha(duration-450,duration)==255);
        assert(SkeetoNoticeAlpha(duration-225,duration)==127);
        assert(SkeetoNoticeAlpha(duration,duration)==0);
        assert(SkeetoNoticeAlpha(duration+1,duration)==0);
    }
    puts("PASS ADS at 60/144/240/360 Hz, gap and reset, HUD notice fades");
}
"""
    with TemporaryDirectory(prefix="skeeto-animation-") as folder:
        compile_run(source, Path(folder))


if __name__ == "__main__":
    run()
