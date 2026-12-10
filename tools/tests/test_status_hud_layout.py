import _fixture_paths
from tempfile import TemporaryDirectory
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, check_fixture, write_cpp

PROGRAM = r'''
#include "hud/satellite/skeeto_instrument_layout.h"
#include <cassert>
#include <initializer_list>
using namespace instrument;
static void Check(Area a, int textW, int textH) {
    const Size s = Fit({100, 50}, a, textW, textH);
    assert(Px(s.w, a.right) - Px(s.w, a.left) >= textW);
    assert(Px(s.h, a.bottom) - Px(s.h, a.top) >= textH);
}
int main() {
    for (int i=0; i<3; ++i) {
        assert(NetworkHeader[i].top == NetworkHeader[0].top);
        if(i) assert(NetworkHeader[i-1].right < NetworkHeader[i].left);
    }
    for (bool full : {false, true}) {
        for (int i=0; i<(full ? 3 : 2); ++i) {
            const auto left = NetworkLane(false, full, i), right = NetworkLane(true, full, i);
            assert(left.right < right.left && left.top == right.top && left.bottom == right.bottom);
            assert(left.top > NetworkHeader[0].bottom && left.bottom <= 94);
            if (i) assert(NetworkLane(true, full, i-1).bottom < right.top);
            Check(left, 145, full && !i ? 40 : 21);
        }
        const Area primary = MemoryMetric(full, 0);
        const Area dc = MemoryMetric(full, 1, 1);
        const Area ents = MemoryMetric(full, 1, 2);
        assert(primary.top < dc.top && primary.bottom <= dc.top);
        assert(dc.right < ents.left && primary.right == ents.right);
        for (int i=0; i<(full ? 6 : 2); ++i) {
            const auto area = MemoryMetric(full, i);
            assert(area.left >= 21 && area.right <= 97 && area.bottom <= 96);
            if (i) assert(MemoryMetric(full, i-1).bottom <= area.top);
            Check(area, 160, 20);
        }
    }
    assert(ElimTitle.bottom < ElimLabels.top && ElimLabels.right < ElimValues.left);
    Check(ElimLabels, 135, 8*20);
    Check(ElimValues, 95, 8*20);
}
'''
with TemporaryDirectory(prefix="skeeto-status-hud-") as tmp:
    folder = Path(tmp)
    exe = folder / "status_hud.exe"
    compile_cpp([write_cpp(folder / "fixture.cpp", PROGRAM)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
