#pragma once

#include <Windows.h>
#include <cstdio>
#include <cwchar>

namespace fixture {
// Thread desktop membership is not inherited by dialog threads. Join and
// verify the same non-interactive desktop before any lookup or window call.
// IMM may retain helper windows, so Windows releases it on process exit.
inline void AttachPrivateDesktop() {
    static wchar_t name[80]{};
    static const HDESK desktop = [] {
        swprintf_s(name, L"SkeetoTest-%lu-%llu", GetCurrentProcessId(), GetTickCount64());
        constexpr DWORD rights = DESKTOP_CREATEWINDOW | DESKTOP_CREATEMENU | DESKTOP_ENUMERATE |
                                 DESKTOP_READOBJECTS | DESKTOP_WRITEOBJECTS;
        return CreateDesktopW(name, nullptr, nullptr, 0, rights, nullptr);
    }();
    wchar_t actual[80]{};
    DWORD length = 0;
    if (!desktop || !SetThreadDesktop(desktop) ||
        !GetUserObjectInformationW(GetThreadDesktop(GetCurrentThreadId()), UOI_NAME,
                                   actual, sizeof(actual), &length) || wcscmp(actual, name)) {
        std::fprintf(stderr, "Cannot isolate the fixture desktop (Win32 error %lu)\n", GetLastError());
        ExitProcess(2);
    }
}
} // namespace fixture
