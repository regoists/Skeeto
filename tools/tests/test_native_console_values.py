"""MSVC x86 fixture for the production console value and CFG restore paths."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory

from test_support.harness import CPP17, block, check_fixture, compile_cpp, write_cpp

ROOT = Path(__file__).resolve().parents[2]
CORE = ROOT / "src/skeeto/core"


def load(rel):
    return (CORE / rel).read_text(encoding="utf-8-sig")


MOCK = r"""
#include <cassert>
#include <cstdarg>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <float.h>
#include <cstring>
#include "shared/skeeto_fcvar_bits.h"

constexpr size_t kCvarNativeTextCapacity = 256;
enum class CvarTextResult { Unavailable, Restricted, Applied };
struct CvarValueSnapshot {
    char text[kCvarNativeTextCapacity];
    float number;
    int integer;
};
struct MockVar {
    void** primary;
    uint8_t padding[0x10];
    int flags;
    void** secondary;
    MockVar* parent;
    const char* defaultText;
    const char* text;
    int capacity;
    float number;
    int integer;
};
static_assert(offsetof(MockVar, secondary) == 0x18);
static_assert(offsetof(MockVar, parent) == 0x1c);
static_assert(offsetof(MockVar, text) == 0x24);
static_assert(offsetof(MockVar, capacity) == 0x28);

static unsigned nativeCalls = 0;
static unsigned legacyCalls = 0;
static bool verified = true;
static bool setNumeric = true;
static const char clamped[] = "100.000000";
static void __fastcall FakeSet(void* adjusted, void*, const char* value) {
    ++nativeCalls;
    auto* var = reinterpret_cast<MockVar*>(static_cast<uint8_t*>(adjusted) - 0x18)->parent;
    char* target = const_cast<char*>(var->text);
    const char* normalized = !std::strcmp(value, "120") ? clamped : value;
    assert(strcpy_s(target, var->capacity, normalized) == 0);
    if (setNumeric) {
        var->number = strtof(normalized, nullptr);
        var->integer = static_cast<int>(var->number);
    }
}
static uint8_t bodyEntry[64]{};
static void* primary[13]{};
static void* secondary[4]{};
static char textA[300]{}, textB[300]{}, textC[300]{};
static MockVar a{}, b{}, c{};
static bool IsExec(void* p) { return p == reinterpret_cast<void*>(&FakeSet) || p == bodyEntry; }
namespace skmem {
bool Copy(void* dst, const void* src, size_t n) {
    if (!dst || !src) return false;
    static const uint8_t thunk[]{0x55,0x8b,0xec,0x8b,0x49,0x04,0x8b,0x01,0x8b,0x40,0x30,0x5d,0xff,0xe0};
    static const uint8_t body[]{0x56,0x8b,0xf1,0x8b,0x06,0x8b,0x50,0x08,0x57,0x8b,0x7d,0x08,0x68,0x00,0x00,0xb0,0x00,0xff,0xd2};
    if (src == reinterpret_cast<void*>(&FakeSet)) {
        assert(n == sizeof(thunk));
        if (verified) std::memcpy(dst, thunk, n);
        else std::memset(dst, 0, n);
    } else if (src == bodyEntry + 0x10) {
        assert(n == sizeof(body));
        std::memcpy(dst, body, n);
    } else std::memcpy(dst, src, n);
    return true;
}
}

static void* CvarFind(const char* name) {
    if (!strcmp(name, "cfg_a")) return &a;
    if (!strcmp(name, "cfg_b")) return &b;
    if (!strcmp(name, "cfg_c")) return &c;
    return nullptr;
}
static int CvarFlagsOf(void* var) { return static_cast<MockVar*>(var)->flags; }
static bool CvarReadPair(void* var, int*, float* out) {
    *out = static_cast<MockVar*>(var)->parent->number;
    return true;
}
static bool CvarWriteValue(const char* name, const char* value) {
    auto* var = static_cast<MockVar*>(CvarFind(name));
    if (!var) return false;
    ++legacyCalls;
    // Model the existing numeric write when m_pszString is stale.
    var->number = strtof(value, nullptr);
    var->integer = static_cast<int>(var->number);
    return true;
}
static float deferredBrightness = 0.25f;
static void IdleFlashlightBrightWrite(float v) { deferredBrightness = v; }
static bool IdleFlashlightDeferredBrightness(float& v) { v = deferredBrightness; return true; }

