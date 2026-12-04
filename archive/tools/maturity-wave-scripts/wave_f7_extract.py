"""Phase F-extra wave 7: damage queue, game events, local play, bot names from client_runtime."""
from __future__ import annotations

from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
RUNTIME = ROOT / "src/skeeto/core/skeeto_client_runtime.cpp"
VCXPROJ = ROOT / "src/skeeto/Skeeto.Core.vcxproj"
CORE = ROOT / "src/skeeto/core"

DAMAGE_QUEUE_H = CORE / "skeeto_damage_events_queue.h"
DAMAGE_QUEUE_CPP = CORE / "skeeto_damage_events_queue.cpp"
GAME_EVENTS_H = CORE / "skeeto_game_events.h"
GAME_EVENTS_CPP = CORE / "skeeto_game_events.cpp"
LOCAL_PLAY_H = CORE / "skeeto_local_play.h"
LOCAL_PLAY_CPP = CORE / "skeeto_local_play.cpp"
BOT_NAMES_CPP = CORE / "skeeto_bot_names.cpp"
GAME_BUS_EXTERN = CORE / "skeeto_game_events_bus_externs.h"
LOCAL_BUS_EXTERN = CORE / "skeeto_local_play_bus_externs.h"
DAMAGE_BUS_EXTERN = CORE / "skeeto_damage_events_queue_bus_externs.h"

DAMAGE_QUEUE_PREAMBLE = r'''#include "skeeto_damage_events_queue.h"
#include "skeeto_damage_events_queue_bus_externs.h"
#include "skeeto_damage_events.h"
#include "skeeto_hit_feedback_runtime_externs.h"
#include "skeeto_hit_feedback.h"
#include "skeeto_client_dmg_num.h"
#include "skeeto_world_notice.h"
#include "skeeto_chapstats_settings.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_runtime.h"
#include "skeeto_memread.h"
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstring>

'''

GAME_EVENTS_PREAMBLE = r'''#include "skeeto_game_events.h"
#include "skeeto_game_events_bus_externs.h"
#include "skeeto_damage_events_queue.h"
#include "skeeto_local_play.h"
#include "skeeto_hit_feedback.h"
#include "skeeto_hit_feedback_runtime_externs.h"
#include "skeeto_si_health.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_runtime.h"
#include "skeeto_memread.h"
#include "skeeto_last_music.h"
#include "skeeto_safe_music.h"
#include "skeeto_fast_load_settings.h"
#include "skeeto_chapstats_settings.h"
#include "skeeto_chapstats_events.h"
#include "skeeto_chapstats_lifecycle.h"
#include "skeeto_chapstats_events_host.h"
#include "skeeto_chapstats_panel.h"
#include "skeeto_tps_aim.h"
#include "skeeto_killstreak_hud.h"
#include "skeeto_killstreak_hud_externs.h"
#include "skeeto_killfeed_mod.h"
#include "skeeto_killfeed_mod_externs.h"
#include "skeeto_tab_board.h"
#include "skeeto_world_notice.h"
#include "skeeto_tank_predict_externs.h"
#include "skeeto_stagger_hud_externs.h"
#include "skeeto_tongue_cut.h"
#include "skeeto_script_extras.h"
#include "skeeto_client_dmg_num.h"
#include "skeeto_clientux_settings.h"
#include "skeeto_haz_hud.h"
#include "skeeto_silent_si.h"
#include "skeeto_voice_hud_externs.h"
#include "skeeto_mate_alert_externs.h"
#include "skeeto_finale_rescue_hud.h"
#include "skeeto_director_phase_hud.h"
#include "skeeto_idle_externs.h"
#include "skeeto_idle_flashlight.h"
#include "skeeto_laser_round.h"
#include "skeeto_team_hud.h"
#include "skeeto_tank_notice_hud.h"
#include "skeeto_tank_rock_notice.h"
#include "skeeto_mainui_services.h"
#include "skeeto_menu_shell_externs.h"
#include "skeeto_elim_hud.h"
#include "skeeto_elim_persist.h"
#include "skeeto_checkpoint_stats.h"
#include "skeeto_listen_local_settings.h"
#include "skeeto_navigation.h"
#include <Windows.h>
#include <atomic>
#include <cstring>

extern int g_witchId[8];
extern float g_witchFxPos[8][3];
extern bool g_witchFxPosValid[8];

'''

