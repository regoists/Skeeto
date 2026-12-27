#include "macro/skeeto_macro.h"
#include "macro/session.h"
#include "macro/extra_input.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "menu/shell/skeeto_menu_input_runtime.h"
#include "shared/skeeto_inline_edit.h"
#include "ui_main/skeeto_mainui_background.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include <cstdio>

namespace skmacro {
namespace {
Library library;
Timeline timeline({Binding, EngClientCmdUnrestricted});
Player player;
PlayerReads needs;
bool active = false;
bool armed = false, owned[KeyLimit]{}, trigger[TriggerLimit]{};
extra::Watch watch = extra::Watch::Off;
unsigned mapEpoch = 0;
enum class Page { Closed, Opening, Editing, HomePaused, Hiding, Recording, Interrupted };
Page page = Page::Closed;
Time transition = 0;
Take take;
bool back = false, home = false, saveMaster = false;
struct Pending {
    int id, source;
    bool release;
    Time at;
    int weaponHandle;
};
Pending queue[32]{};
int queued = 0;
bool overflowed = false;

void Index() {
    active = false;
    needs = {};
    watch = extra::Watch::Off;
    memset(trigger, 0, sizeof(trigger));
    if (!library.enabled) return;
    for (const Macro& m : library.list) {
        if (!m.enabled) continue;
        active = true;
        trigger[m.chord.Main()] = true;
        for (int i=0;i<m.chord.size;++i) {
            int key=m.chord.keys[i];
            if (key>=Mouse6) watch=extra::Watch::KeysAndMouse;
            else if (Extended(key) && watch==extra::Watch::Off) watch=extra::Watch::Keys;
        }
        needs.weapon |= m.weapon != Weapon::Any;
        needs.server |= m.server != Server::Any;
        needs.rapid |= m.weapon == Weapon::PistolRapid;
        needs.reload |= m.weapon == Weapon::ShotgunReload;
    }
}
void Show(bool resume) {
    editor::Open(library, resume);
    page = Page::Opening;
    transition = Now();
    MenuForceClose();
    if (BackgroundConsoleOpen()) EngClientCmdUnrestricted("hideconsole");
    if (!home && !EngGameUiVisible()) EngClientCmdUnrestricted("gameui_activate");
}
void Abandon() {
    extra::Listen(extra::Watch::Off);
    page = Page::Closed;
    back = false;
    editor::End();
}
void FinishTake(Time now) {
    take.Finish(now);
    Show(true);
    editor::Recorded(take);
}

void Drain(Time now) {
    // Suspend the whole chord on focus/scene loss. Held keys never restart a loop.
    if (overflowed) { Stop(); return; }
    for (int i = 0; i < queued; ++i) {
        const auto& e = queue[i];
        if (e.release) { timeline.Release(e.id, e.source); continue; }
        int index = library.Index(e.id);
        if (index < 0) continue;
        const Macro& m = library.list[index];
        if (!m.enabled || !player.Matches(m)) continue;
        if (SmartWeapon(m.weapon) && e.weaponHandle != player.weaponHandle) continue;
        timeline.Start(m, e.source, SmartWeapon(m.weapon) ? now : e.at, e.weaponHandle);
    }
    queued = 0;
    timeline.Pump(now, Down, player);
    if (timeline.error != Timeline::Error::None) {
        static Time last = 0;
        if (!last || now - last >= 3000) {
            ConEcho(timeline.error == Timeline::Error::Full ? "Skeeto macro: too many simultaneous actions."
                : "Skeeto macro: unbound or unsupported key. Check the step in skeeto_macro_editor.");
            last = now;
        }
        timeline.error = Timeline::Error::None;
    }
}
}

void Startup(const wchar_t* root) {
    storage::Load(root, library);
    timeline.Seed((unsigned)Now());
    Index();
}
bool Enabled() { return library.enabled; }
bool NeedsShotgunCapacity() { return needs.reload; }

void Stop() {
    extra::Listen(extra::Watch::Off);
    timeline.Stop();
    armed = overflowed = false;
    queued = 0;
    // Keep release ownership. Source still routes our consumed downs back here.
}
bool Apply(const Library& draft) {
    if (!storage::Save(draft)) return false;
    Stop();
    library = draft;
    Index();
    return true;
}
bool SetEnabled(bool value) {
    if (library.enabled == value) return true;
    if (page != Page::Closed || !storage::Writable()) return false;
    if (!value) Stop();
    library.enabled = value;
    // A second toggle can arrive before the worker finishes the previous write.
    saveMaster = !storage::Save(library);
    Index();
    return true;
}

bool EditorWanted() { return page == Page::Opening || page == Page::Editing; }
void SuspendEditorInput(bool nativeHome) {
    if (!EditorWanted()) return;
    back = false;
    extra::Listen(extra::Watch::Off);
    editor::ResetView();
    // Shift+Tab hands the homepage back to Valve until the user resumes Skeeto.
    if (nativeHome && home) page = Page::HomePaused;
}
bool CapturesMenuKeys() {
    return EditorWanted() || page == Page::Recording || owned[53]; // KEY_LBRACKET
}
void OpenEditor() {
    if (page != Page::Closed) return;
    home = g_mainUiOwned && !EngConnected();
    if (!g_run.load() || !SkeetoFeaturesOn() || (!home && (!EngConnected() || !EngInGame())) || EngDrawingLoading()) {
        ConEcho("Skeeto macro: open the editor after entering a map.");
        return;
    }
    Stop();
    Show(false);
}
void CloseEditor() {
    Abandon();
    if (!home) EngClientCmdUnrestricted("gameui_hide");
}
void Record() {
    if (page != Page::Editing || home) return;
    editor::Suspend();
    transition = Now();
    page = Page::Hiding;
    EngClientCmdUnrestricted("gameui_hide");
}

void Status() {
    char line[256]{};
    sprintf_s(line, "Skeeto macro: %s, %u items. skeeto_macro_editor | skeeto_macro on/off/<id> | +skeeto_macro <id> | skeeto_macro_stop",
        Enabled() ? "on" : "off", (unsigned)library.list.size());
    ConEcho(line);
    for (const auto& m : library.list) {
        char name[192]{};
        WideCharToMultiByte(CP_UTF8, 0, m.name, -1, name, sizeof(name), nullptr, nullptr);
        sprintf_s(line, "#%d  %s  %s  (%d)", m.id, m.enabled ? "on" : "off", name, m.count);
        ConEcho(line);
    }
}

void SessionCommand(int id, int source, bool release) {
    if (!armed) return;
    if (queued == _countof(queue)) { overflowed = true; return; }
    queue[queued++] = {id, source, release, Now(), player.weaponHandle};
}

static bool TriggerPress(int key) {
    if (!armed || !trigger[key] || overflowed) return false;
    int i = Match(library, player, key, Down);
    if (i < 0) return false;
    const Macro& m = library.list[i];
    SessionCommand(m.id, key, false);
    return !m.pass && !overflowed;
}

bool extra::Trigger(int key, bool down) {
    if (!down) {
        if (armed && trigger[key]) SessionCommand(0,key,true);
        return false;
    }
    return !g_menuVisible && SkeetoFeaturesOn() && TriggerPress(key);
}

bool KeyEvent(int key, int event) {
    if ((unsigned)key >= KeyLimit || (event != 0 && event != 1)) return false;
    if (!event) {
        const bool consumed = owned[key];
        owned[key] = false;
        if (page == Page::Recording) take.Up(key, Now());
        if (consumed && armed) SessionCommand(0, key, true);
        return consumed;
    }
    owned[key] = false;
    if (!armed && page != Page::Recording && page != Page::Editing) return false;
    if (!SkeetoFeaturesOn()) return false;
    if (page == Page::Editing) {
        if (key != Escape || g_menuVisible || !Foreground() || BackgroundConsoleOpen()) return false;
    } else if ((page != Page::Recording && !trigger[key]) || !InPlay()) return false;
    if (key == Escape && (page == Page::Recording || page == Page::Editing) && !skedit::Active()) {
        back = true;
        return owned[key] = true;
    }
    if (page == Page::Recording) {
        if (!back) take.Down(key, Now());
        return false;
    }
    return owned[key] = Bindable(key) && TriggerPress(key);
}

void Pump(bool live, bool gameUi, unsigned epoch, bool gamePanel) {
    if (storage::Busy()) {
        static Macro imported;
        storage::Result result = storage::Poll(imported);
        if (result != storage::Result::None) {
            if (saveMaster) saveMaster = !storage::Save(library);
            else {
                if (result == storage::Result::SaveFailed) ConEcho("Skeeto macro: failed to save macros/current.json.");
                if (EditorWanted() || page == Page::HomePaused) editor::Notify(result, imported);
            }
        }
    }
    if (!active && page == Page::Closed) { mapEpoch = epoch; return; }
    if (extra::LostFocus()) {
        if (EditorWanted()) SuspendEditorInput();
        else Stop();
    }
    const bool changed = epoch != mapEpoch;
    mapEpoch = epoch;
    if (page == Page::HomePaused) {
        if (!g_mainUiOwned && !EngConnected() && SkeetoFeaturesOn()) return;
        page = Page::Opening;
    }
    // Ownership survives in-game-only Paint passes. The frame's draw bit does not.
    if (EditorWanted() && home && g_mainUiOwned && !EngConnected() && SkeetoFeaturesOn()) {
        InputReady();
        page = Page::Editing;
        if (back) { back = false; editor::Back(); }
        return;
    }
    if (!live || changed || (home && EditorWanted()) || !SkeetoFeaturesOn()) {
        Stop();
        if (page != Page::Closed) Abandon();
        return;
    }
    const Time now = Now();
    if (EditorWanted()) {
        if (gameUi) {
            page = Page::Editing;
            InputReady();
            if (back) { back = false; editor::Back(); }
        } else if (page == Page::Editing || now - transition > 2000) Abandon();
        return;
    }
    if (page == Page::Hiding && gameUi) {
        if (now - transition > 2000) Show(true);
        return;
    }
    if (gameUi || !InputReady() || !InPlay()) {
        Stop();
        // Never capture typing after a chat/focus change, or erase the draft
        // the user was editing. Return with the old timeline once focus returns.
        if (page == Page::Hiding || page == Page::Recording) {
            page = Page::Interrupted;
            back = false;
        }
        if (page == Page::Interrupted && gameUi && Foreground() && !BackgroundConsoleOpen()) Show(true);
        return;
    }
    if (page == Page::Interrupted) { Show(true); return; }
    if (page == Page::Hiding) {
        // Do not record the click on the editor's record button.
        if (Down(Mouse1) && now - transition < 1500) return;
        take.Begin(now);
        page = Page::Recording;
    }
    if (page == Page::Recording) {
        for (int i = 1; i < KeyLimit; ++i)
            if (take.pending[i] && !Down(i)) take.Up(i, now);
        if (back || now - take.origin >= MaxTime || take.count == MaxSteps) {
            back = false;
            FinishTake(now);
        } else if (gamePanel) editor::RecordingHud(take.count, now - take.origin);
        return;
    }
    if (!gamePanel) return;
    if (!ReadPlayer(player, needs, timeline.IdleHandoff(now))) { Stop(); return; }
    armed = player.team != Team::Any;
    extra::Listen(armed ? watch : extra::Watch::Off);
    Drain(now);
}
}