struct CfgOvTouch {
    char name[64];
    CvarValueSnapshot baseline;
};
static CfgOvTouch g_cfgOvTouched[5]{};
static int g_cfgOvTouchedCount = 0;
static int g_cfgOvApplyLogLeft = 2;
static char logText[192]{};
static void Log(const char* format, ...) {
    va_list args;
    va_start(args, format);
    vsnprintf(logText, sizeof(logText), format, args);
    va_end(args);
}
"""

CASES = r"""
int main() {
    primary[12] = bodyEntry;
    secondary[3] = reinterpret_cast<void*>(&FakeSet);
    a.primary = b.primary = c.primary = primary;
    a.secondary = b.secondary = c.secondary = secondary;
    a.parent = &a; b.parent = &b; c.parent = &c;
    a.text = textA; b.text = textB; c.text = textC;
    a.capacity = sizeof(textA); b.capacity = sizeof(textB); c.capacity = sizeof(textC);
    std::strcpy(textA, "a string value 01");
    char snapshot[kCvarNativeTextCapacity]{};
    assert(CvarReadNativeText(&a, snapshot, sizeof(snapshot)));
    assert(!strcmp(snapshot, "a string value 01"));
    assert(!CvarReadNativeText(&a, snapshot, 4) && snapshot[0] == 0);
    assert(CvarCanSetNativeClientText(&a));
    assert(CvarSetNativeClientText(&a, "new text ; not a command", snapshot, sizeof(snapshot)) == CvarTextResult::Applied);
    assert(!strcmp(snapshot, "new text ; not a command"));
    assert(nativeCalls == 1);
    assert(CvarSetNativeClientText(&a, "120", snapshot, sizeof(snapshot)) == CvarTextResult::Applied);
    assert(!strcmp(snapshot, clamped) && nativeCalls == 2);
    verified = false;
    assert(!CvarCanSetNativeClientText(&a));
    assert(CvarSetNativeClientText(&a, "changed", snapshot, sizeof(snapshot)) == CvarTextResult::Unavailable);
    assert(nativeCalls == 2);
    verified = true;
    a.flags = kFCvarCheat;
    assert(!CvarCanSetNativeClientText(&a));
    assert(CvarSetNativeClientText(&a, "100", snapshot, sizeof(snapshot)) == CvarTextResult::Restricted);
    assert(nativeCalls == 2);
    b.parent = &a;
    assert(CvarSetNativeClientText(&b, "100", snapshot, sizeof(snapshot)) == CvarTextResult::Restricted);
    b.parent = &b;
    a.flags = 0;

    memset(textC, 'x', sizeof(textC) - 1);
    assert(!CvarReadNativeText(&c, snapshot, sizeof(snapshot)));
    assert(!CvarReadNativeText(&a, snapshot, 0));
    assert(CvarReadNativeText(&b, snapshot, sizeof(snapshot)) && snapshot[0] == 0);

    char name[64]{};
    char good[] = "skt_cvar cfg_a \"\"";
    char query[] = "skeeto_cvar cfg_a // a query";
    char direct[] = "cfg_a \"two words\"";
    char comment[] = "cfg_a // a query";
    assert(CfgOvExtractCvarName(good, name, sizeof(name)) && !strcmp(name, "cfg_a"));
    assert(!CfgOvExtractCvarName(query, name, sizeof(name)));
    assert(CfgOvExtractCvarName(direct, name, sizeof(name)));
    assert(!CfgOvExtractCvarName(comment, name, sizeof(name)));

    b.flags = kFCvarReplicated;
    g_cfgOvTouched[0] = {"cfg_a", {"", 0, 0}};
    g_cfgOvTouched[1] = {"cfg_b", {"blocked", 0, 0}};
    g_cfgOvTouched[2] = {"missing", {"missing", 0, 0}};
    g_cfgOvTouchedCount = 3;
    CfgOvRestoreTouched();
    assert(!textA[0] && !textB[0] && !g_cfgOvTouchedCount);
    assert(strstr(logText, "1 restored/already matched; 2 restricted or not verified"));

    std::strcpy(textB, "4");
    b.number = 5;
    b.integer = 5;
    assert(SktCvarReadTrackedValue(&b, "cfg_b", snapshot, sizeof(snapshot)) && !strcmp(snapshot, "5"));
    const auto callsBefore = legacyCalls;
    assert(SktCvarRestore(&b, "cfg_b", {"4", 4, 4})); // text was already "4", numeric field was not.
    assert(legacyCalls == callsBefore + 1 && b.number == 4);
    assert(!SktCvarSetFromString(&b, "cfg_b", "4; other", snapshot, sizeof(snapshot)));
    assert(legacyCalls == callsBefore + 1);
    verified = false;
    assert(!SktCvarSetFromString(&a, "cfg_a", "ordinary with unknown ABI", snapshot, sizeof(snapshot)));
    assert(legacyCalls == callsBefore + 1); // No old raw fallback on a failed ordinary check.
    verified = true;

    // Capture the original state before a numeric write. The text buffer can
    // still say "-1" after the value and flags have both changed.
    a.flags = kFCvarCheat;
    std::strcpy(textA, "-1");
    a.number = -1.f;
    a.integer = -1;
    CvarValueSnapshot baseline{};
    assert(CvarReadValueSnapshot(&a, baseline));
    const auto staleAfterWrite = [&]() {
        a.flags = 0;
        a.number = 99999.f;
        a.integer = 99999;
    };
    const auto nativeBeforeRestore = nativeCalls;
    staleAfterWrite();
    assert(SktCvarRestore(&a, "cfg_a", baseline));
    assert(a.number == -1.f && a.integer == -1 && !std::strcmp(textA, "-1"));
    assert(nativeCalls == nativeBeforeRestore + 1);
    assert(SktCvarRestore(&a, "cfg_a", baseline));
    assert(nativeCalls == nativeBeforeRestore + 1); // Already fully matched.

    staleAfterWrite();
    g_cfgOvTouched[0] = {"cfg_a", baseline};
    g_cfgOvTouchedCount = 1;
    CfgOvRestoreTouched();
    assert(a.number == -1.f && a.integer == -1 && nativeCalls == nativeBeforeRestore + 2);
    assert(strstr(logText, "1 restored/already matched; 0 restricted or not verified"));

    // Text alone cannot turn a no-op setter, an int-only mismatch, or a
    // policy/ABI rejection into a reported restore.
    staleAfterWrite();
    a.number = -1.f;
    setNumeric = false;
    assert(!SktCvarRestore(&a, "cfg_a", baseline));
    assert(a.integer == 99999 && nativeCalls == nativeBeforeRestore + 3);
    setNumeric = true;
    verified = false;
    assert(!SktCvarRestore(&a, "cfg_a", baseline));
    assert(legacyCalls == callsBefore + 1 && nativeCalls == nativeBeforeRestore + 3);
    verified = true;
    a.flags = kFCvarCheat;
    g_cfgOvTouched[0] = {"cfg_a", baseline};
    g_cfgOvTouchedCount = 1;
    g_cfgOvApplyLogLeft = 1;
    CfgOvRestoreTouched();
    assert(a.integer == 99999 && legacyCalls == callsBefore + 1);
    assert(strstr(logText, "0 restored/already matched; 1 restricted or not verified"));

    // A pin set and removed during idle must never persist the temporary zero.
    const char* lamp = "r_flashlightbrightness";
    a.number = 0.f; a.integer = 0; std::strcpy(textA, "0");
    assert(SktCvarBaseline(&a, lamp, baseline) && baseline.number == 0.25f);
    assert(SktCvarSetFromString(&a, lamp, "0.75", snapshot, sizeof(snapshot)));
    assert(deferredBrightness == 0.75f && a.number == 0.f);
    assert(SktCvarRestore(&a, lamp, baseline) && deferredBrightness == 0.25f && a.number == 0.f);
}
"""

if __name__ == "__main__":
    engine = load("bus/helpers/skeeto_engine_helpers.cpp")
    engine = engine[engine.index("// Retail x86 layout, corroborated"):engine.index("int CvarGetIntRange(")]
    cfg = load("clientux/system/skeeto_cfg_override_impl.cpp")
    cfg = (block(cfg, r"^static void CfgOvRestoreTouched\(\) \{")
           + "\n" + block(cfg, r"^static bool CfgOvExtractCvarName\("))
    pin = load("clientux/system/skeeto_skt_cvar.cpp")
    pin = pin[pin.index("static bool SktCvarUsesLegacyNumeric"):pin.index("static void SktCvarPrintValue")]
    with TemporaryDirectory(prefix="skeeto-native-console-") as tmp:
        folder = Path(tmp)
        test = write_cpp(folder / "fixture.cpp", MOCK + engine + cfg + "\n" + pin + CASES)
        exe = folder / "fixture.exe"
        compile_cpp([test], exe, flags=CPP17, includes=[CORE])
        check_fixture(exe)
    print("Native console value and CFG restore tests passed.")