LOCAL_PLAY_PREAMBLE = r'''#include "skeeto_local_play.h"
#include "skeeto_local_play_bus_externs.h"
#include "skeeto_listen_local.h"
#include "skeeto_listen_local_externs.h"
#include "skeeto_listen_local_settings.h"
#include "skeeto_si_health.h"
#include "skeeto_hit_feedback_runtime_externs.h"
#include "skeeto_stagger_hud_externs.h"
#include "skeeto_tank_predict_externs.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_runtime.h"
#include "skeeto_memread.h"
#include "skeeto_ui_text.h"
#include "skeeto_menu_shell_externs.h"
#include <Windows.h>
#include <atomic>
#include <cstring>

'''

BOT_NAMES_PREAMBLE = r'''#include "skeeto_bot_names.h"
#include "skeeto_local_play_bus_externs.h"
#include "skeeto_client_feature_menu_externs.h"
#include "skeeto_engine_helpers.h"
#include "skeeto_host.h"
#include "skeeto_runtime.h"
#include "skeeto_ui_text.h"
#include "skeeto_settings_file_save.h"
#include <Windows.h>
#include <atomic>
#include <cstring>

'''


def line_of(lines: list[str], needle: str, start: int = 1) -> int:
    for i in range(start - 1, len(lines)):
        if needle in lines[i]:
            return i + 1
    raise ValueError(f"marker not found: {needle!r}")


def extract_lines(lines: list[str], lo: int, hi: int) -> str:
    return "".join(lines[lo - 1 : hi])


def remove_ranges(lines: list[str], ranges: list[tuple[int, int]]) -> list[str]:
    drop = set()
    for lo, hi in ranges:
        drop.update(range(lo, hi + 1))
    return [ln for i, ln in enumerate(lines, start=1) if i not in drop]


