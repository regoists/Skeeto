"""Phase F-extra wave 6: SI HP / health proxy / combat pumps from client_runtime."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
SI = ROOT / "src/skeeto/core/skeeto_si_health.cpp"
ENG = ROOT / "src/skeeto/core/skeeto_engine_helpers.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"

# 1-based inclusive line ranges to move out of the bus TU.
REMOVE_RANGES: list[tuple[int, int]] = [
    (18947, 18978),
    (19017, 19104),
    (20115, 20142),
    (20223, 20513),
    (20515, 20599),
    (20694, 20764),
    (5032, 5065),
    (5068, 5138),
    (4942, 4957),
    (5197, 5329),
]

TOP_STATE_MARKERS = (
    "static int g_lastHealth[65]{};",
    "static bool g_healthInit[65]{};",
    "static RecvVarProxyFn g_origHealthProxy = nullptr;",
    "static int g_healthProxyHooks = 0;",
    "static int g_ckptDmgTankLast = -1;",
    "static int g_ckptDmgWitchLast = -1;",
    "static bool g_ckptDmgHaveSample = false;",
    "int g_ckptWitchCachedId = 0;",
    "int g_ckptTankCachedId = 0;",
)

HP_TRACK_STATE = r"""
static constexpr int kSiHpLimit = 1000000;
static int g_hpMax[65]{};
static int g_hpZc[65]{};
static void* g_hpEntity[65]{};
static std::atomic_int g_hpLifeUid[65]{};
static std::atomic_uint g_hpLifeSpawn[65]{};
static std::atomic_bool g_hpLifeDead[65]{};
static unsigned g_hpSeenSpawn[65]{};
int g_hpTrackEnt = 0;
static int g_hpTrackUid = 0;
static void* g_hpTrackEntity = nullptr;
static unsigned g_hpTrackSpawn = 0;
static int g_hpTrackNow = 0;
static int g_hpTrackMax = 1;
static int g_hpTrackZc = 0;
DWORD g_hpTrackUntil = 0;
static wchar_t g_hpTrackName[32]{};
static int g_hpLocalSiEnt = 0;
static void* g_hpLocalSiEntity = nullptr;
static unsigned g_hpLocalSiGeneration = 0;
static DWORD g_hpLocalSiUntil = 0;

