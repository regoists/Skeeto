"""Verify production eye-position reads at actual readable/no-access boundaries."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CORE, CPP17, compile_cpp, write_cpp, check_fixture
import tempfile
from skeeto_core_paths import locate

ROOT = Path(__file__).resolve().parents[2]


def main():
    source = locate("skeeto_engine_helpers.cpp").read_text(encoding="utf-8")
    at = source.index("bool LocalEyePos(float* outEye, void** outViewer) {")
    end = source.index("\n}", at) + 2
    fixture = r'''
#include <Windows.h>
#include <cstdio>
#include <cstdlib>
#include "bus/helpers/skeeto_memread.h"
static void* g_entlist = (void*)1;
static void* entity = nullptr;
static int g_offOrigin = 0, g_offViewOffset = -1, local = 1;
static int EngLocal() { return local; }
static void* EntGet(int) { return entity; }
static bool EntReadable(void* p) { return skmem::Probe(p); }
static void require(bool value, const char* why) { if (!value) { fprintf(stderr, "FAIL: %s\n", why); exit(1); } }
'''
    fixture += source[at:end]
    fixture += r'''
static void* viewer = nullptr;
static int call(float* out) {
    __try { return LocalEyePos(out, &viewer) ? 1 : 0; }
    __except(EXCEPTION_EXECUTE_HANDLER) { return -1; }
}
int main() {
    auto* pages = (uint8_t*)VirtualAlloc(nullptr, 8192, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE);
    require(pages != nullptr, "fixture allocation"); DWORD old = 0;
    require(VirtualProtect(pages + 4096, 4096, PAGE_NOACCESS, &old) != FALSE, "fixture inaccessible field");
    entity = pages + 4080; const float origin[] = {1, 2, 3}; memcpy(entity, origin, sizeof(origin));
    float out[] = {90, 91, 92}; g_offOrigin = 32;
    require(call(out) == 0, "unreadable origin returns failure rather than raising an access violation");
    require(!viewer && out[0] == 90 && out[1] == 91 && out[2] == 92, "failed origin does not publish partial output");
    require(skmem::g_faults == 1, "origin failure is observable in existing memory counters");
    g_offOrigin = 0; g_offViewOffset = 32;
    require(call(out) == 0 && out[0] == 90 && out[1] == 91 && out[2] == 92, "failed view offset preserves caller output");
    require(skmem::g_faults == 2, "view-offset failure is counted");
    g_offViewOffset = -1;
    require(call(out) == 1 && out[0] == 1 && out[1] == 2 && out[2] == 65, "missing view-offset retains the established height fallback");
    entity = pages; g_offOrigin = 0; g_offViewOffset = 32;
    memcpy(entity, origin, sizeof(origin)); const float view[] = {4, 5, 6}; memcpy(pages + 32, view, sizeof(view));
    require(call(out) == 1 && viewer == entity && out[0] == 5 && out[1] == 7 && out[2] == 9, "valid origin and offset are summed");
    g_offOrigin = -1; require(call(out) == 0, "missing origin is unavailable");
    g_offOrigin = 0; entity = nullptr; require(call(out) == 0, "missing local entity is unavailable");
    local = 0; require(call(out) == 0, "disconnected local slot is unavailable");
    require(call(nullptr) == 0, "null output is rejected");
    VirtualFree(pages, 0, MEM_RELEASE);
    puts("PASS local eye: guarded fields, atomic output, valid coordinates and unchanged missing-netvar behavior");
}
'''
    with tempfile.TemporaryDirectory(prefix="skeeto-eye-") as tmp:
        folder = Path(tmp)
        cpp = write_cpp(folder / "fixture.cpp", fixture)
        exe = folder / "fixture.exe"
        compile_cpp([cpp], exe, flags=("/O2", "/MT", *CPP17), includes=[CORE])
        check_fixture(exe)

if __name__ == "__main__":
    main()