def compute_ranges(lines: list[str]) -> dict[str, list[tuple[int, int]]]:
    dmg_lo = line_of(lines, "enum { kDamageEventQueueMax = 64 };")
    dmg_hi = line_of(lines, "static void ResolveNetvars() {") - 2
    enqueue_hi = line_of(lines, "static void EnqueueDamageEvent")
    enqueue_end = line_of(lines, "LeaveCriticalSection(&g_fxHpCs);", enqueue_hi)
    if enqueue_end > enqueue_hi:
        dmg_hi = enqueue_end
    drain_lo = line_of(lines, "static bool DamageEventReadTeam(int ent, int* team) {")
    drain_hi = line_of(lines, "// KillStreakIsSpecialName") - 1
    ev_lo = line_of(lines, "static bool IsLocalWitchKiller(void* ev) {")
    ev_hi = line_of(lines, "// IGameEventListener2 (MSVC vtable[0]=dtor, [1]=FireGameEvent, [2]=GetEventDebugID=42)")
    ev_hi = line_of(lines, "static void HandleEvent(void* ev) {", ev_lo) - 1
    main_ui_lo = line_of(lines, "static void MainUiHubServerSpawn(void* ev) {", ev_lo)
    handle_lo = line_of(lines, "static void HandleEvent(void* ev) {")
    handle_hi = line_of(lines, "}", handle_lo + 100)
    # find closing brace of HandleEvent — last line before listener comment
    listener = line_of(lines, "// IGameEventListener2 (MSVC vtable[0]=dtor, [1]=FireGameEvent, [2]=GetEventDebugID=42)")
    handle_hi = listener - 1
    game_ranges = [(ev_lo, handle_hi)]
    if main_ui_lo < ev_lo:
        game_ranges.insert(0, (main_ui_lo, ev_lo - 1))

    lp_const_lo = line_of(lines, "static constexpr int kSpawnVmt = 24")
    lp_const_hi = line_of(lines, "static constexpr int kEngWorldToScreenMatrix = 37")
    witch_lo = line_of(lines, "int g_witchId[8]{};")
    witch_hi = line_of(lines, "static int g_witchCur = 0;")
    char_lo = line_of(lines, "static int g_charWantProp = -1;")
    char_hi = line_of(lines, "static std::atomic_int g_charCommandPending{ -1 }")
    struct_lo = line_of(lines, "struct LocalPlayCharPick {")
    bot_lp_lo = line_of(lines, "static bool BotNameHasCustomValue() {", struct_lo)
    bot_lp_hi = line_of(lines, "static void* LocalPlayGetGlobals() {") - 1
    lp_tail_lo = line_of(lines, "void LocalPlayRestore(const char* why) {")
    lp_tail_hi = line_of(lines, "static int ListenReadAirAccel() {") - 1
    local_body_lo = line_of(lines, "static void LocalPlayResolveClientProps() {")
    stagger_lo = line_of(lines, "using StaggerActivityFn = int(__thiscall*)(void*, int);", local_body_lo)
    local_mid_hi = stagger_lo - 1

    local_ranges = [
        (lp_const_lo, lp_const_hi),
        (witch_lo, witch_hi),
        (char_lo, char_hi),
        (struct_lo, bot_lp_lo - 1),
        (local_body_lo, local_mid_hi),
        (bot_lp_lo, bot_lp_hi),
        (lp_tail_lo, lp_tail_hi),
    ]
    bot_state_lo = line_of(lines, "static std::atomic_uint32_t g_botNameLocalizeHitMask{0};")
    bot_state_hi = line_of(lines, "static bool g_botNameRuntimeActive = false;")
    bot_helper_lo = line_of(lines, "static bool BotNameCopySanitized(const wchar_t* src, wchar_t* out, int outN, bool allowEmpty) {")
    bot_helper_hi = line_of(lines, "void BotNameToUtf8(int role, char* out, int outN) {") 
    bot_helper_hi = line_of(lines, "static void ResolveGameDir() {") - 1
    bot_clip_lo = line_of(lines, "bool BotNameApplyClipboard(int role) {")
    bot_clip_hi = line_of(lines, "static void MenuProcessKeyImpl(int digit) {") - 1
    char_en_lo = line_of(lines, "static void LocalPlaySetCharChangeEnabled(bool enabled, const char* why) {")
    char_en_hi = line_of(lines, "static void SkCmd_CharacterChangeToggle(int* cmd) {") - 1

    return {
        "damage": [(dmg_lo, dmg_hi), (drain_lo, drain_hi)],
        "game": game_ranges,
        "local_play": local_ranges + [(char_en_lo, char_en_hi)],
        "bot": [
            (bot_state_lo, bot_state_hi),
            (bot_helper_lo, bot_helper_hi),
            (bot_lp_lo, bot_lp_hi),
            (bot_clip_lo, bot_clip_hi),
        ],
    }