"""

SI_PREAMBLE = r'''#include "skeeto_si_health.h"
#include "skeeto_hit_feedback.h"
#include "skeeto_hit_feedback_runtime_externs.h"
#include "skeeto_hit_feedback_settings.h"
#include "skeeto_client_dmg_num.h"
#include "skeeto_client_dmg_num_externs.h"
#include "skeeto_world_notice.h"
#include "skeeto_recv_proxy.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_hud.h"
#include "skeeto_runtime.h"
#include "skeeto_memread.h"
#include "skeeto_menu_shell_externs.h"
#include "skeeto_clientux_settings.h"
#include "skeeto_ui_text.h"
#include "skeeto_surf_helpers.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstring>

// Phase F-extra wave 6: SI HP proxy, drop queue, checkpoint boss dmg, infected HP bar.
static int g_lastHealth[65]{};
static bool g_healthInit[65]{};
static RecvVarProxyFn g_origHealthProxy = nullptr;
static int g_healthProxyHooks = 0;
static int g_ckptDmgTankLast = -1;
static int g_ckptDmgWitchLast = -1;
static bool g_ckptDmgHaveSample = false;
int g_ckptWitchCachedId = 0;
int g_ckptTankCachedId = 0;

extern wchar_t g_hpTipLine[160];
extern DWORD g_hpTipUntil;
extern int g_witchId[8];

'''


def extract(lines: list[str], ranges: list[tuple[int, int]]) -> str:
    out: list[str] = []
    for lo, hi in ranges:
        out.append("".join(lines[lo - 1 : hi]))
    return "".join(out)


def remove_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    drop = set()
    for lo, hi in ranges:
        drop.update(range(lo, hi + 1))
    return [ln for i, ln in enumerate(lines, start=1) if i not in drop]


def strip_hp_track_block(text: str) -> str:
    start = text.find("static constexpr int kSiHpLimit = 1000000;")
    if start < 0:
        return text
    end = text.find("static wchar_t g_hpTipLine[160]{}", start)
    if end < 0:
        return text
    return text[:start] + text[end:]


def patch_runtime(text: str) -> str:
    if "skeeto_si_health.h" not in text:
        text = text.replace(
            '#include "skeeto_hit_feedback.h"',
            '#include "skeeto_hit_feedback.h"\n#include "skeeto_si_health.h"',
            1,
        )
    for marker in TOP_STATE_MARKERS:
        text = text.replace(marker + "\n", "")
    text = strip_hp_track_block(text)
    repl = [
        ("static void CheckpointDmgPaintPump();", ""),
        ("void DrainHpDropQueue();", ""),
        ("void CheckpointDmgReset();", ""),
        ("static void Sample();", ""),
        ("static void ResetHealthCache();", ""),
        ("static bool NeedHealthProxyWork() {", "static bool NeedHealthProxyWorkLocal() {"),
        ("HookHealthProp(cc->table, cc->name);", "SiHealthHookRecvTable(cc->table, cc->name);"),
        ("g_healthProxyHooks = 0;\n\tg_origHealthProxy = nullptr;", "SiHealthProxyResolveBegin();"),
        ("ResetHealthCache();", "SiHealthResetCombatCache();"),
        ("if (!g_optPauseSampling) Sample();", "if (!g_optPauseSampling) SiHealthSampleMeleeWindow();"),
        ("\t\t\tSample();", "\t\t\tSiHealthSampleMeleeWindow();"),
        ("CheckpointDmgPaintPump();", "SiHealthCheckpointDmgPaintPump();"),
        ("LocalPlayPaint();", "SiHealthInfectedHpPaint();"),
        ("LocalPlayOnHpLifeEvent(ev, true);", "SiHealthOnHpLifeEvent(ev, true);"),
        ("LocalPlayOnHpLifeEvent(ev, false);", "SiHealthOnHpLifeEvent(ev, false);"),
        (
            "static void LocalPlayOnHpLifeEvent(void* ev, bool spawn) {",
            "static void LocalPlayOnHpLifeEvent_removed(void* ev, bool spawn) {",
        ),
        ("bool LocalPlayEntIsDead(void* ent) {", ""),
        ("float LocalPlayHeadLift(int zc) {", ""),
    ]
    for a, b in repl:
        text = text.replace(a, b)
    # Remove orphaned OnHpLifeEvent body if marker remained
    if "LocalPlayOnHpLifeEvent_removed" in text:
        a = text.find("static void LocalPlayOnHpLifeEvent_removed")
        if a >= 0:
            depth = 0
            i = a
            end = a
            while i < len(text):
                if text[i] == "{":
                    depth += 1
                elif text[i] == "}":
                    depth -= 1
                    if depth == 0:
                        end = i + 2
                        break
                i += 1
            text = text[:a] + text[end:]
    text = text.replace(
        "static bool NeedHealthProxyWorkLocal() {",
        "static bool NeedHealthProxyWork() {",
    )
    if "g_hpTipLine[160]" not in text:
        text = text.replace(
            "static unsigned g_hpSeenSpawn[65]{};",
            "static unsigned g_hpSeenSpawn[65]{};",
            1,
        )
    if "wchar_t g_hpTipLine[160]" not in text:
        anchor = "static DWORD g_hpTipUntil = 0;"
        if anchor in text:
            text = text.replace(
                anchor,
                "wchar_t g_hpTipLine[160]{};\n" + anchor,
                1,
            )
        else:
            text = text.replace(
                "// Remember last menu pick",
                "wchar_t g_hpTipLine[160]{};\nstatic DWORD g_hpTipUntil = 0;\n// Remember last menu pick",
                1,
            )
    return text


def patch_si_body(body: str) -> str:
    body = body.replace("static void CheckpointDmgPaintPump()", "void SiHealthCheckpointDmgPaintPump()")
    body = body.replace("static void OnSiHealthDecreased", "static void OnSiHealthDecreased")
    body = body.replace("static void Sample()", "void SiHealthSampleMeleeWindow()")
    body = body.replace("static void ResetHealthCache()", "void SiHealthResetCombatCache()")
    body = body.replace("static void LocalPlayPaint()", "void SiHealthInfectedHpPaint()")
    body = body.replace("static void LocalPlayOnHpLifeEvent(", "void SiHealthOnHpLifeEvent(")
    body = body.replace("static bool HookHealthProp(", "bool SiHealthHookRecvTable(")
    replacements = [
        ("static void LocalPlayClearHpTrack()", "static void LocalPlayClearHpTrack()"),
        ("static void LocalPlayNotifySiHp", "static void LocalPlayNotifySiHp"),
    ]
    for a, b in replacements:
        body = body.replace(a, b)
    # ResolveNetvars hook reset lives in bus; name exported helper in this TU.
    if "void SiHealthProxyResolveBegin()" not in body:
        body = (
            "void SiHealthProxyResolveBegin() {\n"
            "\tg_healthProxyHooks = 0;\n"
            "\tg_origHealthProxy = nullptr;\n"
            "}\n\n"
            + body
        )
    if "static bool NeedHealthProxyWork()" not in body:
        body = body.replace(
            "if (!NeedHealthProxyWork()",
            "if (!NeedHealthProxyWorkLocal()",
        )
        body = (
            "static bool NeedHealthProxyWorkLocal() {\n"
            "\treturn HitModeSiAllowed() || WorldNoticeAirborneTrackingWanted();\n"
            "}\n\n"
            + body
        )
    body = body.replace("NeedHealthProxyWork()", "NeedHealthProxyWorkLocal()")
    return body


def ensure_angle_vectors_in_engine(text: str, angle_fn: str) -> str:
    if "void AngleVectors(float pitch, float yaw, float* forward)" in text:
        return text
    insert = "\n" + angle_fn + "\n"
    anchor = "bool LocalPlayWorldToScreen"
    if anchor not in text:
        return text + insert
    return text.replace(anchor, insert + anchor, 1)


def ensure_vcxproj() -> None:
    text = VCXPROJ.read_text(encoding="utf-8")
    line = '    <ClCompile Include="core\\skeeto_si_health.cpp" />'
    if line not in text:
        anchor = '    <ClCompile Include="core\\skeeto_hit_feedback.cpp" />'
        text = text.replace(anchor, anchor + "\n" + line)
        VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def main() -> None:
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)
    angle_block = "".join(lines[20115 - 1 : 20122])
    body = patch_si_body(HP_TRACK_STATE + extract(lines, REMOVE_RANGES))
    new_runtime = patch_runtime("".join(remove_ranges(lines, REMOVE_RANGES)))
    eng = ENG.read_text(encoding="utf-8", errors="replace")
    ENG.write_text(ensure_angle_vectors_in_engine(eng, angle_block.strip()), encoding="utf-8", newline="\n")
    SI.write_text(SI_PREAMBLE + body, encoding="utf-8", newline="\n")
    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")
    ensure_vcxproj()
    print("wave_f6_si_health_extract: wrote", SI.relative_to(ROOT))


if __name__ == "__main__":
    main()