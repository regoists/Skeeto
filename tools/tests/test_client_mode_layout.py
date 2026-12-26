"""Run the production ClientMode checks on synthetic, non-executable x86 images."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CORE, compile_run


SOURCE = r'''
#include "view/skeeto_client_mode_layout.h"
#include "view/skeeto_tps_aim.h"
#include <cassert>
#include <initializer_list>
#include <vector>

using client_mode_layout::Layout;
static_assert(sizeof(void*) == 4);

// Keep the machine-code fixtures independent of the resolver's search patterns.
// Addresses refer to this data buffer. No instruction in it is executed.
struct Image {
    std::vector<uint8_t> bytes;
    IMAGE_NT_HEADERS32& nt;
    const DWORD body, move, view, vm, getter, cell;

    void put(DWORD at, std::initializer_list<uint8_t> data) {
        memcpy(bytes.data()+at, data.begin(), data.size());
    }
    void word(DWORD at, DWORD value) { memcpy(bytes.data()+at, &value, 4); }
    void call(DWORD at, DWORD to) {
        bytes[at] = 0xe8;
        word(at+1, to-(at+5));
    }
    void primary(DWORD rva) { word(getter+19, DWORD(uintptr_t(bytes.data()))+rva); }

    explicit Image(int shift=0)
        : bytes(0x300000), nt(*reinterpret_cast<IMAGE_NT_HEADERS32*>(bytes.data()+0x100)),
          body(0xc2da0-shift), move(0x1341f3+shift), view(0x1baa7f-shift),
          vm(0x1bbc83+shift), getter(0x228300+shift), cell(0x285000+shift) {
        auto* dos = reinterpret_cast<IMAGE_DOS_HEADER*>(bytes.data());
        dos->e_magic = IMAGE_DOS_SIGNATURE;
        dos->e_lfanew = 0x100;
        nt.Signature = IMAGE_NT_SIGNATURE;
        nt.FileHeader.Machine = IMAGE_FILE_MACHINE_I386;
        nt.FileHeader.SizeOfOptionalHeader = sizeof(nt.OptionalHeader);
        nt.FileHeader.TimeDateStamp = 0x12345678;
        nt.OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR32_MAGIC;
        nt.OptionalHeader.BaseOfCode = 0x1000;
        nt.OptionalHeader.SizeOfCode = 0x240000-0x1000;
        nt.OptionalHeader.SizeOfImage = DWORD(bytes.size());

        put(body, {0x55,0x8b,0xec,0x6a,0xff});
        call(body+5, 0x635e0);
        put(body+10, {0x83,0xc4,0x04,0x85,0xc0,0x75,0x06,0xb0,0x01,0x5d,0xc2,0x08,0x00,
                      0x8b,0x4d,0x0c,0xd9,0x45,0x08,0x8b,0x10});
        put(getter, {0x8b,0x0d,0,0,0,0,0x8b,0x01,0x8b,0x90,0xf8,0x01,0,0,0xff,0xd2,
                     0x8b,0x04,0x85,0,0,0,0,0xc3});
        word(getter+2, DWORD(uintptr_t(bytes.data()))+0x270000);
        primary(cell);
        call(move, getter);
        put(move+5, {0xd9,0x45,0x08,0x8b,0x10,0x56,0x51,0x8b,0xc8,0xd9,0x1c,0x24,0x8b,
                     0x42,0x6c,0xff,0xd0,0x84,0xc0});
        call(view, getter);
        put(view+5, {0x8b,0x0d});
        word(view+7, DWORD(uintptr_t(bytes.data()))+0x270000);
        put(view+11, {0x8b,0x11,0x89,0x45,0xf8,0x8b,0x82,0xf8,0x01,0,0,0xff,0xd0,
                      0x69,0xc0,0xd0,0,0,0,0x8b,0x4d,0xf8,0x8b,0x11,0x8d,0x7c,0x38,0x04,
                      0x8b,0x42,0x4c,0x57,0xff,0xd0});
        call(vm, getter);
        put(vm+5, {0x8b,0x10,0x8b,0xc8,0x8b,0x42,0x78,0xff,0xd0,0x6a,0xff,0x8a,0xd8});
    }
    void duplicate(DWORD at, size_t size) {
        memcpy(bytes.data()+at+128, bytes.data()+at, size);
    }
    void check(bool input, bool camera=false, bool weapon=false) {
        Layout layout;
        assert(layout.Resolve(bytes.data()) == input);
        if (input) {
            assert(layout.getter == getter);
            assert(reinterpret_cast<uint8_t*>(layout.primary) == bytes.data()+cell);
        } else assert(!layout.primary);
        assert(layout.View() == camera);
        assert(layout.ViewModel() == weapon);
    }
};

// Keep the real resolver, Paint decision and teardown. Substitute only the
// module, OS protection/pinning and game-facing callbacks.
static uint8_t* client;
#define GetModuleHandleA(...) ::client
#define GetModuleHandleExA(...) TRUE
static bool g_optFreeCam=true, g_optFreeCamHideVm=true;
bool g_optClientTpsAim=false;
static int g_offTpsMoveType=-1;
static DWORD g_tpsAimTryAt;
static void TpsAimClear() {}
static bool IsExec(void* p) { return p!=nullptr; }
static void Log(const char*,...) {}
static void Hooked_TpsAimCreateMove() {}
static bool TpsAimSwapSlot(void** slot, void* expected, void* next) {
    if (*slot!=expected) return false;
    *slot=next;
    return true;
}
// OWNER

static void checkConsumers() {
    Image f;
    client=f.bytes.data();
    static int old,foreign;
    void* table[31]{};
    table[27]=&old;
    void** mode=table;
    f.word(f.cell,DWORD(uintptr_t(&mode)));
    ClientModeUpdate(1);
    assert(!g_checkedMove && g_offTpsMoveType<0 && CurrentClientModeInput().state==ClientModeState::Ready);
    assert(g_input.table==table && g_input.viewSupported && g_input.vmSupported);
    // Missing movement-type proxy disables only shoulder correction.
    g_optClientTpsAim=true;
    ClientModeUpdate(2);
    assert(g_checkedMove && g_offTpsMoveType<0 && TpsAimIsPrimaryMode(&mode));
    assert(CurrentClientModeInput().state==ClientModeState::Ready);
    g_optFreeCam=false;
    ClientModeUpdate(3);
    assert(table[27]==&old);
    ClientModeUpdate(4);
    assert(g_input.state==ClientModeState::Waiting && g_checkedMove && g_offTpsMoveType<0);
    TpsAimUnhook();

    // A changed camera slot must not take down valid shoulder correction.
    f.put(0x45bb0,{0x55,0x8b,0xec,0x8b,0x45,0x08,0x8a,0x48,0x04,0x8b,0x45,0x0c,0x88,0x88,0x44,0x01,0,0});
    f.bytes[f.view+41]^=4;
    g_optFreeCam=true;
    ClientModeUpdate(5);
    assert(TpsAimIsPrimaryMode(&mode) && g_offTpsMoveType==0x144);
    assert(CurrentClientModeInput().state==ClientModeState::Unsupported);
    table[27]=&foreign;
    ClientModeUpdate(6);
    assert(g_input.state==ClientModeState::Conflict && !TpsAimIsPrimaryMode(&mode));
    TpsAimUnhook();
    assert(table[27]==&foreign && g_offTpsMoveType==-1);
}

int main() {
    checkConsumers();
    Image original;
    original.check(true, true, true);
    original.nt.FileHeader.TimeDateStamp = 0;
    original.nt.OptionalHeader.SizeOfImage = 0x290000;
    original.check(true, true, true);
    Layout reused;
    assert(!reused.View() && !reused.ViewModel());
    assert(reused.Resolve(original.bytes.data()));
    original.bytes[original.getter+23] = 0;
    assert(!reused.Resolve(original.bytes.data()));
    assert(!reused.primary && !reused.View() && !reused.ViewModel());
    for (int delta : {-1024, 48, 1024}) Image(delta).check(true, true, true);
    Image(1028).check(false);

    auto reject = [](auto change) { Image f; change(f); f.check(false); };
    reject([](Image& f) { f.nt.FileHeader.Machine = IMAGE_FILE_MACHINE_AMD64; });
    reject([](Image& f) { f.nt.OptionalHeader.Magic = IMAGE_NT_OPTIONAL_HDR64_MAGIC; });
    reject([](Image& f) { f.nt.OptionalHeader.SizeOfCode = 0xffffffff; });
    reject([](Image& f) {
        f.nt.OptionalHeader.BaseOfCode = f.body+1;
        f.nt.OptionalHeader.SizeOfCode = 0x240000-(f.body+1);
    });
    reject([](Image& f) { f.call(f.body+5, 0x240000); });
    reject([](Image& f) { f.call(f.move, 0x240000-23); });
    reject([](Image& f) { f.primary(0x300000); });
    reject([](Image& f) { f.primary(0x1000); });
    reject([](Image& f) { f.primary(f.cell+1); });
    reject([](Image& f) { f.bytes[f.body] ^= 1; });
    reject([](Image& f) { f.bytes[f.body+21] = 4; }); // wrong argument cleanup
    reject([](Image& f) { f.bytes[f.move] = 0xe9; });
    reject([](Image& f) { f.bytes[f.move+19] ^= 4; });
    reject([](Image& f) { f.bytes[f.getter+23] = 0; });
    reject([](Image& f) { f.duplicate(f.body,31); f.call(f.body+128+5,0x635e0); });
    reject([](Image& f) { f.duplicate(f.move,24); f.call(f.move+128,f.getter); });

    // A changed view method cannot disable movement, and a changed weapon
    // method must not block the view. Both must refer to the same getter.
    for (bool weapon : {false,true}) {
        Image f;
        const DWORD site = weapon ? f.vm : f.view;
        const DWORD slot = site + (weapon ? 11 : 41);
        f.bytes[slot] ^= 4;
        f.check(true, weapon, !weapon);
        f.bytes[slot] ^= 4;
        f.call(site, f.getter+8);
        f.check(true, weapon, !weapon);
        f.call(site, f.getter);
        f.duplicate(site, weapon ? 18 : 45);
        f.call(site+128, f.getter);
        f.check(true, weapon, !weapon);
    }
}
'''


if __name__ == "__main__":
    cpp = (CORE / "view/skeeto_tps_aim.cpp").read_text(encoding="utf-8-sig")
    owner = "\n".join(cpp[cpp.index(begin):cpp.index(end)] for begin, end in (
        ("static std::atomic<void*> g_tpsAimOriginal", "// Native shoulder aiming"),
        ("static void TpsAimUnhook() {", "static bool ShoulderRequested() {"),
        ("static bool TpsAimMoveTypeSupported()", "const wchar_t* TpsAimStateText()"),
    ))
    with TemporaryDirectory(prefix="skeeto-client-mode-") as tmp:
        compile_run(SOURCE.replace("// OWNER", owner), Path(tmp))
    print("PASS ClientMode: x86 layout, relocation, bounds, ambiguous matches and independent view checks")
