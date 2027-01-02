#pragma once

struct SiPresenceHudSettings {
	bool total = false, smoker = false, common = false;
	bool absolute = false;
	int align = 4, x = 0, y = 86;
	int font = 18, scale = 100;
};

struct BossPresenceSettings {
	bool tank = false, witch = false, absolute = false;
	int x = 0, y = 182, font = 18, scale = 100;
};

extern const SiPresenceHudSettings& g_siPresenceHud;
extern const BossPresenceSettings& g_bossPresence;
bool PresenceHudEnabled();
void ClampSiPresenceHud();

enum class SiPresenceHudEdit { ToggleTotal, ToggleSmoker, ToggleCommon, AdjustScale, AdjustFont, ResetPosition };
enum class BossPresenceEdit { Tank, Witch, Scale, Font, Reset };
void SiPresenceHudApplyEdit(SiPresenceHudEdit edit, int direction);
void BossPresenceHudApplyEdit(BossPresenceEdit edit, int direction);

void SiPresenceHudRequestReset();
void SiPresenceHudOnCommonDeath(int victim);
void SiPresenceHudPumpReset();
void SiPresenceHudResetSample();
void SiPresenceHudNudgeScreen(int dx, int dy);
struct HudInfectedCounts { int special, tanks, witches; };
HudInfectedCounts SiPresenceHudCounts();
void SiPresenceHudPaint(int page, int bossPage, bool suiteCounts);
void BossPresenceHudNudgeScreen(int dx, int dy);
