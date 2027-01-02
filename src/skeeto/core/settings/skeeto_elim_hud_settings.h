#pragma once

constexpr int kElimLineCount = 8;
constexpr int kElimShowAll = 255;
constexpr int kElimShowCompact = 3;

struct ElimHudSettings {
	bool enabled = false;
	int mode = 0;
	bool texture = false;
	int align = 0;
	bool absolute = false;
	int x = 16, y = 16;
	int font = 22, scale = 100, layoutFont = 22;
	int language = 2;
	int compact = 0, show = kElimShowAll;
	int numberStyle = 0, tankMode = 0;

	bool LineOn(int line) const {
		return line >= 0 && line < kElimLineCount && (show & (1 << line)) != 0;
	}
};

extern const ElimHudSettings& g_elimHud;
enum class ElimHudEdit : unsigned char { Toggle, Mode, Language, Preset, Texture, TankMode, NumberStyle, Font, Scale };
void ElimHudApplyEdit(ElimHudEdit edit, int direction);
void ElimHudToggleLine(int line);
void ElimNudgeScreen(int dx, int dy);
void ElimHudPlace(int sw, int sh, int width, int height, int& x, int& y);
void ClampElimHudPosition();

extern bool g_optSpeed;
extern int g_speedAlign;
extern bool g_speedAbs;
extern int g_speedOffX;
extern int g_speedOffY;
extern int g_speedFont;
extern int g_speedScale;
extern bool g_speedTexture;
extern int g_speedLayoutFont;

extern bool g_optTimer;
extern int g_timerAlign;
extern bool g_timerAbs;
extern int g_timerOffX;
extern int g_timerOffY;
extern int g_timerFont;
extern int g_timerScale;
extern bool g_timerTexture;
extern int g_timerLayoutFont;

void ElimHudSettingsLoadBegin();
void ElimHudSettingsLoadEnd();
bool ElimHudSettingsNeedsSaveRewrite();

void ClampSpeedHud();
void ClampTimerHud();
