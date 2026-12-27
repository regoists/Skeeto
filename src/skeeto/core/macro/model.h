#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <cwchar>
#include <vector>

// The original range stores Source ButtonCodes. Extra triggers live in a
// separate namespace and are never passed to a Source input/binding lookup.
namespace skmacro {
constexpr int MaxMacros = 48, MaxSteps = 96, MaxKeys = 12;
constexpr int MaxTime = 120000, MaxCount = 999, MaxId = 99999999;
constexpr int KeyLimit = 114, Escape = 70, Mouse1 = 107, WheelUp = 112;
constexpr int F13 = 256, BrowserBack = F13 + 12, WheelLeft = BrowserBack + 18;
constexpr int Mouse6 = WheelLeft + 2, TriggerLimit = Mouse6 + 27;
constexpr bool Extended(int k) { return k >= F13 && k < TriggerLimit; }
constexpr int CommandSize = 160;
enum class Mode { Once, Hold, Toggle, Count, Landing };
constexpr bool HeldMode(Mode mode) { return mode == Mode::Hold || mode == Mode::Landing; }
enum class Team { Any, Survivor, Infected };
enum class State { Any, Standing, Down };
enum class Weapon {
    Any, Primary, Secondary, Melee, Pistol, Shotgun, Rifle, Smg, Sniper, Throwable,
    PistolRapid, ShotgunReload
};
constexpr bool SmartWeapon(Weapon w) { return w == Weapon::PistolRapid || w == Weapon::ShotgunReload; }
enum class Server { Any, Local, Remote };

constexpr bool Wheel(int key) {
    return key == WheelUp || key == WheelUp + 1 || key == WheelLeft || key == WheelLeft + 1;
}
constexpr bool Bindable(int key) {
    // Esc is always available to leave capture/recording. 104..106 are LED events.
    return key > 0 && key < KeyLimit && key != Escape && !(key >= 104 && key <= 106);
}
const wchar_t* KeyName(int key);

struct Chord {
    int size = 0;
    int keys[MaxKeys]{};
    int Main() const { return size ? keys[size - 1] : 0; }
    bool Has(int k) const {
        for (int i = 0; i < size; ++i) if (keys[i] == k) return true;
        return false;
    }
    bool Append(int k) {
        if (size >= MaxKeys || (!Bindable(k) && !Extended(k)) || Has(k) || Wheel(Main())) return false;
        keys[size++] = k;
        return true;
    }
    bool Same(const Chord& other) const {
        if (size != other.size || Main() != other.Main()) return false;
        for (int i = 0; i < size; ++i) if (!other.Has(keys[i])) return false;
        return true;
    }
    template<class Down> bool Held(Down down, bool includeMain) const {
        for (int i = 0; i < size - (includeMain ? 0 : 1); ++i) if (!down(keys[i])) return false;
        return true;
    }
};

struct Step {
    int at = 0, duration = 30;
    int jitter = 0, durationJitter = 0;
    int key = 0; // Nonzero: look up this key's live game binding at the press edge.
    char command[CommandSize]{};
};

// These actions live in the macro player. Never forward the tokens to Source.
enum class Quick { None, Meds, Melee };
inline constexpr char UseMeds[] = "@use_meds", QuickMelee[] = "@quick_melee";
inline Quick QuickStep(const Step& step) {
    if (step.command[0] != '@') return Quick::None;
    if (!strcmp(step.command,UseMeds)) return Quick::Meds;
    if (!strcmp(step.command,QuickMelee)) return Quick::Melee;
    return Quick::None;
}

struct Macro {
    int id = 0;
    wchar_t name[48]{};
    bool enabled = true, pass = false;
    Chord chord;
    Mode mode = Mode::Once;
    int times = 3, gap = 0, gapJitter = 0;
    Team team = Team::Any;
    State state = State::Any;
    Weapon weapon = Weapon::Any;
    Server server = Server::Any;
    int actor = 0; // 1..8 survivor index + 1, or infected class for infected filters
    int count = 0;
    Step steps[MaxSteps]{};
    int Length() const {
        int end = 0;
        for (int i = 0; i < count; ++i) end = std::max(end, steps[i].at + steps[i].duration);
        return end;
    }
    bool Repeat() const { return HeldMode(mode) || mode == Mode::Toggle; }
};

struct Library {
    bool enabled = false;
    int next = 1;
    std::vector<Macro> list;
    int Index(int id) const {
        for (size_t i = 0; i < list.size(); ++i) if (list[i].id == id) return (int)i;
        return -1;
    }
    bool Add(Macro& m) {
        if (list.size() >= MaxMacros || next > MaxId) return false;
        m.id = next++;
        list.push_back(m);
        return true;
    }
};

struct Player {
    Team team = Team::Any;
    State state = State::Any;
    Weapon weapon = Weapon::Any;
    Server server = Server::Any;
    int actor = 0;
    int grounded = -1; // unknown, airborne, on ground
    int weaponHandle = 0, weaponKind = 0;
    bool rapidReady = false, reloadAvailable = false;
    bool ownIdleBot = false;
    bool MatchesPlayer(const Macro& m) const {
        if (m.mode == Mode::Landing && grounded < 0) return false;
        return team != Team::Any && (m.team == Team::Any || m.team == team)
            && (m.state == State::Any || m.state == state)
            && (m.server == Server::Any || m.server == server)
            && (!m.actor || m.actor == actor);
    }
    bool Matches(const Macro& m) const {
        if (!MatchesPlayer(m)) return false;
        if (m.weapon == Weapon::Primary)
            return weapon == Weapon::Primary || (weapon >= Weapon::Shotgun && weapon <= Weapon::Sniper);
        if (m.weapon == Weapon::Secondary) return weapon == Weapon::Melee || weapon == Weapon::Pistol;
        if (SmartWeapon(m.weapon)) {
            if (team != Team::Survivor || state != State::Standing || !weaponHandle) return false;
            return m.weapon == Weapon::PistolRapid ? weapon == Weapon::Pistol && rapidReady
                                                   : weapon == Weapon::Shotgun && reloadAvailable;
        }
        return m.weapon == Weapon::Any || m.weapon == weapon;
    }
};

bool ValidCommand(const char* text, bool fromBinding = false);
bool ValidMacro(const Macro& m);
int Conflict(const Library& lib, int index);
constexpr int PresetCount = 9;
const wchar_t* PresetName(int index);
Macro Preset(int index, bool useOriginalKeys);
}
