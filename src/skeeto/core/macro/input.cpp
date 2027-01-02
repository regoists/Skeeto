#include "bus/helpers/skeeto_weapon_readout.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_recv_table.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_cvar.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "macro/session.h"
#include "macro/skeeto_macro.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/skeeto_paint_boundary.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/skeeto_game_window.h"
#include "clientux/system/skeeto_semi_weapon.h"
#include "clientux/system/skeeto_hold_to_fire_externs.h"
#include "bus/engine/skeeto_netvars.h"
#include "platform/skeeto_player_resource.h"
#include "platform/skeeto_inline_edit.h"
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
int inSwing = -1;
std::atomic<unsigned> medicineSerial{0};
}

void ResolveClass(ClientClass* cc) {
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

bool Foreground() {
    const HWND game = ResolveGameWindow(GameWindowLookup::Published);
    return game && GetForegroundWindow() == game;
}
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
        if (EntReadHandleIndex(me, field) > 0) return false;
    return true;
}

static void Equipped(Player& p, void* me, const PlayerReads& needs) {
    if (!EntRead(me, g_offActiveWeapon, &p.weaponHandle)) return;
    void* weapon = EntFromHandleStrict(p.weaponHandle);
    if (!weapon) return;
    const int index = EntIndexFromHandle(p.weaponHandle);
    const char* cn = EntNetClassName(index);
    const int kind = WeaponKindAtEntity(index, cn);
    p.weapon = Family(kind);
    if (p.team != Team::Survivor || p.state != State::Standing) return;
    // Hold-to-fire emits physical input, which also reaches KeyEvent.
    // Let its bindings pass through instead of pulsing the same action twice.
    if (needs.rapid && !g_optClientHoldSemiFire && HoldSemiWeaponAllowed(index, kind, cn)) {
        unsigned char loading = 0;
        int clip = 0;
        p.rapidReady = EntRead(weapon,g_offClip1,&clip) && clip > 0
            && EntRead(weapon,g_offInReload,&loading) && !loading && HandsFree(me);
    }
}

static const char* Slot(int kind) {
    if (WeaponIsPrimary(kind)) return "slot1";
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
        const int item = WeaponKindAtEntity(idx, EntNetClassName(idx));
        if (kind == Quick::Melee ? item == TW_Melee : item == TW_Pills || item == TW_Adren) {
            gear.target = h;
            gear.targetIndex = i;
        } else if (kind == Quick::Melee ? WeaponIsPrimary(item) : h == gear.original) {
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

bool ReadPlayer(Player& p, const PlayerReads& needs, bool allowIdle) {
    p = Player{};
    int slot = EngLocal();
    void* me = slot > 0 ? EntGet(slot) : nullptr;
    int team = 0, actor = 0;
    unsigned char life = 0, down = 0;
    if (!EntRead(me, g_offTeam, &team)) return false;
    if (team == 1) {
        if (allowIdle) {
            PlayerInfo self{};
            p.ownIdleBot = EngPlayerInfo(slot, &self) && TabPrOwnIdleBot(me, self.userid);
        }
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
