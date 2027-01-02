"""FPB per-MOD calibration must survive failed loads/saves, and unhooking must keep chains intact."""
import _fixture_paths
from pathlib import Path
import tempfile

from test_support.harness import ROOT, block, compile_run, required_match

BOUNDARIES = r"""
#include <Windows.h>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <cwchar>
#include "view/skeeto_fpb.h"

#define SKT_PATH_CAP 520
static skeeto_fpb::Settings g_fpb{};
static skeeto_fpb::ProfileStore g_fpbProfiles{};
static skeeto_fpb::StudioInfo g_fpbStudio{};
static wchar_t g_fpbPath[SKT_PATH_CAP]{};

enum class UiId { FpbBindOk, FpbBindFail, FpbEraseOk, FpbEraseFail, FpbLoadBlocked, FpbSaveFail };
static UiId shown{};
static const wchar_t* UiText(UiId id, const wchar_t* text) { shown = id; return text; }
enum class FpbMenuAction : unsigned char {
    Toggle, HideHead, HideArms, TpCompat, HideLadder, OpenDynamic, OpenPos, OpenDiag,
    DynamicToggle, FollowYaw, FallbackEye, YawTrim, BindModel, EraseModel,
    Forward, Right, Up, Step, ResetPos
};
struct FpbMenuItem { FpbMenuAction action; };
static FpbMenuItem item{};
static const FpbMenuItem* FpbMenuItemAt(int, int, int) { return &item; }
enum { kMenuPageFpb = 1, kMenuPageFpbDynamic, kMenuPageFpbPos, kMenuPageFpbDiag, kMenuPageSkeetoScript };
static int g_menuPage = kMenuPageFpbDynamic, g_menuSub;
static void MenuNavigate(int page, int sub = 0, int = -1, int = -2) { g_menuPage = page; g_menuSub = sub; }
static bool MenuSelectChoice(int) { return true; }
static wchar_t g_fpbMenuNote[160];
static struct { void Reset() {} } g_fpbViewLatch;
static void FpbEndSession() {}
static void FpbResetTrack() {}
static void SaveSettings() {}

static void EngClientCmd(const char*) {}

using FpbStudioFn = void(__thiscall*)(void*, void*, const void*, float(*)[3][4], float*, float*, const float*, int);
static void Hooked_FpbStudio() {}
static void Upstream() {}
static HMODULE TestModule(const char* name) {
    assert(!strcmp(name, "studiorender.dll"));
    return GetModuleHandleW(nullptr); // Fixture code stands for the engine's own code.
}
#define GetModuleHandleA TestModule
static bool IsExec(void*) { return true; }
static void* Foreign() { return (void*)GetProcAddress(GetModuleHandleW(L"kernel32.dll"), "Sleep"); }
static void** g_fpbStudioSlot;
static FpbStudioFn g_fpbStudioOriginal;
static bool g_fpbStudioHooked;
static bool VtProtectWrite(void** slot, void* next, void**) { *slot = next; return true; }
"""

