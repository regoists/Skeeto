import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, compile_cpp, check_fixture, write_cpp

PROGRAM = r'''
#include "hud/satellite/skeeto_instrument_layout.h"
#include <cassert>

int main() {
    using namespace instrument;
    constexpr Area main{26, 10, 73, 62};
    constexpr Area unit{76, 10, 92, 62};
    Size s{260, 52};
    s = Fit(s, main, 104, 37);
    s = Fit(s, unit, 28, 16);
    assert(Px(s.w, main.right) - Px(s.w, main.left) >= 104);
    assert(Px(s.h, main.bottom) - Px(s.h, main.top) >= 37);
    assert(Px(s.w, unit.left) > Px(s.w, main.right));
    assert(CenterY(10, s, main, 37) >= 10 + Px(s.h, main.top));

    constexpr Area timer{15, 30, 85, 81};
    const auto shortRead = Fit({220, 54}, timer, 132, 30);
    const auto longRead = Fit({220, 54}, timer, 132, 30);
    assert(shortRead.w == longRead.w && shortRead.h == longRead.h);
    assert(CenterX(50, longRead, timer, 132) >= 50 + Px(longRead.w, timer.left));
}
'''
with TemporaryDirectory(prefix="skeeto-instrument-test-") as tmp:
    folder = Path(tmp)
    exe = folder / "instrument.exe"
    compile_cpp([write_cpp(folder / "fixture.cpp", PROGRAM)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
