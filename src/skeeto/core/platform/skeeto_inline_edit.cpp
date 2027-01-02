#include "platform/skeeto_inline_edit_state.h"
#include "bus/skeeto_game_window.h"
#include "platform/skeeto_text_input.h"
#include <commctrl.h>
#include <imm.h>
#include <algorithm>
#include <atomic>
#include <cwchar>
#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "imm32.lib")

namespace skedit {
namespace {
// Only the game thread touches the editor. A worker closing a menu can revoke
// the ticket and post a ticket-specific close, never destroy the HWND itself.
constexpr UINT kRelease = WM_APP + 84;
std::atomic_uint current{};
std::atomic<HWND> child{};
struct Editor {
    HWND parent, previous;
    HIMC ime, previousIme;
    Result result;
    BYTE held[256];
    bool composing;
    int x, y;
} edit{};

void Close(HWND box) {
    if (GetFocus() == box) SetFocus(edit.previous);
    DestroyWindow(box);
}

// A native EDIT truncates a long paste. Never silently apply a partial
// console command, URL or server address. Only inspect an explicit paste.
bool PasteLine(HWND box) {
    const auto selection = SendMessageW(box, EM_GETSEL, 0, 0);
    const int freeSpace = static_cast<int>(SendMessageW(box, EM_GETLIMITTEXT, 0, 0))
        - GetWindowTextLengthW(box) + HIWORD(selection) - LOWORD(selection);
    if (!OpenClipboard(box)) return false;
    HANDLE data = GetClipboardData(CF_UNICODETEXT);
    const auto* value = data ? static_cast<const wchar_t*>(GlobalLock(data)) : nullptr;
    wchar_t line[384]{};
    if (value) {
        const size_t bound = std::min<size_t>(GlobalSize(data) / sizeof(wchar_t), _countof(line));
        const auto n = wcsnlen(value, bound);
        if (n < bound && static_cast<int>(n) <= freeSpace) wmemcpy(line, value, n);
        GlobalUnlock(data);
    }
    CloseClipboard();
    if (!*line) return false;
    for (const auto* p = line; *p; ++p) if (*p < 32 || *p == 127) return false;
    SendMessageW(box, EM_REPLACESEL, TRUE, reinterpret_cast<LPARAM>(line));
    return true;
}

LRESULT CALLBACK Input(HWND box, UINT message, WPARAM key, LPARAM data,
                       UINT_PTR id, DWORD_PTR) {
    const unsigned ticket = static_cast<unsigned>(id);
    switch (message) {
    case kRelease:
        if (key == ticket) Close(box);
        return 0;
    case WM_NCDESTROY: {
        RemoveWindowSubclass(box, Input, id);
        if (edit.ime) {
            ImmAssociateContext(box, edit.previousIme);
            ImmDestroyContext(edit.ime);
        }
        child.store(nullptr);
        unsigned expected = ticket;
        if (current.compare_exchange_strong(expected, 0)) sktext::Release(ticket);
        break;
    }
    case WM_IME_STARTCOMPOSITION:
        edit.composing = true;
        break;
    case WM_IME_ENDCOMPOSITION:
        edit.composing = false;
        break;
    case WM_KEYUP:
    case WM_SYSKEYUP:
        // Keys pressed before entry still need their release in the game.
        if (key < 256 && (edit.held[key] & 0x80)) {
            edit.held[key] = 0;
            SendMessageW(edit.parent, message, key, data);
            return 0;
        }
        break;
    case WM_KEYDOWN:
        if (key < 256 && (edit.held[key] & 0x80) && (data & (1L << 30))) return 0;
        if (!edit.composing && (key == VK_RETURN || key == VK_ESCAPE)) {
            if (!(data & (1L << 30)))
                edit.result = key == VK_RETURN ? Result::Accepted : Result::Cancelled;
            return 0;
        }
        break;
    case WM_PASTE:
        if (PasteLine(box)) return TRUE;
        edit.result = Result::PasteRejected;
        return FALSE;
    case WM_CHAR:
        if (key == 22) return SendMessageW(box, WM_PASTE, 0, 0); // Ctrl+V
        if (key == VK_RETURN || key == VK_ESCAPE || key == VK_TAB) return 0;
        if (key == 1) { SendMessageW(box, EM_SETSEL, 0, -1); return 0; }
        if (data & (1L << 30)) {
            const UINT vk = MapVirtualKeyW((data >> 16) & 255, MAPVK_VSC_TO_VK);
            if (vk < 256 && (edit.held[vk] & 0x80)) return 0;
        }
        break;
    }
    return DefSubclassProc(box, message, key, data);
}
}

bool Active() { return current.load() != 0; }

unsigned Begin(const wchar_t* seed, int limit) {
    const HWND parent = ResolveGameWindow(GameWindowLookup::Published), focus = GetFocus();
    if (!parent || !focus || (focus != parent && !IsChild(parent, focus)) ||
        GetWindowThreadProcessId(parent, nullptr) != GetCurrentThreadId() || child.load() ||
        !seed || limit < 1 || limit > 383 || wcsnlen(seed, 384) > static_cast<size_t>(limit)) return 0;
    const unsigned ticket = sktext::Reserve();
    if (!ticket) return 0;
    // Native single-line EDIT handles Unicode, IME, selection and clipboard.
    // Its zero-area child stays inside the client. ISurface draws the field.
    HWND box = CreateWindowExW(0, L"EDIT", seed, WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
        0, 0, 0, 0, parent, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!box || !SetWindowSubclass(box, Input, ticket, 0)) {
        if (box) DestroyWindow(box);
        sktext::Release(ticket);
        return 0;
    }
    edit = {};
    edit.parent = parent;
    edit.previous = focus;
    GetKeyboardState(edit.held);
    edit.ime = ImmCreateContext();
    if (edit.ime) edit.previousIme = ImmAssociateContext(box, edit.ime);
    child.store(box);
    current.store(ticket);
    // Stop can revoke the reservation while CreateWindowExW runs. Publish
    // first so Shutdown either sees us or has already closed admission.
    if (!sktext::Owns(ticket)) { End(ticket); return 0; }
    SendMessageW(box, EM_SETLIMITTEXT, limit, 0);
    SetFocus(box);
    if (GetFocus() != box) { End(ticket); return 0; }
    SendMessageW(box, EM_SETSEL, 0, -1);
    return current.load() == ticket ? ticket : 0;
}

void Suspend(unsigned ticket) {
    if (ticket && current.load() == ticket && GetFocus() == child.load()) SetFocus(edit.previous);
}

void End(unsigned ticket) {
    if (!ticket) return;
    HWND box = child.load();
    unsigned expected = ticket;
    if (!current.compare_exchange_strong(expected, 0)) return;
    sktext::Release(ticket);
    // WM_NCDESTROY can retire the child while a worker revokes its ticket.
    // Never post to a null HWND or close a replacement on a different thread.
    const DWORD owner = box ? GetWindowThreadProcessId(box, nullptr) : 0;
    if (!owner || child.load() != box) return;
    if (owner == GetCurrentThreadId()) Close(box);
    else PostMessageW(box, kRelease, ticket, 0);
}

void Shutdown() {
    End(current.load());
}

Result Read(unsigned ticket, wchar_t* out, int cap, bool focused) {
    if (!ticket || current.load() != ticket || !out || cap < 1 || edit.parent != ResolveGameWindow(GameWindowLookup::Published))
        return Result::Failed;
    HWND box = child.load();
    if (!focused) Suspend(ticket);
    else if (GetFocus() == edit.previous && GetForegroundWindow() == edit.parent) SetFocus(box);
    if (GetWindowTextLengthW(box) >= cap) return Result::Failed;
    GetWindowTextW(box, out, cap);
    const auto result = edit.result;
    edit.result = Result::Editing;
    return result;
}

bool Paste(unsigned ticket) {
    if (!ticket || current.load() != ticket) return false;
    return SendMessageW(child.load(), WM_PASTE, 0, 0) != 0;
}

bool Snapshot(unsigned ticket, View& view) {
    if (!ticket || current.load() != ticket) return false;
    HWND box = child.load();
    GetWindowTextW(box, view.text, _countof(view.text));
    const auto selection = SendMessageW(box, EM_GETSEL, 0, 0);
    view.start = LOWORD(selection);
    view.end = HIWORD(selection);
    view.caret = view.end;
    if (view.start != view.end) {
        POINT caret{};
        if (GetCaretPos(&caret) && caret.x == static_cast<short>(LOWORD(
            SendMessageW(box, EM_POSFROMCHAR, view.start, 0)))) view.caret = view.start;
    }
    if (edit.composing && edit.ime) {
        const LONG n = ImmGetCompositionStringW(edit.ime, GCS_COMPSTR, view.preedit,
            sizeof(view.preedit) - sizeof(wchar_t));
        if (n > 0) view.preedit[n / sizeof(wchar_t)] = 0;
    }
    return true;
}

void Position(unsigned ticket, int x, int y) {
    if (current.load() != ticket || (x == edit.x && y == edit.y)) return;
    edit.x = x; edit.y = y;
    SetWindowPos(child.load(), nullptr, x, y, 0, 0, SWP_NOSIZE | SWP_NOZORDER | SWP_NOACTIVATE);
    if (edit.ime) {
        CANDIDATEFORM candidates{0, CFS_CANDIDATEPOS};
        ImmSetCandidateWindow(edit.ime, &candidates);
    }
}
}
