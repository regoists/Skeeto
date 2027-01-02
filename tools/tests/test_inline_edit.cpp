// No game, real keyboard, foreground desktop or system clipboard access.
#include <windows.h>
#include <commctrl.h>
#include <cassert>
#include <cstdio>
#include <cwchar>
#include <thread>
#include "platform/skeeto_inline_edit.h"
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
#include "test_support/private_desktop.h"
#include "platform/skeeto_text_input.h"
#include "ui_main/skeeto_mainui_services.h"

void MainUiServicesTestAttachDesktop() { fixture::AttachPrivateDesktop(); }

using namespace skedit;

static HWND editor(unsigned ticket) {
    assert(ticket && Active() && sktext::Owns(ticket));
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

static void createParent() {
    testGameWindow = CreateWindowExW(WS_EX_NOACTIVATE, L"STATIC", L"", WS_POPUP,
        0, 0, 800, 600, nullptr, nullptr, GetModuleHandleW(nullptr), nullptr);
    assert(testGameWindow && !IsWindowVisible(testGameWindow));
}

static void endFromWorker(unsigned ticket) {
    std::thread worker([ticket] { fixture::AttachPrivateDesktop(); End(ticket); });
    worker.join();
}

static void exercise() {
    createParent();
    SetFocus(nullptr);
    assert(!Begin(L"no focus", 64) && !Active());
    SetFocus(testGameWindow);
    assert(GetFocus() == testGameWindow && !Active());

    const auto foreign = sktext::Reserve();
    assert(!Begin(L"busy", 64) && sktext::Owns(foreign) && !Active());
    assert(sktext::Release(foreign));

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
    assert(!Active() && !sktext::Owns(a) && GetFocus() == testGameWindow);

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
    assert(GetFocus() == testGameWindow && sktext::Owns(b)); // Underlay cannot take focus back.
    SetFocus(box);
    SendMessageW(box, WM_KEYDOWN, VK_ESCAPE, 1);
    assert(Read(b, full, _countof(full)) == Result::Cancelled);
    assert(Read(b, full, _countof(full)) == Result::Editing);
    End(b);
    assert(!Active() && !sktext::Owns(b) && GetFocus() == testGameWindow);

    // Simulate MenuForceClose on map change. The game thread owns the window.
    auto c = Begin(L"上一局", 64);
    box = editor(c);
    endFromWorker(c);
    assert(!Active() && !sktext::Owns(c) && IsWindow(box));
    assert(Read(c, stale, _countof(stale)) == Result::Failed);
    pump();
    assert(!Active() && !sktext::Owns(c) && !IsWindow(box) && GetFocus() == testGameWindow);
    auto d = Begin(L"新一局", 64);
    assert(c != d);
    box = editor(d);
    End(c);
    expect(d, Result::Editing, L"新一局");
    assert(DestroyWindow(testGameWindow));
    assert(!IsWindow(box) && !Active() && !sktext::Owns(d));
    End(d);
    assert(!Active() && !sktext::Owns(d));
}

static void stopWorker() {
    std::thread worker([] {
        fixture::AttachPrivateDesktop();
        MainUiServicesShutdown();
        Shutdown();
    });
    worker.join(); // The UI thread deliberately pumps no messages until the worker has exited.
    assert(!sktext::Reserve());
}

static LRESULT CALLBACK stopDuringCreate(HWND window, UINT msg, WPARAM w, LPARAM l,
                                         UINT_PTR, DWORD_PTR) {
    if (msg == WM_PARENTNOTIFY && LOWORD(w) == WM_CREATE) stopWorker();
    return DefSubclassProc(window, msg, w, l);
}

static void exerciseShutdown(const char* root) {
    createParent();
    SetFocus(testGameWindow);
    auto first = Begin(L"pending", 64);
    HWND box = editor(first);
    stopWorker();
    End(first); // A later UI cancellation cannot consume the worker's pending release.
    assert(!Active() && !sktext::Owns(first) && IsWindow(box));
    wchar_t text[65]{};
    assert(Read(first, text, _countof(text)) == Result::Failed);
    MSG release{};
    assert(PeekMessageW(&release, box, WM_APP, 0xbfff, PM_REMOVE) && release.wParam == first);
    DispatchMessageW(&release);
    assert(!IsWindow(box) && GetFocus() == testGameWindow && !Begin(L"stopped", 64));

    MainUiServicesInit(root);
    auto next = Begin(L"next", 64);
    box = editor(next);
    release.hwnd = box; // Simulate the OS reusing a destroyed HWND.
    DispatchMessageW(&release);
    assert(editor(next) == box);
    expect(next, Result::Editing, L"next");
    endFromWorker(next); // Menu cancellation wins before Shutdown this time.
    stopWorker();
    assert(DestroyWindow(testGameWindow)); // WM_NCDESTROY beats the queued release.
    pump();
    assert(!IsWindow(box) && !Active() && !sktext::Owns(next));

    MainUiServicesInit(root);
    createParent();
    SetFocus(testGameWindow);
    assert(SetWindowSubclass(testGameWindow, stopDuringCreate, 1, 0));
    assert(!Begin(L"interrupted", 64) && !Active() && !sktext::Reserve());
    assert(!FindWindowExW(testGameWindow, nullptr, L"EDIT", nullptr));
    assert(GetFocus() == testGameWindow);
    assert(DestroyWindow(testGameWindow));
}

int main(int argc, char** argv) {
    fixture::AttachPrivateDesktop();
    assert(argc == 2 && !sktext::Reserve());
    MainUiServicesInit(argv[1]);
    exercise();
    exerciseShutdown(argv[1]);
    puts("PASS inline EDIT Unicode, IME, selection, focus, limits, ticket isolation, shutdown and HWND reuse");
}
