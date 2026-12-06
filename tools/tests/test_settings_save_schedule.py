"""Deterministic deadline tests for the production deferred settings latch."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import compile_run


FIXTURE = r"""
#include <Windows.h>
#include <cassert>

static DWORD now=0;
static int sampled=0;
static DWORD TestTick() { ++sampled; return now; }
#define GetTickCount TestTick
#include "settings/skeeto_settings_file_save.cpp"
#undef GetTickCount

void Log(const char*, ...) {}

int main() {
    assert(!ConsumeDeferredSettingsSaveIfDue() && sampled==0);

    // Later requests can extend or shorten the wait; the latest always wins.
    RequestDeferredSettingsSave(100+400);
    RequestDeferredSettingsSave(200+800);
    now=500;
    assert(!ConsumeDeferredSettingsSaveIfDue());
    RequestDeferredSettingsSave(500);
    assert(ConsumeDeferredSettingsSaveIfDue());

    // The caller may fail to save after consumption; no implicit retry.
    assert(!ConsumeDeferredSettingsSaveIfDue());
    RequestDeferredSettingsSave(500+400);
    now=899;
    assert(!ConsumeDeferredSettingsSaveIfDue());
    now=900;
    assert(ConsumeDeferredSettingsSaveIfDue());
    assert(!ConsumeDeferredSettingsSaveIfDue());

    // Zero is a legitimate absolute deadline after 32-bit rollover.
    now=0xFFFFFFF0u;
    RequestDeferredSettingsSave(now+16u);
    assert(!ConsumeDeferredSettingsSaveIfDue());
    now=0xFFFFFFFFu;
    assert(!ConsumeDeferredSettingsSaveIfDue());
    now=0;
    assert(ConsumeDeferredSettingsSaveIfDue());
    assert(!ConsumeDeferredSettingsSaveIfDue());
}
"""


def main():
    with tempfile.TemporaryDirectory(prefix="skeeto-settings-schedule-") as temp:
        compile_run(FIXTURE, Path(temp))
    print("Deferred settings deadlines, tick wrap and one-shot consumption passed")


if __name__ == "__main__":
    main()