def write_headers() -> None:
    DAMAGE_QUEUE_H.write_text(
        """#pragma once

struct DamageEventRecord;

enum { kDamageEventQueueMax = 64 };

void EnqueueDamageEvent(void* ev, bool siDeath = false);
""",
        encoding="utf-8",
        newline="\n",
    )
    GAME_EVENTS_H.write_text(
        """#pragma once

void GameEventsHandle(void* ev);
""",
        encoding="utf-8",
        newline="\n",
    )
    LOCAL_PLAY_H.write_text(
        """#pragma once

void GameEventsLocalPlayOnPlayerSay(void* ev);
void GameEventsLocalPlayOnCharBotSwap(void* ev, bool playerTookBot);
void GameEventsLocalPlayOnRoundBoundary(bool start);
void GameEventsLocalPlayOnWitchSpawn(void* ev);
void GameEventsLocalPlayOnWitchKilled(void* ev);

void LocalPlayPumpCharacterCommand();
void LocalPlayTickCharPersist();
void LocalPlayRestore(const char* why);
void LocalPlaySync(const char* why);
void LocalPlayPrecacheAllSurvivors(const char* why);
void LocalPlaySetCharChangeEnabled(bool enabled, const char* why);
void LocalPlayMenuPickCharacter(int digit);
void LocalPlayQueueCharacter(int character);
int LocalPlayCharacterFromToken(const char* token);
void LocalPlayChangeSurvivor(int prop, const char* model, const wchar_t* name);

extern int g_witchId[8];
""",
        encoding="utf-8",
        newline="\n",
    )
    bot_h = CORE / "skeeto_bot_names.h"
    if not bot_h.exists():
        bot_h.write_text(
            """#pragma once

void BotNameRuntimePump();
""",
            encoding="utf-8",
            newline="\n",
        )
    DAMAGE_BUS_EXTERN.write_text(
        """#pragma once

#include "skeeto_chapstats_settings.h"
#include <Windows.h>
#include <atomic>

extern bool g_optFf;
extern bool g_optWorldFriendlyFire;
extern bool g_optWorldFriendlyFireDmgNum;
extern bool g_optDamageSourceHud;
extern bool g_optFriendlyFireHud;
extern bool g_optPauseSampling;
extern bool g_optClientDmgNum;
extern int g_damageSourceHudMode;
extern int g_hitDetectLogLeft;
extern int g_offTeam;
extern std::atomic<unsigned> g_feedbackQueueEpoch;

bool EvInt(void* ev, const char* key, int def = 0);
""",
        encoding="utf-8",
        newline="\n",
    )
    GAME_BUS_EXTERN.write_text(
        """#pragma once

#include <Windows.h>
#include <atomic>

extern std::atomic<bool> g_ready;
extern std::atomic_bool g_run;
extern volatile LONG g_fireCalls;
extern int g_evtLogLeft;
extern int g_localUserId;
extern std::atomic_int g_campaignMapEpoch;
extern std::atomic_bool g_campaignRoundReset;
extern std::atomic<int> g_eclipseVanilla;
extern std::atomic_bool g_policyDirty;
extern std::atomic_bool g_fastLoadLocalTransitionEnabled;
extern std::atomic_bool g_fastLoadLocalLevel;
extern std::atomic_bool g_fastLoadLocalTransitionPending;
extern bool g_optMainMenuUi;
extern bool g_optMainUiBattleArchive;
extern bool g_mainUiBattlePending;
extern bool g_mainUiBattleCaptured;
extern DWORD g_mainUiBattleStart;

void RefreshLocalUserId();
void Log(const char* fmt, ...);
""",
        encoding="utf-8",
        newline="\n",
    )
    LOCAL_BUS_EXTERN.write_text(
        """#pragma once

#include "skeeto_listen_local_settings.h"
#include <Windows.h>
#include <atomic>

extern void* g_engine;
extern HWND g_gameHwnd;
extern int g_offTeam;
extern int g_offMaxHealth;
extern int g_offSurvivorCharacter;
extern int g_offHealth;
extern int g_offZombieClass;
extern int g_offOriginCommon;
extern int g_localUserId;
extern std::atomic_bool g_listenHost;
extern bool g_optLocalCharChange;
extern bool g_optClientBotNames;
extern bool g_optKillFx;
extern int g_menuPage;
extern int g_menuSub;
extern bool g_menuVisible;
extern wchar_t g_hpTipLine[160];
extern DWORD g_hpTipUntil;
extern const BotNameDef kBotNameDefs[];
extern wchar_t g_clientBotNames[][];
extern char g_clientBotNamesUtf8[][];
extern wchar_t g_botNameMenuStatus[128];
extern bool g_settingsDirty;
extern DWORD g_settingsSaveAt;

void EntGet(int i);
bool EntReadable(void* ent);
""",
        encoding="utf-8",
        newline="\n",
    )


