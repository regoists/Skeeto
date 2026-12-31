"""Offline regression for Skeeto-owned native ConCommand registration."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CPP17, check_fixture, compile_cpp, write_cpp


ROOT = Path(__file__).resolve().parents[2]
REGISTRATION = ROOT / "src/skeeto/core/bus/commands/skeeto_skcmd_register.cpp"


MOCK = r"""
#include <atomic>
#include <cassert>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cstdio>
#include <map>
#include <string>

static void* g_cvar = reinterpret_cast<void*>(1);
static void* g_engine = reinterpret_cast<void*>(1);
static bool g_optForceMenuBind = true;
static bool g_needDefaultMenuBind = true;
static bool g_menuDefaultBindDone = false;
static unsigned g_warningLogCount = 0;
static unsigned g_bindCount = 0;
static unsigned g_saveCount = 0;
static unsigned g_ctorCount = 0;
static constexpr int kFCvarClientCmdCanExecute = 1 << 30;

enum class ConstructorResult { Link, Queue, WrongKind, ForeignReplacement };
static ConstructorResult g_result = ConstructorResult::Link;
static void* g_lastCandidate = nullptr;
static int g_foreignObject = 0;
static bool g_lookupAvailable = true;

struct Entry {
    void* pointer;
    bool isCommand;
};
static std::map<std::string, Entry> g_registry;

static void __cdecl Command1(int*) {}
static void __cdecl Command2(int*) {}
static void Log(const char*, ...) {}
static std::string warning;
static void RuntimeEvent(const char* module, const char* message) {
    assert(std::string(module)=="Command");
    warning=message;
    ++g_warningLogCount;
}
static void EngClientCmd(const char* text) {
    assert(std::strcmp(text, "bind [ \"skeeto_menu\"") == 0);
    ++g_bindCount;
}
static void SaveSettings() { ++g_saveCount; }

static void* __fastcall FindBase(void* instance, void*, const char* name) {
    assert(instance == g_cvar);
    const auto it = g_registry.find(name);
    return it == g_registry.end() ? nullptr : it->second.pointer;
}

static void* __fastcall FindCommand(void* instance, void*, const char* name) {
    assert(instance == g_cvar);
    const auto it = g_registry.find(name);
    return it == g_registry.end() || !it->second.isCommand ? nullptr : it->second.pointer;
}

static void __fastcall Construct(void* mem, void*, const char* name,
        void* callback, const char* help, int flags, int completion) {
    assert(mem && callback && help && flags == kFCvarClientCmdCanExecute && completion == 0);
    ++g_ctorCount;
    g_lastCandidate = mem;
    switch (g_result) {
    case ConstructorResult::Link: g_registry.emplace(name, Entry{mem, true}); break;
    case ConstructorResult::Queue: break;
    case ConstructorResult::WrongKind: g_registry.emplace(name, Entry{mem, false}); break;
    case ConstructorResult::ForeignReplacement:
        g_registry.emplace(name, Entry{&g_foreignObject, true}); break;
    }
}

static void* VGet(void* instance, int slot) {
    assert(instance == g_cvar);
    if (slot == 10) return reinterpret_cast<void*>(&FindBase);
    if (slot == 14 && g_lookupAvailable) return reinterpret_cast<void*>(&FindCommand);
    return nullptr;
}
static bool IsExec(void* address) { return address != nullptr; }
static uintptr_t FindPat(const char* module, const char*) {
    assert(std::strcmp(module, "client.dll") == 0);
    return reinterpret_cast<uintptr_t>(&Construct);
}
"""

CASES = r"""
int main() {
    void* cb = reinterpret_cast<void*>(&Command1);
    void* otherCallback = reinterpret_cast<void*>(&Command2);

    assert(!RegisterEngineCommand("", cb, "test"));
    g_registry.emplace("foreign_cmd", Entry{&g_foreignObject, true});
    g_registry.emplace("foreign_cvar", Entry{&g_foreignObject, false});
    assert(!RegisterEngineCommand("foreign_cmd", cb, "test"));
    assert(!RegisterEngineCommand("foreign_cvar", cb, "test"));
    assert(g_ctorCount == 0);

    g_lookupAvailable = false;
    assert(!RegisterEngineCommand("unavailable", cb, "test"));
    assert(warning=="unconfirmed other: ICvar lookup unavailable");
    assert(!RegisterEngineCommand("skeeto_mainmenu", cb, "test"));
    assert(warning=="unconfirmed skeeto_mainmenu: ICvar lookup unavailable");
    assert(g_ctorCount == 0);
    g_lookupAvailable = true;

    void* owned = RegisterEngineCommand("owned", cb, "test");
    assert(owned && owned == g_lastCandidate && g_ctorCount == 1);
    assert(RegisterEngineCommand("owned", cb, "test") == owned);
    assert(!RegisterEngineCommand("owned", otherCallback, "test"));
    assert(g_ctorCount == 1);
    g_registry.at("owned") = {&g_foreignObject, true};
    assert(!RegisterEngineCommand("owned", cb, "test"));

    g_result = ConstructorResult::Queue;
    assert(!RegisterEngineCommand("queued", cb, "test"));
    void* queued = g_lastCandidate;
    assert(!RegisterEngineCommand("queued", cb, "test"));
    assert(g_ctorCount == 2);
    g_registry.emplace("queued", Entry{queued, true});
    assert(RegisterEngineCommand("queued", cb, "test") == queued);
    assert(g_ctorCount == 2);

    g_result = ConstructorResult::WrongKind;
    assert(!RegisterEngineCommand("wrong_kind", cb, "test"));
    assert(!RegisterEngineCommand("wrong_kind", cb, "test"));
    g_result = ConstructorResult::ForeignReplacement;
    assert(!RegisterEngineCommand("wrong_identity", cb, "test"));
    assert(g_ctorCount == 4);

    for (int i = 0; i < 40; ++i)
        assert(!RegisterEngineCommand("foreign_cmd", cb, "test"));
    assert(g_warningLogCount == 12);

    EnsureDefaultMenuBind();
    assert(g_needDefaultMenuBind && !g_menuDefaultBindDone && !g_bindCount && !g_saveCount);
    g_skeetoMenuCmdReady.store(true);
    EnsureDefaultMenuBind();
    assert(!g_needDefaultMenuBind && g_menuDefaultBindDone && g_bindCount == 1 && g_saveCount == 1);
    EnsureDefaultMenuBind();
    assert(g_bindCount == 1 && g_saveCount == 1);
}
"""

if __name__ == "__main__":
    text = REGISTRATION.read_text(encoding="utf-8-sig")
    begin = text.index("struct OwnedEngineCommand")
    end = text.index("void RegisterSkeetoMenuCommand()", begin)
    default_bind = text.index("void EnsureDefaultMenuBind()")
    with TemporaryDirectory(prefix="skeeto-console-cmd-") as tmp:
        folder = Path(tmp)
        fixture = write_cpp(folder / "fixture.cpp", MOCK + text[begin:end] + text[default_bind:] + CASES)
        exe = folder / "fixture.exe"
        compile_cpp([fixture], exe, flags=CPP17)
        check_fixture(exe)
    print("Native ConCommand registration tests passed.")
