#pragma once

bool MemoryHudReadDc(unsigned* used, unsigned* limit);
void MemoryHudTick();
void MemoryHudCompact(wchar_t (&out)[96]);
void MemoryHudWorkerPump();
void MemoryDatacachePump();
void MemoryHudPaint();
void MemoryHudInvalidateFont();
void MemoryHudNudgeScreen(int dx, int dy);
void MemoryHudResetRuntime();
void MemoryHudCmdClearDatacache(int*);
int MemoryHudBridgeState();
void MemoryHudToggleAutoClear();
void MemoryHudRequestManualClear();

enum class MemoryHudEdit : unsigned char { Toggle, AdjustScale, AdjustFont, ResetPosition, CycleStyle, CycleInfo, ToggleTexture };
void MemoryHudApplyEdit(MemoryHudEdit edit, int direction);
