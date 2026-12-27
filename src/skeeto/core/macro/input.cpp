#include "macro/session.h"
#include "macro/skeeto_macro.h"
#include "macro/extra_input.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_game_window.h"
#include "clientux/system/skeeto_hold_to_fire.h"
#include "clientux/system/skeeto_hold_to_fire_externs.h"
#include "clientux/system/skeeto_netvars.h"
#include "hud/ammo/skeeto_weapon_capacity.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/team/skeeto_team_roster.h"
#include "platform/skeeto_player_resource.h"
#include "shared/skeeto_inline_edit.h"
#include "ui_main/skeeto_mainui_background.h"
#include <chrono>

namespace skmacro {
namespace {
struct Buttons {
    void* api = nullptr;
    bool (__thiscall* held)(void*, int) = nullptr;
    int (__thiscall* pressed)(void*, int) = nullptr;
};
Buttons buttons;
int observerTarget = -1, inSwing = -1;
std::atomic<unsigned> medicineSerial{0};
}

void ResolveClass(ClientClass* cc) {
    if (!strcmp(cc->name, "CTerrorPlayer"))
        observerTarget = FindOffset(cc->table, "m_hObserverTarget");
    if (!strcmp(cc->name, "CTerrorMeleeWeapon"))
        inSwing = FindOffset(cc->table, "m_bInMeleeSwing");
}

void OnMedicineUse(int userId) {
    // Both completion and a refused dose end the pending use.
    if (userId > 0 && userId == g_localUserId)
        medicineSerial.fetch_add(1, std::memory_order_relaxed);
}

Time Now() {
    using namespace std::chrono;
    return (Time)duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count();
}

bool InputReady() {
    // InputSystemVersion001 is process-lived. Resolve on first use, on Paint.
    if (buttons.api) return true;
    void* api = GetIface("inputsystem.dll", "InputSystemVersion001");
    if (!api || !IfaceAlive(api)) return false;
    void* held = VGet(api, 11);
    void* pressed = VGet(api, 12);
    if (!IsExec(held) || !IsExec(pressed)) return false;
    buttons = {api, (decltype(buttons.held))held, (decltype(buttons.pressed))pressed};
    return true;
}
bool Down(int key) {
    if (Extended(key)) return extra::Held(key);
    return buttons.api && (unsigned)key < KeyLimit && buttons.held(buttons.api, key);
}
int PressTick(int key) {
    return buttons.api && (unsigned)key < KeyLimit ? buttons.pressed(buttons.api, key) : 0;
}

const char* Binding(int key) {
    if (!Bindable(key) || !g_engine || !IfaceAlive(g_engine)) return nullptr;
    // VEngineClient013::Key_BindingForKey. The result is borrowed until the next rebind.
    using Fn = const char*(__thiscall*)(void*, int);
    auto fn = (Fn)VGet(g_engine, 23);
    return fn && IsExec((void*)fn) ? fn(g_engine, key) : nullptr;
}

bool Foreground() { return g_gameHwnd && GetForegroundWindow() == g_gameHwnd; }
bool InPlay() {
    if (!Foreground() || g_menuVisible || skedit::Active()
        || g_hudPostMissionQuiet || BackgroundConsoleOpen()) return false;
    static void* chat = nullptr;
    if (!chat) chat = CvarFind("cl_chat_active");
    return chat && ConVarReadIntBounded(chat, 0, 16) == 0 && !(Down(67) && (Down(79) || Down(80)));
}

static Weapon Family(int kind) {
    switch (kind) {
    case TW_Pistol: case TW_Magnum: return Weapon::Pistol;
    case TW_Melee: case TW_Saw: return Weapon::Melee;
    case TW_Smg: case TW_SmgS: case TW_Mp5: return Weapon::Smg;
    case TW_Pump: case TW_Chrome: case TW_Auto: case TW_Spas: return Weapon::Shotgun;
    case TW_M16: case TW_Ak: case TW_Scar: case TW_Sg: case TW_M60: return Weapon::Rifle;
    case TW_Hunt: case TW_Mil: case TW_Scout: case TW_Awp: return Weapon::Sniper;
    case TW_GL: return Weapon::Primary;
    case TW_Molly: case TW_Pipe: case TW_Bile: return Weapon::Throwable;
    default: return Weapon::Any;
    }
}

static bool HandsFree(void* me) {
    unsigned char gun = 0, mounted = 0, hanging = 0;
    int action = 0;
    if (!EntRead(me, g_offTpsMountedGun, &gun) || gun
        || !EntRead(me, g_offTpsMountedWeapon, &mounted) || mounted
        || !EntRead(me, g_offHanging, &hanging) || hanging
        || !EntRead(me, g_offUseAction, &action) || action) return false;
    for (int field : {g_offReviveTarget, g_offTongueOwner, g_offJockeyAttacker,
                      g_offPounceAttacker, g_offCarryAttacker, g_offPummelAttacker})
        if (TeamHudReadHandleIdx(me, field) > 0) return false;
    return true;
}

static void Equipped(Player& p, void* me, const PlayerReads& needs) {
    if (!EntRead(me, g_offActiveWeapon, &p.weaponHandle)) return;
    void* weapon = EntFromHandleStrict(p.weaponHandle);
    if (!weapon) return;
    const int index = EntIndexFromHandle(p.weaponHandle);
    p.weaponKind = TeamHudWepKindCorrected(index, EntNetClassName(index));
    p.weapon = Family(p.weaponKind);
    if (p.team != Team::Survivor || p.state != State::Standing) return;
    // The legacy features emit physical input, which also reaches KeyEvent.
    // Let their bindings pass through instead of pulsing the same action twice.
    if (needs.rapid && p.weapon == Weapon::Pistol && !g_optClientHoldSemiFire) {
        unsigned char loading = 0;
        int clip = 0;
        p.rapidReady = EntRead(weapon,g_offClip1,&clip) && clip > 0
            && EntRead(weapon,g_offInReload,&loading) && !loading && HandsFree(me);
    }
    if (needs.reload && p.weapon == Weapon::Shotgun) {
        const bool pump = p.weaponKind == TW_Pump || p.weaponKind == TW_Chrome;
        p.reloadAvailable = !(pump ? g_optShotgunReloadPump : g_optShotgunReloadAuto);
    }
}

bool ShotgunReady(const Player& p) {
    void* weapon = EntFromHandleStrict(p.weaponHandle);
    void* me = EntGet(EngLocal());
    unsigned char loading = 0;
    int clip = 0, type = 0, reserve = 0;
    return EntRead(weapon,g_offInReload,&loading) && !loading
        && EntRead(weapon,g_offClip1,&clip) && clip >= 0 && clip < WeaponClipCapacity(weapon,p.weaponKind)
        && EntRead(weapon,g_offAmmoType,&type) && (unsigned)type < 32 && g_offAmmo >= 0
        && EntRead(me,g_offAmmo+4*type,&reserve) && reserve > 0
        && HandsFree(me) && ShotgunReloadActionReady(weapon);
}

static const char* Slot(int kind) {
    if (TeamHudIsPrimary(kind)) return "slot1";
    if (kind >= TW_Pistol && kind <= TW_Saw) return "slot2";
    if (kind >= TW_Molly && kind <= TW_Bile) return "slot3";
    if (kind >= TW_Kit && kind <= TW_Inc) return "slot4";
    return nullptr;
}

bool SelectGear(Quick kind, Gear& gear) {
    void* me = EntGet(EngLocal());
    if (g_offMyWeapons < 0 || !EntRead(me, g_offActiveWeapon, &gear.original)
        || !EntFromHandleStrict(gear.original) || !HandsFree(me)) return false;
    // m_hMyWeapons is a handle array, not an inventory slot table.
    for (int i = 0; i < 64; ++i) {
        int h = 0;
        if (!EntRead(me, g_offMyWeapons + i*4, &h)) return false;
        if (!h || h == -1 || !EntFromHandleStrict(h)) continue;
        const int idx = EntIndexFromHandle(h);
        const int item = TeamHudWepKindCorrected(idx, EntNetClassName(idx));
        if (kind == Quick::Melee ? item == TW_Melee : item == TW_Pills || item == TW_Adren) {
            gear.target = h;
            gear.targetIndex = i;
        } else if (kind == Quick::Melee ? TeamHudIsPrimary(item) : h == gear.original) {
            gear.back = h;
            gear.backIndex = i;
            gear.backSlot = Slot(item);
        }
        if (gear.target && (gear.back || (kind == Quick::Meds && gear.original == gear.target))) break;
    }
    return gear.target && (gear.backSlot || (kind == Quick::Meds && gear.original == gear.target));
}

bool ReadWeaponFrame(Quick kind, const Gear& gear, WeaponFrame& frame) {
    void* me = EntGet(EngLocal());
    if (!EntRead(me, g_offActiveWeapon, &frame.current) || !HandsFree(me)) return false;
    auto owns = [me](int i, int expected) {
        int h = 0;
        return i >= 0 && EntRead(me, g_offMyWeapons + i*4, &h) && h == expected
            ? EntFromHandleStrict(h) : nullptr;
    };
    frame.medicine = medicineSerial.load(std::memory_order_relaxed);
    frame.canReturn = owns(gear.backIndex, gear.back) != nullptr;
    if (frame.current != gear.target) return true;
    void* weapon = owns(gear.targetIndex, gear.target);
    float nextAttack = 0;
    if (!EntRead(weapon, g_offNextPrimaryAttack, &frame.nextPrimary)
        || !EntRead(me, g_offNextAttack, &nextAttack)) return false;
    const float now = EngClientCurTime();
    frame.ready = now > 0 && nextAttack <= now && frame.nextPrimary <= now;
    if (kind == Quick::Melee && inSwing >= 0) {
        unsigned char swing = 0;
        if (!EntRead(weapon, inSwing, &swing)) return false;
        frame.swinging = swing != 0;
    }
    return true;
}

static bool OwnIdleBot(void* me, int slot) {
    int mode = 0, target = 0;
    if (!EntRead(me, g_offObserverMode, &mode) || mode <= 0
        || !EntRead(me, observerTarget, &target) || !EntFromHandleStrict(target)) return false;
    const int bot = EntIndexFromHandle(target);
    PlayerInfo self{}, info{};
    return EngPlayerInfo(slot, &self) && self.userid > 0 && EngPlayerInfo(bot, &info)
        && TabPrIdleOwner(bot, info.userid) == self.userid;
}

bool ReadPlayer(Player& p, const PlayerReads& needs, bool allowIdle) {
    p = Player{};
    int slot = EngLocal();
    void* me = slot > 0 ? EntGet(slot) : nullptr;
    int team = 0, actor = 0;
    unsigned char life = 0, down = 0;
    if (!EntRead(me, g_offTeam, &team)) return false;
    if (team == 1) {
        if (allowIdle) p.ownIdleBot = OwnIdleBot(me, slot);
        return allowIdle;
    }
    if ((team != 2 && team != 3) || !EntRead(me, g_offLifeState, &life) || life != 0) return false;
    p.team = team == 2 ? Team::Survivor : Team::Infected;
    int flags = 0;
    if (EntRead(me, g_offFlags, &flags)) p.grounded = flags & 1;
    if (EntRead(me, g_offIsIncapacitated, &down)) p.state = down ? State::Down : State::Standing;
    if (EntRead(me, team == 2 ? g_offSurvivorCharacter : g_offZombieClass, &actor))
        p.actor = actor + (team == 2 ? 1 : 0);
    if (needs.weapon) Equipped(p,me,needs);
    if (needs.server) p.server = ListenDetectHost() ? Server::Local : Server::Remote;
    return true;
}
}