def patch_game_body(body: str) -> str:
    body = body.replace("static void HandleEvent(void* ev)", "void GameEventsHandle(void* ev)")
    body = body.replace("LocalPlayOnPlayerSay(ev)", "GameEventsLocalPlayOnPlayerSay(ev)")
    body = body.replace("LocalPlayOnCharBotSwap(ev,", "GameEventsLocalPlayOnCharBotSwap(ev,")
    body = body.replace("LocalPlayOnRoundBoundary(", "GameEventsLocalPlayOnRoundBoundary(")
    body = body.replace("LocalPlayOnWitchSpawn(ev)", "GameEventsLocalPlayOnWitchSpawn(ev)")
    body = body.replace("LocalPlayOnWitchKilled(ev)", "GameEventsLocalPlayOnWitchKilled(ev)")
    return body


def patch_local_body(body: str) -> str:
    repl = {
        "static void LocalPlayOnPlayerSay(void* ev)": "void GameEventsLocalPlayOnPlayerSay(void* ev)",
        "static void LocalPlayOnCharBotSwap(void* ev, bool playerTookBot)":
        "void GameEventsLocalPlayOnCharBotSwap(void* ev, bool playerTookBot)",
        "static void LocalPlayOnRoundBoundary(bool start)":
        "void GameEventsLocalPlayOnRoundBoundary(bool start)",
        "static void LocalPlayOnWitchSpawn(void* ev)": "void GameEventsLocalPlayOnWitchSpawn(void* ev)",
        "static void LocalPlayOnWitchKilled(void* ev)": "void GameEventsLocalPlayOnWitchKilled(void* ev)",
        "static void LocalPlayPumpCharacterCommand()": "void LocalPlayPumpCharacterCommand()",
        "static void LocalPlayTickCharPersist()": "void LocalPlayTickCharPersist()",
        "static void LocalPlaySetCharChangeEnabled(bool enabled, const char* why)":
        "void LocalPlaySetCharChangeEnabled(bool enabled, const char* why)",
        "static void LocalPlayChangeSurvivor(int prop, const char* model, const wchar_t* name)":
        "void LocalPlayChangeSurvivor(int prop, const char* model, const wchar_t* name)",
        "static void LocalPlayQueueCharacter(int character)": "void LocalPlayQueueCharacter(int character)",
        "static int LocalPlayCharacterFromToken(const char* token)":
        "int LocalPlayCharacterFromToken(const char* token)",
        "static void BotNameRuntimePump()": "void BotNameRuntimePump()",
        "static void BotNameRuntimeStop()": "static void BotNameRuntimeStop()",
    }
    for a, b in repl.items():
        body = body.replace(a, b)
    if "void LocalListenMenuPickCharacter" not in body:
        body += (
            "\nvoid LocalPlayMenuPickCharacter(int digit) {\n"
            "\tif (digit < 1 || digit > 8) return;\n"
            "\tconst LocalPlayCharPick& c = kLocalPlayChars[digit - 1];\n"
            "\tLocalPlayChangeSurvivor(c.prop, c.model, c.name);\n"
            "}\n"
        )
    if "int g_offSurvCharServer" not in body:
        body = "int g_offSurvCharServer = -1;\n\n" + body
    return body


