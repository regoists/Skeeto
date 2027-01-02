#pragma once
#include <Windows.h>

// The caller owns its ticket through confirmation/validation. Active and End
// may also run off the window thread. Accepted and Cancelled are consumed once.
namespace skedit {
enum class Result { Editing, Accepted, Cancelled, PasteRejected, Failed };
unsigned Begin(const wchar_t* seed, int limit);
Result Read(unsigned ticket, wchar_t* out, int cap, bool focused = true);
bool Paste(unsigned ticket);
void Suspend(unsigned ticket);
void End(unsigned ticket);
// Normal worker exit after text input admission closes. Never wait for the UI.
void Shutdown();
bool Active();
void Paint(unsigned ticket, int x, int y, int w, int h, unsigned long font, int tall,
           COLORREF ink, COLORREF accent, const wchar_t* placeholder);
}
