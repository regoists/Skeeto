"""Verify native-style identity matching without a game or live entities."""
import _fixture_paths
import tempfile
from pathlib import Path

from skeeto_core_paths import locate
from test_support.harness import compile_run, require_block

PREFIX = r"""
#include <cassert>
#include <cstdio>
static int nativeCalls, indexCalls, refCalls;
static bool paint = true, nativeReady, refReadable = true;
struct Entity { unsigned long handle; } current{0x6005};
bool HandleLookupOnPaintThread() { return paint; }
bool HandleLookupUsable() { return nativeReady; }
void* EntFromHandleSlot(int h) {
    ++nativeCalls;
    return static_cast<unsigned long>(h) == current.handle ? &current : nullptr;
}
void* EntGet(int i) { ++indexCalls; return i == 5 ? &current : nullptr; }
bool EntReadable(void* entity) { return entity == &current; }
const unsigned long* __fastcall GetRef(void* entity, void*) {
    ++refCalls;
    return &static_cast<Entity*>(entity)->handle;
}
void* VGet(void* entity, int slot) {
    assert(entity == &current && slot == 2);
    return reinterpret_cast<void*>(&GetRef);
}
bool IsExec(void* fn) { return fn != nullptr; }
bool EntRead(const unsigned long* value, int off, int* out) {
    assert(off == 0);
    if (!refReadable) return false;
    *out = *value;
    return true;
}
"""

CHECKS = r"""
int main() {
    assert(!EntFromHandleStrict(0) && !EntFromHandleStrict(-1));
    assert(!EntFromHandleStrict(0x6800) && !EntFromHandleStrict(0x6000));
    paint = false;
    assert(!EntFromHandleStrict(0x6005));
    assert(!indexCalls && !nativeCalls && !refCalls);

    paint = true;
    nativeReady = true;
    assert(EntFromHandleStrict(0x6005) == &current);
    assert(!EntFromHandleStrict(0x5005));
    assert(nativeCalls == 2 && !indexCalls && !refCalls);

    nativeReady = false;
    assert(EntFromHandleStrict(0x6005) == &current);
    assert(!EntFromHandleStrict(0x5005));
    assert(!EntFromHandleStrict(0x6004));
    assert(indexCalls == 3 && nativeCalls == 2 && refCalls == 2);
    refReadable = false;
    assert(!EntFromHandleStrict(0x6005));
    std::puts("PASS strict handle resolution: thread, invalid entry, live serial, reused slot and unreadable identity");
}
"""

if __name__ == "__main__":
    source = locate("skeeto_entity_handle.cpp")
    production = require_block(source, r"^int EntGetRefHandle\(") + "\n"
    production += require_block(source, r"^void\* EntFromHandleStrict\(")
    with tempfile.TemporaryDirectory(prefix="skeeto-entity-handle-") as temp:
        compile_run(PREFIX + production + CHECKS, Path(temp))
