#pragma once

struct MemoryHudSettings {
	bool enabled = false;
	bool texture = false;
	bool absolute = false;
	int align = 0;
	int x = 24, y = 168;
	int font = 18, scale = 100;
	int style = 1; // 0 full card, 1 compact rows
	int info = 1;  // 0 basic DC/AV/ENTS, 1 detailed information
};

extern const MemoryHudSettings& g_memoryHud;
void ClampMemoryHud();

bool MemoryHudReadDc(unsigned* used, unsigned* limit);
void MemoryHudTick();
void MemoryHudCompact(wchar_t (&out)[96]);
void MemoryHudWorkerPump();
void MemoryDatacachePump();
void MemoryHudPaint();
void MemoryHudNudgeScreen(int dx, int dy);
void MemoryHudResetRuntime();
void MemoryHudCmdClearDatacache(int*);
int MemoryHudBridgeState();
void MemoryHudToggleAutoClear();
void MemoryHudCancelAutoClear();
void MemoryHudRequestManualClear();

enum class MemoryHudEdit : unsigned char { Toggle, AdjustScale, AdjustFont, ResetPosition, CycleStyle, CycleInfo, ToggleTexture };
void MemoryHudApplyEdit(MemoryHudEdit edit, int direction);