CASES = r"""
static void Put(const char* text) {
    HANDLE f = CreateFileW(g_fpbPath, GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
    assert(f != INVALID_HANDLE_VALUE);
    DWORD n = 0;
    assert(WriteFile(f, text, (DWORD)strlen(text), &n, nullptr));
    CloseHandle(f);
}
static size_t Get(char* out, size_t cap) {
    HANDLE f = CreateFileW(g_fpbPath, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    assert(f != INVALID_HANDLE_VALUE);
    DWORD n = 0;
    assert(ReadFile(f, out, (DWORD)cap - 1, &n, nullptr));
    CloseHandle(f);
    out[n] = 0;
    return n;
}
static void Press(FpbMenuAction action, const char* model) {
    item.action = action;
    strcpy_s(g_fpbStudio.modelName, model);
    g_fpbStudio.checksum = 1;
    assert(FpbMenuKey(5));
}
static bool Has(const char* model) { return skeeto_fpb::FindProfile(g_fpbProfiles, model, 1) != nullptr; }


static void CheckFailedModels() {
    // Incomplete metadata and a complete but unsupported skeleton must not
    // become the active calibration target. Both use the saved profile's key.
    alignas(4) unsigned char sample[512]{};
    auto* header = reinterpret_cast<unsigned*>(sample);
    header[0] = 0x54534449u;
    header[1] = 48;
    header[2] = 1;
    header[19] = sizeof(sample);
    header[39] = 1;
    header[40] = 200;
    strcpy_s(reinterpret_cast<char*>(sample) + 12, 64, "models/survivors/a.mdl");
    auto* bone = reinterpret_cast<int*>(sample + 200);
    bone[0] = skeeto_fpb::kBoneStride;
    strcpy_s(reinterpret_cast<char*>(sample) + 200 + bone[0], 96, "root");
    char before[4096], after[4096];
    Get(before, sizeof(before));
    g_fpb.forward = 7.f;
    for (int parent : {0, -1}) {
        bone[1] = parent;
        assert(!skeeto_fpb::LoadStudio(sample, 1, g_fpbStudio));
        assert(!g_fpbStudio.modelName[0] && !g_fpbStudio.raw && !g_fpbStudio.count);
        item.action = FpbMenuAction::BindModel;
        assert(FpbMenuKey(5) && shown == UiId::FpbBindFail && g_fpb.forward == 7.f);
        item.action = FpbMenuAction::EraseModel;
        assert(FpbMenuKey(6) && shown == UiId::FpbEraseFail && Has("survivors/a.mdl"));
        Get(after, sizeof(after));
        assert(!strcmp(before, after));
    }
    // Valid bind pose supplied at the same address on the next observation.
    auto* pose = reinterpret_cast<float*>(sample + 200 + 96);
    pose[0] = pose[5] = pose[10] = 1.f;
    assert(skeeto_fpb::LoadStudio(sample, 1, g_fpbStudio));
    assert(g_fpbStudio.raw == sample && g_fpbStudio.count == 1 && g_fpbStudio.checksum == 1);
    assert(!strcmp(g_fpbStudio.modelName, "survivors/a.mdl"));
}

int wmain(int, wchar_t** argv) {
    swprintf_s(g_fpbPath, L"%s\\skeeto\\fpb\\profiles.ini", argv[1]);
    char text[4096];

    // Missing file is a normal first run.
    assert(FpbLoadProfiles());
    g_fpb.forward = 2.f;
    Press(FpbMenuAction::BindModel, "survivors/a.mdl");
    assert(shown == UiId::FpbBindOk && g_fpb.forward == 0.f && Get(text, sizeof(text)));

    CheckFailedModels();

    // UTF-8 BOM.
    Put("\xEF\xBB\xBF# Skeeto first-person body profiles v1\n[survivors/a.mdl|00000001]\nforward=2\nright=0\nup=0\nyaw=0\n");
    assert(FpbLoadProfiles() && Has("survivors/a.mdl"));

    // One bad field: nothing may be written, whether binding or erasing.
    const char* bad = "# Skeeto first-person body profiles v1\n[survivors/a.mdl|00000001]\nforward=oops\n";
    Put(bad);
    assert(!FpbLoadProfiles());
    g_fpb.forward = 3.f;
    Press(FpbMenuAction::BindModel, "survivors/b.mdl");
    assert(shown == UiId::FpbLoadBlocked && g_fpb.forward == 3.f);
    Press(FpbMenuAction::EraseModel, "survivors/a.mdl");
    assert(shown == UiId::FpbLoadBlocked && !FpbSaveProfiles());
    Get(text, sizeof(text));
    assert(!strcmp(text, bad));

    // Locked at load, then released: the next bind reloads and keeps the old entry.
    Put("# Skeeto first-person body profiles v1\n[survivors/a.mdl|00000001]\nforward=2\nright=0\nup=0\nyaw=0\n");
    HANDLE lock = CreateFileW(g_fpbPath, GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
    assert(lock != INVALID_HANDLE_VALUE && !FpbLoadProfiles());
    Press(FpbMenuAction::BindModel, "survivors/b.mdl");
    assert(shown == UiId::FpbLoadBlocked);
    CloseHandle(lock);
    Press(FpbMenuAction::BindModel, "survivors/b.mdl");
    assert(shown == UiId::FpbBindOk && Has("survivors/a.mdl") && Has("survivors/b.mdl"));

    // Failed write is reported and rolled back, including the live offsets.
    assert(SetFileAttributesW(g_fpbPath, FILE_ATTRIBUTE_READONLY));
    g_fpb.forward = 4.f;
    Press(FpbMenuAction::BindModel, "survivors/c.mdl");
    assert(shown == UiId::FpbSaveFail && g_fpb.forward == 4.f && !Has("survivors/c.mdl"));
    Press(FpbMenuAction::EraseModel, "survivors/a.mdl");
    assert(shown == UiId::FpbSaveFail && Has("survivors/a.mdl"));
    assert(SetFileAttributesW(g_fpbPath, FILE_ATTRIBUTE_NORMAL));
    Press(FpbMenuAction::EraseModel, "survivors/a.mdl");
    assert(shown == UiId::FpbEraseOk && !Has("survivors/a.mdl"));
    Press(FpbMenuAction::EraseModel, "survivors/a.mdl");
    assert(shown == UiId::FpbEraseFail);

    // Studio unhook: restore when the slot is ours, keep everything when overlaid.
    void* slot = (void*)&Hooked_FpbStudio;
    g_fpbStudioSlot = &slot;
    g_fpbStudioOriginal = (FpbStudioFn)(void*)&Upstream;
    g_fpbStudioHooked = true;
    FpbRemoveStudioHook();
    assert(slot == (void*)&Upstream && !g_fpbStudioHooked && g_fpbStudioOriginal);
    slot = Foreign();
    g_fpbStudioSlot = &slot;
    g_fpbStudioHooked = true;
    FpbRemoveStudioHook();
    FpbRemoveStudioHook(); // Repeated off-path Paint keeps the record.
    assert(slot == Foreign() && g_fpbStudioHooked && (void*)g_fpbStudioOriginal == (void*)&Upstream);
    slot = (void*)&Hooked_FpbStudio; // The third party unhooks later.
    FpbRemoveStudioHook();
    assert(slot == (void*)&Upstream && !g_fpbStudioHooked);

    // An earlier hook (our upstream) unloads and writes the engine function over ours.
    g_fpbStudioSlot = &slot;
    g_fpbStudioOriginal = (FpbStudioFn)Foreign();
    g_fpbStudioHooked = true;
    slot = (void*)&Upstream;
    FpbRemoveStudioHook();
    assert(slot == (void*)&Upstream && !g_fpbStudioHooked && !g_fpbStudioSlot);
    return 0;
}
"""

if __name__ == "__main__":
    view = ROOT / "src/skeeto/core/view"
    impl = (view / "skeeto_freecam_fpb.cpp").read_text(encoding="utf-8")
    menu = (ROOT / "src/skeeto/core/menu/pages/skeeto_fpb_menu.cpp").read_text(encoding="utf-8")
    functions = block(impl, r"^static bool EnsureDirectory\(") + "\n"
    functions += required_match(impl, r"^static bool g_fpbProfilesLoaded = false;", label="fpb") + "\n"
    for name in (r"^bool FpbLoadProfiles\(", r"^bool FpbEnsureProfilesLoaded\(",
                 r"^bool FpbSaveProfiles\(", r"^static bool FpbSlotBackToEngine\(",
                 r"^static void FpbRemoveStudioHook\("):
        functions += block(impl, name) + "\n"
    functions += block(menu, r"^bool FpbMenuKey\(") + "\n"
    with tempfile.TemporaryDirectory(prefix="skeeto-fpb-profiles-") as temp:
        compile_run(BOUNDARIES + functions + CASES, Path(temp))
    print("PASS FPB profiles: BOM, bad field, locked file, failed save, and Studio unhook")
