"""Check HUD notice fade boundaries at known durations."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import compile_run


def run():
    source = r"""
#include "shared/skeeto_animation_clock.h"
#include <cassert>
#include <cstdio>

int main() {
    for (unsigned duration : {2200u,4500u,5000u}) {
        assert(SkeetoNoticeAlpha(0,duration)==0);
        assert(SkeetoNoticeAlpha(50,duration)==127);
        assert(SkeetoNoticeAlpha(100,duration)==255);
        assert(SkeetoNoticeAlpha(duration-450,duration)==255);
        assert(SkeetoNoticeAlpha(duration-225,duration)==127);
        assert(SkeetoNoticeAlpha(duration,duration)==0);
        assert(SkeetoNoticeAlpha(duration+1,duration)==0);
    }
    puts("PASS HUD notice fades");
}
"""
    with TemporaryDirectory(prefix="skeeto-animation-") as folder:
        compile_run(source, Path(folder))


if __name__ == "__main__":
    run()