def patch_runtime(text: str) -> str:
    if "skeeto_damage_events_queue.h" not in text:
        text = text.replace(
            '#include "skeeto_damage_events.h"',
            '#include "skeeto_damage_events.h"\n#include "skeeto_damage_events_queue.h"\n'
            "#include \"skeeto_game_events.h\"\n#include \"skeeto_local_play.h\"\n"
            "#include \"skeeto_bot_names.h\"",
            1,
        )
    text = text.replace(
        "virtual void FireGameEvent(void* ev) { HandleEvent(ev); }",
        "virtual void FireGameEvent(void* ev) { GameEventsHandle(ev); }",
    )
    for decl in (
        "void DrainDamageEventQueue(bool allowChapterSettle = false);\n",
        "bool DamageEventQueuePending();\n",
        "static void BotNameRuntimePump();\n",
        "static void BotNameRuntimeStop();\n",
        "static void LocalPlayHpShow(const wchar_t* text);\n",
        "static void LocalPlaySetCharChangeEnabled(bool enabled, const char* why);\n",
    ):
        text = text.replace(decl, "")
    text = text.replace(
        "void LocalListenMenuPickCharacter(int digit) {\n"
        "\tif (digit < 1 || digit > 8) return;\n"
        "\tconst LocalPlayCharPick& c = kLocalPlayChars[digit - 1];\n"
        "\tLocalPlayChangeSurvivor(c.prop, c.model, c.name);\n"
        "}",
        "void LocalListenMenuPickCharacter(int digit) { LocalPlayMenuPickCharacter(digit); }",
    )
    text = text.replace(
        "void LocalListenMenuSetCharChange(bool enabled) { LocalPlaySetCharChangeEnabled(enabled, \"char-menu\"); }",
        "void LocalListenMenuSetCharChange(bool enabled) { LocalPlaySetCharChangeEnabled(enabled, \"char-menu\"); }",
    )
    if "int g_witchId[8]" not in text:
        anchor = "wchar_t g_hpTipLine[160]{};"
        if anchor in text:
            text = text.replace(anchor, "extern int g_witchId[8];\n" + anchor, 1)
    if "g_offSurvCharServer" not in text:
        text = text.replace(
            "int g_offSurvivorCharacter = -1;",
            "int g_offSurvivorCharacter = -1;\nextern int g_offSurvCharServer;",
            1,
        )
    return text


def ensure_vcxproj(files: list[str]) -> None:
    text = VCXPROJ.read_text(encoding="utf-8")
    anchor = '    <ClCompile Include="core\\skeeto_si_health.cpp" />'
    block = "\n".join(f'    <ClCompile Include="core\\{name}" />' for name in files)
    for name in files:
        line = f'    <ClCompile Include="core\\{name}" />'
        if line in text:
            continue
        text = text.replace(anchor, anchor + "\n" + block, 1)
        break
    VCXPROJ.write_text(text, encoding="utf-8", newline="\n")


def main() -> None:
    write_headers()
    raw = RUNTIME.read_text(encoding="utf-8", errors="replace")
    lines = raw.splitlines(keepends=True)
    ranges = compute_ranges(lines)

    dmg_body = extract_lines(lines, ranges["damage"][0][0], ranges["damage"][1][1])
    game_body = ""
    for lo, hi in ranges["game"]:
        game_body += extract_lines(lines, lo, hi)
    local_body = ""
    for lo, hi in ranges["local_play"]:
        if lo <= hi:
            local_body += extract_lines(lines, lo, hi)
    bot_body = ""
    for lo, hi in ranges["bot"]:
        if lo <= hi:
            bot_body += extract_lines(lines, lo, hi)

    all_remove = ranges["damage"] + ranges["game"] + ranges["local_play"] + ranges["bot"]
    new_runtime = patch_runtime("".join(remove_ranges(lines, all_remove)))

    DAMAGE_QUEUE_CPP.write_text(DAMAGE_QUEUE_PREAMBLE + dmg_body, encoding="utf-8", newline="\n")
    GAME_EVENTS_CPP.write_text(GAME_EVENTS_PREAMBLE + patch_game_body(game_body), encoding="utf-8", newline="\n")
    LOCAL_PLAY_CPP.write_text(LOCAL_PLAY_PREAMBLE + patch_local_body(local_body), encoding="utf-8", newline="\n")
    BOT_NAMES_CPP.write_text(BOT_NAMES_PREAMBLE + bot_body, encoding="utf-8", newline="\n")
    RUNTIME.write_text(new_runtime, encoding="utf-8", newline="\n")

    ensure_vcxproj([
        "skeeto_damage_events_queue.cpp",
        "skeeto_game_events.cpp",
        "skeeto_local_play.cpp",
        "skeeto_bot_names.cpp",
    ])
    before = len(lines)
    after = len(new_runtime.splitlines())
    print(f"wave_f7_extract: runtime {before} -> {after} lines (-{before - after})")


if __name__ == "__main__":
    main()