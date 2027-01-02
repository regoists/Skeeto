// No game, real keyboard, foreground desktop or system clipboard access.
#include <windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <thread>
#include "shared/skeeto_inline_edit.h"
#include "bus/helpers/skeeto_surf_helpers.h"

// Check the painted viewport and focus separately from native edit state.
static wchar_t painted[128];
void SurfColor(int, int, int, int) {}
void SurfFill(int x, int y, int r, int b) {
    assert(x >= 10 && r <= 110 && y >= 30 && b <= 60);
}
int SurfTextWFont(unsigned long, const wchar_t* text) { return int(wcslen(text)) * 10; }
void SurfTextAt(unsigned long font, int x, int, COLORREF, const wchar_t* text) {
    assert(x >= 10 && x + SurfTextWFont(font, text) <= 110);
    assert(!IS_LOW_SURROGATE(*text) && (!*text || !IS_HIGH_SURROGATE(text[wcslen(text)-1])));
    wcscpy_s(painted, text);
}
static void paint(unsigned ticket) {
    skedit::Paint(ticket, 10, 30, 100, 30, 1, 16, 0xffffff, 0xff00, L"搜索");
}

#include "test_support/game_window_fixture.h"
static std::atomic_uint reserved{0};
unsigned MainUiServicesReserveText() {
    static unsigned next = 0;
    unsigned empty = 0;
    return reserved.compare_exchange_strong(empty, ++next) ? next : 0;
}
void MainUiServicesCancelText(unsigned ticket) {
    reserved.compare_exchange_strong(ticket, 0);
}

using namespace skedit;

static HWND editor(unsigned ticket) {
    assert(ticket && Active() && reserved == ticket);
    HWND child = GetFocus();
    wchar_t name[32]{};
    assert(child && IsChild(testGameWindow, child) && IsWindowUnicode(child));
    assert(GetClassNameW(child, name, 32) && !_wcsicmp(name, L"Edit"));
    return child;
}

static void expect(unsigned ticket, Result result, const wchar_t* value) {
    wchar_t text[65]{};
    assert(Read(ticket, text, _countof(text)) == result);
    assert(!wcscmp(text, value));
}

static void pump() {
    MSG msg{};
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE))
        DispatchMessageW(&msg);
}

