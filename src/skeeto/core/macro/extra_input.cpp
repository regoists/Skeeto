#include "macro/extra_input.h"
#include "macro/session.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_game_window.h"
#include <commctrl.h>
#include <intrin.h>
#pragma comment(lib, "comctl32.lib")

namespace skmacro::extra {
unsigned MouseState::Update(std::uintptr_t device, unsigned bits) {
    unsigned delta = (bits ^ held) & ~31u;
    const unsigned before = held;
    while (delta) {
        unsigned long bit;
        _BitScanForward(&bit, delta);
        delta &= delta - 1;
        if (bits & (1u << bit)) {
            owner[bit-5] = device;
            held |= 1u << bit;
        } else if (owner[bit-5] == device) {
            held &= ~(1u << bit);
        }
    }
    return before ^ held;
}

namespace {
HWND window = nullptr;
Watch watch = Watch::Off;
MouseState mouse;
bool lost = false;
struct Button {
    bool held = false, consumed = false;
    unsigned presses = 0;
};
Button buttons[TriggerLimit-F13]{};
void Reset() {
    for (auto& button : buttons) button.held = button.consumed = false;
    mouse = {};
}

bool Edge(int key, bool down) {
    Button& b = buttons[key-F13];
    if (b.held == down) return b.consumed;
    b.held = down;
    if (!down) {
        bool consumed = b.consumed;
        b.consumed = false;
        if (watch != Watch::Capture) Trigger(key, false);
        return consumed;
    }
    if (lost || !Foreground()) return false;
    ++b.presses;
    b.consumed = watch == Watch::Capture || Trigger(key, true);
    return b.consumed;
}

void RawMouse(LPARAM lp) {
    // Observe an existing registration. RegisterRawInputDevices here would
    // take the mouse away from the engine. Some drivers leave this mask zero.
    RAWINPUT raw{};
    UINT size = sizeof(raw);
    UINT count = GetRawInputData((HRAWINPUT)lp, RID_INPUT, &raw, &size, sizeof(raw.header));
    if (count == (UINT)-1 || count < offsetof(RAWINPUT, data)+sizeof(RAWMOUSE)
        || raw.header.dwType != RIM_TYPEMOUSE) return;
    unsigned changed = mouse.Update((std::uintptr_t)raw.header.hDevice, raw.data.mouse.ulRawButtons);
    while (changed) {
        unsigned long bit;
        _BitScanForward(&bit, changed);
        changed &= changed - 1;
        Edge(Mouse6+bit-5, (mouse.held & (1u << bit)) != 0);
    }
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (msg == WM_NCDESTROY) {
        RemoveWindowSubclass(hwnd,WindowProc,id);
        if (hwnd == window) {
            window = nullptr;
            watch = Watch::Off;
            Reset();
            lost = true;
        }
    } else if (hwnd == window && watch != Watch::Off && g_run.load(std::memory_order_relaxed)) {
        switch (msg) {
        case WM_KILLFOCUS:
            Reset();
            lost = true;
            break;
        case WM_KEYDOWN: case WM_SYSKEYDOWN: case WM_KEYUP: case WM_SYSKEYUP: {
            int key;
            if (wp >= VK_F13 && wp <= VK_F24) key = F13 + int(wp - VK_F13);
            else if (wp >= VK_BROWSER_BACK && wp <= VK_LAUNCH_APP2) key = BrowserBack + int(wp - VK_BROWSER_BACK);
            else break;
            const bool down = msg == WM_KEYDOWN || msg == WM_SYSKEYDOWN;
            if (down && (lp & (1u<<30)) && !Held(key)) break;
            if (Edge(key,down)) return 0;
            break;
        }
        case WM_MOUSEHWHEEL: {
            const int delta = GET_WHEEL_DELTA_WPARAM(wp);
            if (!delta) break;
            const int key = WheelLeft + (delta > 0);
            bool consumed = Edge(key,true);
            Edge(key,false);
            if (consumed) return 0;
            break;
        }
        case WM_INPUT:
            if (watch != Watch::Keys && GET_RAWINPUT_CODE_WPARAM(wp) == RIM_INPUT) RawMouse(lp);
            break;
        }
    }
    return DefSubclassProc(hwnd,msg,wp,lp);
}
}

bool Listen(Watch mode) {
    HWND target = mode == Watch::Off ? nullptr : g_gameHwnd;
    if (window && target != window) {
        RemoveWindowSubclass(window,WindowProc,1);
        window = nullptr;
        watch = Watch::Off;
        Reset();
    }
    if (mode == Watch::Off) return true;
    if (!window) {
        if (!target || GetWindowThreadProcessId(target,nullptr) != GetCurrentThreadId()
            || !SetWindowSubclass(target,WindowProc,1,0)) return false;
        window = target;
    }
    if (mode != watch) Reset();
    watch = mode;
    return true;
}

bool Held(int key) { return buttons[key-F13].held; }
unsigned Presses(int key) { return buttons[key-F13].presses; }
bool LostFocus() { bool flag=lost; lost=false; return flag; }
}
