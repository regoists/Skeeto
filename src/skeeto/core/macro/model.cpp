#include "macro/model.h"
#include "shared/skeeto_ui_text.h"

namespace skmacro {
const wchar_t* KeyName(int key) {
    static constexpr const wchar_t* keys[] = {
        L"—", L"0",L"1",L"2",L"3",L"4",L"5",L"6",L"7",L"8",L"9",
        L"A",L"B",L"C",L"D",L"E",L"F",L"G",L"H",L"I",L"J",L"K",L"L",L"M",
        L"N",L"O",L"P",L"Q",L"R",L"S",L"T",L"U",L"V",L"W",L"X",L"Y",L"Z",
        L"KP 0",L"KP 1",L"KP 2",L"KP 3",L"KP 4",L"KP 5",L"KP 6",L"KP 7",L"KP 8",L"KP 9",
        L"KP /",L"KP *",L"KP −",L"KP +",L"KP Enter",L"KP .",
        L"[",L"]",L";",L"'",L"\x60",L",",L".",L"/",L"\\",L"−",L"=",
        L"Enter",L"Space",L"Back",L"Tab",L"Caps",L"Num",L"Esc",L"Scroll",
        L"Ins",L"Del",L"Home",L"End",L"PgUp",L"PgDn",L"Pause",
        L"L Shift",L"R Shift",L"L Alt",L"R Alt",L"L Ctrl",L"R Ctrl",L"L Win",L"R Win",L"Menu",
        L"↑",L"←",L"↓",L"→",L"F1",L"F2",L"F3",L"F4",L"F5",L"F6",
        L"F7",L"F8",L"F9",L"F10",L"F11",L"F12",L"",L"",L"",
        L"M1",L"M2",L"M3",L"M4",L"M5",L"Wheel ↑",L"Wheel ↓"
    };
    static_assert(sizeof(keys) / sizeof(*keys) == KeyLimit);
    if (!Extended(key)) return keys[(unsigned)key < KeyLimit ? key : 0];
    static constexpr const wchar_t* functions[] = {
        L"F13",L"F14",L"F15",L"F16",L"F17",L"F18",L"F19",L"F20",L"F21",L"F22",L"F23",L"F24"
    };
    static constexpr UiTextList<Mouse6-BrowserBack> media{{
        {UiId::MacroKeyBack, L"网页后退"},
        {UiId::MacroKeyForward, L"网页前进"},
        {UiId::MacroKeyRefresh, L"刷新"},
        {UiId::MacroKeyWebStop, L"停止加载"},
        {UiId::MacroKeySearch, L"搜索"},
        {UiId::MacroKeyFavorites, L"收藏夹"},
        {UiId::MacroKeyHome, L"浏览器主页"},
        {UiId::MacroKeyMute, L"静音"},
        {UiId::MacroKeyQuieter, L"音量 −"},
        {UiId::MacroKeyLouder, L"音量 +"},
        {UiId::MacroKeyNext, L"下一首"},
        {UiId::MacroKeyPrev, L"上一首"},
        {UiId::MacroKeyStop, L"停止播放"},
        {UiId::MacroKeyPause, L"播放/暂停"},
        {UiId::MacroKeyMail, L"邮件"},
        {UiId::MacroKeyMedia, L"媒体"},
        {UiId::MacroKeyApp1, L"应用 1"},
        {UiId::MacroKeyApp2, L"应用 2"},
        {UiId::MacroKeyLeft, L"滚轮 ←"},
        {UiId::MacroKeyRight, L"滚轮 →"},
    }};
    static constexpr const wchar_t* mouse[] = {
        L"M6",L"M7",L"M8",L"M9",L"M10",L"M11",L"M12",L"M13",L"M14",L"M15",
        L"M16",L"M17",L"M18",L"M19",L"M20",L"M21",L"M22",L"M23",L"M24",L"M25",
        L"M26",L"M27",L"M28",L"M29",L"M30",L"M31",L"M32"
    };
    static_assert(sizeof(functions) / sizeof(*functions) == BrowserBack-F13);
    static_assert(sizeof(mouse) / sizeof(*mouse) == TriggerLimit-Mouse6);
    if (key < BrowserBack) return functions[key-F13];
    if (key < Mouse6) return media[key-BrowserBack];
    return mouse[key-Mouse6];
}

bool ValidCommand(const char* text, bool fromBinding) {
    if (!text || !*text || strnlen(text, CommandSize) >= CommandSize) return false;
    // kbutton reads argv[1] as the source to release. Keep that argument ours.
    if (text[0] == '+' && strchr(text, ' ')) return false;
    // The user may already have a compound *binding* (e.g. slot1; scripted_user_func ...).
    // Custom steps contain one command. Never replay unpaired +/- chains or call ourselves.
    for (const char* s = text; *s;) {
        while (*s == ' ') ++s;
        if (!*s || *s == '-' || *s == ';' || *s == '"' || (*s == '+' && s != text)) return false;
        const char* verb = s + (*s == '+');
        if (!*verb || *verb == ' ' || !_strnicmp(verb, "skeeto_macro", 12)) return false;
        while (*s && *s != ';') {
            if ((unsigned char)*s < 32 || (*s == '/' && s[1] == '/')) return false;
            ++s;
        }
        if (*s) {
            if (!fromBinding || *text == '+') return false;
            ++s;
        }
    }
    return true;
}

bool ValidMacro(const Macro& m) {
    if (m.id < 1 || m.id > MaxId || !*m.name || m.count < 1 || m.count > MaxSteps
        || (unsigned)m.mode > (unsigned)Mode::Landing || m.times < 1 || m.times > MaxCount
        || (unsigned)m.gap > MaxTime || (unsigned)m.gapJitter > MaxTime
        || (HeldMode(m.mode) && Wheel(m.chord.Main()))
        || (unsigned)m.team > (unsigned)Team::Infected || (unsigned)m.state > (unsigned)State::Down
        || (unsigned)m.server > (unsigned)Server::Remote || (unsigned)m.weapon > (unsigned)Weapon::ShotgunReload
        || (unsigned)m.actor > 8 || (m.team == Team::Any && m.actor)) return false;
    for (int i = 0; i < m.count; ++i) {
        const Step& s = m.steps[i];
        if ((unsigned)s.at > MaxTime || s.duration < 1 || s.duration > MaxTime
            || (unsigned)s.jitter > MaxTime || (unsigned)s.durationJitter > MaxTime
            || (s.key ? !Bindable(s.key) || *s.command : !ValidCommand(s.command))) return false;
    }
    return true;
}

int Conflict(const Library& lib, int index) {
    const Macro& m = lib.list[index];
    if (!m.enabled || !m.chord.size) return -1;
    for (int j = 0; j < (int)lib.list.size(); ++j) {
        const Macro& b = lib.list[j];
        if (j != index && b.enabled && b.chord.Same(m.chord) && b.team == m.team && b.actor == m.actor
            && b.state == m.state && b.server == m.server && b.weapon == m.weapon) return j;
    }
    return -1;
}

const wchar_t* PresetName(int index) {
    switch (index) {
    case 0: return UiText(UiId::MacroIdle, L"闲置换弹宏");
    case 1: return UiText(UiId::MacroSkeet, L"空爆宏");
    case 2: return UiText(UiId::MacroSlash, L"速砍宏");
    case 3: return UiText(UiId::MacroShove, L"速推宏");
    case 4: return UiText(UiId::MacroHop, L"连跳宏");
    case 5: return UiText(UiId::MacroRapid, L"鼠标连射宏");
    case 6: return UiText(UiId::MacroReload, L"自动换弹宏");
    case 7: return UiText(UiId::MacroMeds, L"一键吃药宏");
    case 8: return UiText(UiId::MacroQuickMelee, L"快速近战宏");
    default: return L"";
    }
}

Macro Preset(int index, bool useOriginalKeys) {
    // AHub's four timelines, measured from the first press. The 500 ms tail on
    // the melee preset is part of the cycle, not part of the slot 2 press.
    Macro m;
    wcscpy_s(m.name, PresetName(index));
    auto add = [&](int at, int duration, int button, const char* action) {
        Step& s = m.steps[m.count++];
        s.at = at;
        s.duration = duration;
        if (useOriginalKeys && button) s.key = button;
        else strcpy_s(s.command, action);
    };
    switch (index) {
    case 0:
        add(0, 30, 28, "+reload");
        // E was the author's personal idle bind. Never depend on it on another player's setup.
        add(50, 7, 0, "go_away_from_keyboard");
        add(207, 20, 0, "spec_next");
        m.team = Team::Survivor;
        break;
    case 1:
        add(0, 25, Mouse1, "+attack");
        add(30, 5, 2, "slot1");
        add(40, 25, Mouse1 + 1, "+attack2");
        add(70, 5, 3, "slot2");
        break;
    case 2:
        add(0, 20, Mouse1, "+attack");
        add(30, 2, 2, "slot1");
        add(52, 20, 3, "slot2");
        m.mode = Mode::Hold;
        m.gap = 500;
        break;
    case 3:
        add(0, 20, Mouse1 + 1, "+attack2");
        add(27, 7, 27, "lastinv");
        add(41, 7, 27, "lastinv");
        m.mode = Mode::Hold;
        break;
    case 4:
        add(0, 17, 0, "+jump");
        m.mode = Mode::Landing;
        m.gap = 50;
        break;
    case 5: case 6: {
        // These conditions refer to game actions, even on a remapped keyboard.
        const bool rapid = index == 5;
        add(0, rapid ? 10 : 24, 0, rapid ? "+attack" : "+reload");
        m.mode = rapid ? Mode::Hold : Mode::Toggle;
        m.gap = rapid ? 40 : 226;
        m.team = Team::Survivor;
        m.state = State::Standing;
        m.weapon = rapid ? Weapon::PistolRapid : Weapon::ShotgunReload;
        break;
    }
    case 7: case 8:
        add(0, 10, 0, index == 7 ? UseMeds : QuickMelee);
        m.team = Team::Survivor;
        m.state = State::Standing;
        break;
    }
    return m;
}
}