static void exercise() {
    testGameWindow = CreateWindowExW(WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP,
        0, 0, 800, 600, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    assert(testGameWindow && !IsWindowVisible(testGameWindow));
    SetFocus(nullptr);
    assert(!Begin(L"no focus", 64) && !reserved && !Active());
    SetFocus(testGameWindow);
    assert(GetFocus() == testGameWindow && !Active());

    const auto foreign = MainUiServicesReserveText();
    assert(!Begin(L"busy", 64) && reserved == foreign && !Active());
    MainUiServicesCancelText(foreign);

    auto a = Begin(L"队友", 64);
    HWND box = editor(a);
    assert(!Begin(L"busy", 64));
    wchar_t stale[65]{};
    assert(Read(foreign, stale, _countof(stale)) == Result::Failed);
    End(foreign);
    assert(editor(a) == box);
    DWORD first, last;
    SendMessageW(box, EM_GETSEL, (WPARAM)&first, (LPARAM)&last);
    assert(first == 0 && last == 2);
    // Replace a selection through the same edit operation as a paste, without
    // writing to the player's clipboard. Exercise UTF-16 pairs and caret edits.
    SendMessageW(box, EM_REPLACESEL, TRUE, (LPARAM)L"伤害🌟HUD");
    expect(a, Result::Editing, L"伤害🌟HUD");
    SendMessageW(box, EM_SETSEL, 2, 4);
    SendMessageW(box, WM_CHAR, L'图', 1);
    expect(a, Result::Editing, L"伤害图HUD");
    SendMessageW(box, WM_CHAR, VK_BACK, 1);
    expect(a, Result::Editing, L"伤害HUD");
    SendMessageW(box, WM_CHAR, 1, 1); // Ctrl+A
    SendMessageW(box, EM_GETSEL, (WPARAM)&first, (LPARAM)&last);
    assert(first == 0 && last == 5);
    // Simulate the composition interval only. The user's IME is never driven.
    SendMessageW(box, WM_IME_STARTCOMPOSITION, 0, 0);
    for (int key : {VK_RETURN, VK_ESCAPE}) {
        SendMessageW(box, WM_KEYDOWN, key, 1);
        SendMessageW(box, WM_CHAR, key, 1);
        expect(a, Result::Editing, L"伤害HUD");
    }
    SendMessageW(box, WM_IME_ENDCOMPOSITION, 0, 0);
    SendMessageW(box, WM_KEYDOWN, VK_RETURN, 1 | (1L << 30)); // key repeat
    expect(a, Result::Editing, L"伤害HUD");
    SendMessageW(box, WM_KEYDOWN, VK_RETURN, 1);
    expect(a, Result::Accepted, L"伤害HUD");
    expect(a, Result::Editing, L"伤害HUD");
    End(a);
    assert(!Active() && !reserved && GetFocus() == testGameWindow);

    auto b = Begin(L"", 64);
    box = editor(b);
    End(a);
    assert(b != a && editor(b) == box);
    paint(b);
    assert(!wcscmp(painted, L"搜索"));
    SendMessageW(box, EM_REPLACESEL, TRUE, (LPARAM)L"长字符串🌟12345");
    paint(b);
    assert(!wcscmp(painted, L"🌟12345"));
    SendMessageW(box, EM_SETSEL, 0, 0);
    paint(b);
    assert(!wcsncmp(painted, L"长字符串", 4));
    SendMessageW(box, EM_SETSEL, 0, -1);
    wchar_t full[65]{};
    for (int i = 0; i < 64; ++i) {
        full[i] = L'a' + i % 26;
        SendMessageW(box, WM_CHAR, full[i], 1);
    }
    SendMessageW(box, WM_CHAR, L'X', 1);
    expect(b, Result::Editing, full);
    paint(b);
    assert(!wcscmp(painted, full + 57));
    Suspend(b);
    paint(b);
    assert(GetFocus() == testGameWindow && reserved == b); // Underlay cannot take focus back.
    SetFocus(box);
    SendMessageW(box, WM_KEYDOWN, VK_ESCAPE, 1);
    assert(Read(b, full, _countof(full)) == Result::Cancelled);
    assert(Read(b, full, _countof(full)) == Result::Editing);
    End(b);
    assert(!Active() && !reserved && GetFocus() == testGameWindow);

    // Simulate MenuForceClose on map change. The game thread owns the window.
    auto c = Begin(L"上一局", 64);
    box = editor(c);
    std::thread worker([&] { End(c); });
    worker.join();
    assert(!Active() && !reserved && IsWindow(box));
    assert(Read(c, stale, _countof(stale)) == Result::Failed);
    pump();
    assert(!Active() && !reserved && !IsWindow(box) && GetFocus() == testGameWindow);
    auto d = Begin(L"新一局", 64);
    assert(c != d);
    box = editor(d);
    End(c);
    expect(d, Result::Editing, L"新一局");
    assert(DestroyWindow(testGameWindow));
    assert(!IsWindow(box) && !Active() && !reserved);
    End(d);
    assert(!Active() && !reserved);
}

int main() {
    // SetFocus and IME processing stay on this thread's invisible desktop.
    wchar_t name[64]{};
    swprintf_s(name, L"skeeto-edit-%lu", GetCurrentProcessId());
    HDESK isolated = CreateDesktopW(name, nullptr, nullptr, 0, GENERIC_ALL, nullptr);
    // IMM keeps helper windows on this desktop. Leave it attached until the
    // fixture process exits and Windows releases the desktop and its handles.
    assert(isolated && SetThreadDesktop(isolated));
    exercise();
    puts("PASS inline EDIT focus, Unicode, IME, selection, limit, commit, cancel, ticket isolation and teardown");
}
