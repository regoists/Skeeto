#pragma once

#include <Windows.h>

// WorldNoticePaint calls this while world tank/witch kill trophies are enabled.
void BossDmgBoardPump(DWORD now);

void StatusHudNameId(wchar_t* out, int outN, const wchar_t* name, int uid, bool showUid = true);
