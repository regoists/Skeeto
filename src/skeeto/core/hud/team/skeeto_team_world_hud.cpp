#include "hud/shared/skeeto_world_hud_scale.h"
#include "hud/team/skeeto_team_world_hud.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "clientux/system/skeeto_netvars.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/team/skeeto_team_roster.h"
#include "menu/shell/skeeto_menu_page_ids.h"

#include <cstring>
#include <cwchar>

int g_teamWorldNamesColor = RGB(210, 235, 255);
int g_teamWorldNamesSize = 14;
bool g_optNativeWorldNames = false; // stock style, bounded team cache, realism disabled
bool g_optTeamWorldNames = false; // independent survivor nameplates, disabled in realism

static unsigned long g_teamWorldNamesFont = 0;
static int g_teamWorldNamesFontPx = 0;

void TeamWorldNamesInvalidateFont() {
	g_teamWorldNamesFont = 0;
	g_teamWorldNamesFontPx = 0;
}

bool TeamWorldNamesReady() {
	return TeamWorldNamesWanted() && g_teamWorldNamesFont && g_teamWorldNamesFontPx == g_teamWorldNamesSize && g_surf && g_entlist
		&& g_engine && EngInGame() && !EngDrawingLoading() && !EngGameUiVisible()
		&& !g_hudPostMissionQuiet && !IdleSwapHudQuietActive()
		&& g_offOrigin >= 0 && g_offOrigin <= 0x4000 && g_offTeam >= 0 && g_offTeam <= 0x4000
		&& g_teamHudGatherPaintAt && GetTickCount() - g_teamHudGatherPaintAt <= 300u;
}

// CPlayerLabel draws stock overhead IDs independently of CTargetID. Never park
// its transient player labels: intercept only the validated class Paint slot.
using WorldNamesStockPaintFn = void(__thiscall*)(void*);
using WorldNamesStockDrawFn = void(__thiscall*)(void*,void*,int,int);
static WorldNamesStockDrawFn g_worldNamesStockDraw = nullptr;
static bool g_worldNamesStockForce = false;
static WorldNamesStockPaintFn g_worldNamesStockPaint = nullptr;
static void** g_worldNamesStockSlot = nullptr;
static bool g_worldNamesStockResolved = false;
static bool g_worldNamesStockSuppress = false;
// Called only from the native class Paint on the established game/Paint thread.
// Reuse the at-most-eight survivor slots; keep native team checks and styling.
static void WorldNamesStockDrawTeam(void* self) {
	const int local = EngLocal();
	for (int i = 0; i < kTeamHudMax; ++i) {
		const auto& player = g_teamHudSlots[i];
		if (!player.present || player.isLocal || player.dead || player.ent <= 0 || player.ent > 64 || player.ent == local) continue;
		void* pawn = EntGet(player.ent);
		if (!pawn || pawn != player.sampledPawn || !EntReadable(pawn) || !EntNetworkable(player.ent)) continue;
		g_worldNamesStockDraw(self,pawn,255,0);
	}
}
static void __fastcall Hooked_WorldNamesStockPaint(void* self, void*) {
	if (GetCurrentThreadId() == g_paintTid && g_worldNamesStockSuppress
		&& g_run.load(std::memory_order_relaxed)) { return; }
	if (GetCurrentThreadId() == g_paintTid && g_worldNamesStockForce
		&& g_run.load(std::memory_order_relaxed)) { WorldNamesStockDrawTeam(self); return; }
	if (g_worldNamesStockPaint) g_worldNamesStockPaint(self);
}
void WorldNamesStockPaintTick() {
	g_worldNamesStockSuppress = false;
	g_worldNamesStockForce = false;
	const bool wanted = TeamWorldNamesWanted() || NativeWorldNamesWanted();
	if (wanted && !g_worldNamesStockResolved) {
		const auto base = (const uint8_t*)GetModuleHandleA("client.dll");
		if (!base) return;
		g_worldNamesStockResolved = true;
		// Verified x86 retail client after 2026-11-25: SHA256 4d01ed9f...c835d52d.
		// Fail open on other builds or patched Paint implementations. No signature
		// scan, entity pointer retention, inline detour or guess at a new ABI.
		const auto dos = (const IMAGE_DOS_HEADER*)base;
		if (dos->e_magic != IMAGE_DOS_SIGNATURE || dos->e_lfanew <= 0 || dos->e_lfanew > 4096) return;
		const auto pe = (const IMAGE_NT_HEADERS32*)(base + dos->e_lfanew);
		if (pe->Signature != IMAGE_NT_SIGNATURE || pe->FileHeader.Machine != IMAGE_FILE_MACHINE_I386
			|| pe->FileHeader.TimeDateStamp != 0x6AFCCCABu || pe->OptionalHeader.SizeOfImage != 0x963000u) return;
		static const uint8_t paintHead[] = {0x55,0x8B,0xEC,0x83,0xEC,0x64,0x53,0x56,0x57,0x83,0xCE,0xFF,0x56,0x89,0x4D,0xF8};
		const auto slot = (void**)(base + 0x5D3374);
		const auto col = *(const uint8_t* const*)(base + 0x5D3170);
		if (col != base + 0x6A2C0C || *(const uint32_t*)col != 0) return;
		const auto type = *(const uint8_t* const*)(col + 12);
		static const char playerLabelType[] = ".?AVCPlayerLabel@@";
		if (type < base || type > base + 0x962F00
			|| memcmp((const char*)type + 8, playerLabelType, sizeof(playerLabelType))) return;
		if (*slot != base + 0x2C75B0 || memcmp(*slot,paintHead,sizeof(paintHead))) return;
		g_worldNamesStockSlot = slot;
		g_worldNamesStockPaint = (WorldNamesStockPaintFn)*slot;
		// DrawPlayerLabel(self, pawn, alpha, allowOtherTeam): ret 12, verified
		// by the retail Paint call sites. Do not relax its friendly-team gate.
		static const uint8_t drawHead[] = {0x55,0x8B,0xEC,0x81,0xEC,0x8C,0x03,0x00,0x00};
		static const uint8_t drawRet[] = {0xC2,0x0C,0x00};
		if (!memcmp(base+0x2C5EA0,drawHead,sizeof(drawHead))
			&& !memcmp(base+0x2C6843,drawRet,sizeof(drawRet)))
			g_worldNamesStockDraw = (WorldNamesStockDrawFn)(base+0x2C5EA0);
	}
	if (!g_worldNamesStockSlot) return;
	if (wanted && *g_worldNamesStockSlot == (void*)g_worldNamesStockPaint)
		VtProtectWrite(g_worldNamesStockSlot,(void*)&Hooked_WorldNamesStockPaint,nullptr);
	else if (!wanted && *g_worldNamesStockSlot == (void*)&Hooked_WorldNamesStockPaint)
		VtProtectWrite(g_worldNamesStockSlot,(void*)g_worldNamesStockPaint,nullptr);
	const bool hookInstalled = *g_worldNamesStockSlot == (void*)&Hooked_WorldNamesStockPaint;
	g_worldNamesStockSuppress = hookInstalled && wanted && TeamWorldNamesReady();
	const int localTeam = g_dbgLocalTeam.load(std::memory_order_relaxed);
	g_worldNamesStockForce = hookInstalled && !g_worldNamesStockSuppress && NativeWorldNamesWanted() && g_worldNamesStockDraw
		&& (localTeam == 2 || localTeam == 1)
		&& g_engine && g_entlist && EngInGame() && !EngDrawingLoading() && !EngGameUiVisible()
		&& !g_hudPostMissionQuiet && !IdleSwapHudQuietActive()
		&& g_teamHudGatherPaintAt && GetTickCount() - g_teamHudGatherPaintAt <= 300u;
}

void TeamWorldHudPaint() {
	const bool preview = HudMenuPage(kMenuPageWorldHud);
	if (IdleSwapDeferEntityHud(preview)) return;
	const bool names = TeamWorldNamesWanted();
	const bool health = HudWantsDraw(g_optTeamWorldHud, kMenuPageWorldHud);
	if ((!names && !health) || g_worldHudRealism) return;
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading() || g_hudPostMissionQuiet) return;
	if (!MenuEnsureSurf()) return;
	if (g_offOrigin < 0 || g_offOrigin > 0x4000 || g_offTeam < 0 || g_offTeam > 0x4000) return;
	if (health && !g_teamWorldFont)
		g_teamWorldFont = SurfAcquireFixedFont<14, 700, kFontFlagAntiAlias | kFontFlagDropShadow>();
	if (health && !g_teamWorldFont) return;

	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 80 || sh < 80) return;
	const int local = EngLocal();
	struct NameLayout { wchar_t source[24]; wchar_t text[24]; unsigned long font; int limit, width; };
	static NameLayout nameCache[kTeamHudMax]{};
	static int nameCacheEpoch = 0;
	const int epoch = SurfUiFontEpoch();
	if (names && nameCacheEpoch != epoch) {
		memset(nameCache, 0, sizeof(nameCache));
		nameCacheEpoch = epoch;
	}
	struct NameRect { int left, top, right, bottom; };
	NameRect placed[kTeamHudMax]{};
	int placedCount = 0;
	unsigned long nameFont=0;
	int nameLinePx = 14;
	if (names) {
		nameFont = SurfAcquireWorldNamesFont(g_teamWorldNamesSize, &nameLinePx);
		g_teamWorldNamesFont = nameFont;
		g_teamWorldNamesFontPx = nameFont ? g_teamWorldNamesSize : 0;
	}
	// An old sample must not reappear after disabling/re-enabling or a stalled gather.
	const bool freshNames = names && nameFont && g_teamHudGatherPaintAt
		&& GetTickCount() - g_teamHudGatherPaintAt <= 300u;

	// Reuse TeamHudGather's bounded survivor cache (up to kTeamHudMax remote slots)
	// and never searches the entity table.
	for (int i = 0; i < kTeamHudMax; ++i) {
		const TeamHudSlot& s = g_teamHudSlots[i];
		if (!s.present || s.isLocal || s.dead || s.ent <= 0 || s.ent > 64 || s.ent == local) continue;
		if (!EntNetworkable(s.ent)) continue;
		void* e = EntGet(s.ent);
		if (!e) continue;
		size_t need = (size_t)g_offOrigin + sizeof(float) * 3;
		const size_t teamNeed = (size_t)g_offTeam + sizeof(int);
		if (teamNeed > need) need = teamNeed;
		if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000) {
			const size_t viewNeed = (size_t)g_offViewOffset + sizeof(float) * 3;
			if (viewNeed > need) need = viewNeed;
		}
		if (!skmem::SpanProbe(e, need)) continue;
		int teamValue = 0;
		if (!EntRead(e, g_offTeam, &teamValue) || teamValue != 2) continue;

		const float* o = (const float*)((const uint8_t*)e + g_offOrigin);
		float world[3] = { o[0], o[1], o[2] };
		if (!(world[0] == world[0]) || !(world[1] == world[1]) || !(world[2] == world[2])) continue;
		float lift = s.incap ? 42.f : 70.f;
		if (g_offViewOffset >= 0 && g_offViewOffset <= 0x4000) {
			const float* vo = (const float*)((const uint8_t*)e + g_offViewOffset);
			if (vo[2] > 16.f && vo[2] < 120.f)
				lift = vo[2] + 9.f;
		}
		world[2] += lift;

		float sx = 0.f, sy = 0.f;
		WorldHudScale scale;
		if (!WorldHudProject(world, &sx, &sy, sw, sh, scale)) continue;

		// Screen-space labels deliberately do not Trace or apply view-cone/distance fades.
		if (freshNames && e == s.sampledPawn && s.name[0]
			&& sx >= 0.f && sy >= 0.f && sx < sw && sy < sh) {
			int textHeight = nameLinePx;
			unsigned long textFont = nameFont;
			if (scale.factor != 1.f) {
				int line = 0;
				if (auto scaled = SurfAcquireWorldNamesFont(scale.NamePx(g_teamWorldNamesSize), &line)) {
					textFont = scaled;
					textHeight = line;
				}
			}
			const int nameHeight = textHeight + 2;
			const int nameLimit = sw / 4 < 180 ? sw / 4 : 180;
			NameLayout& c = nameCache[i];
			if (c.font != textFont || c.limit != nameLimit || wcscmp(c.source, s.name)) {
				wcscpy_s(c.source, s.name);
				wcscpy_s(c.text, s.name);
				for (int n = 0; c.text[n]; ++n)
					if (c.text[n] < 32) c.text[n] = L' ';
				c.font = textFont;
				c.limit = nameLimit;
				c.width = SurfTextWFont(c.font, c.text);
				int n = (int)wcslen(c.text);
				while (c.width > nameLimit && n > 1) {
					--n;
					// Do not leave half of a UTF-16 surrogate pair before the ellipsis.
					if (n > 0 && c.text[n - 1] >= 0xD800 && c.text[n - 1] <= 0xDBFF) --n;
					c.text[n] = L'…'; c.text[n + 1] = 0;
					c.width = SurfTextWFont(c.font, c.text);
				}
			}
			int x = (int)sx - c.width / 2;
			if (x < 2) x = 2;
			if (x + c.width > sw - 2) x = sw - 2 - c.width;
			int y = (int)sy - (scale.Px(health ? 38 : 12) + nameHeight);
			if (y < 2) y = 2;
			const int anchorY = y;
			// At most eight deterministic upward moves; no unbounded layout search.
			for (int attempt = 0; attempt < kTeamHudMax; ++attempt) {
				bool overlap = false;
				for (int r = 0; r < placedCount; ++r) {
					const NameRect& p = placed[r];
					if (x < p.right + 3 && x + c.width + 3 > p.left
						&& y < p.bottom + 2 && y + nameHeight + 2 > p.top) {
						y = p.top - nameHeight - 3;
						overlap = true; break;
					}
				}
				if (!overlap) break;
			}
			// At the top edge, retain the label rather than discard a teammate.
			if (y < 2) y = anchorY;
			if (y + nameHeight < sh) {
				placed[placedCount++] = {x, y, x + c.width, y + nameHeight};
				SurfTextAt(c.font, x - 1, y, RGB(12, 18, 24), c.text);
				SurfTextAt(c.font, x + 1, y, RGB(12, 18, 24), c.text);
				SurfTextAt(c.font, x, y, (COLORREF)g_teamWorldNamesColor, c.text);
			}
		}
		if (!health) continue;

		const int capHp = s.incap ? 300 : (s.maxHp > 0 ? s.maxHp : 100);
		int solidHp = s.hp;
		if (solidHp < 0) solidHp = 0;
		if (solidHp > capHp) solidHp = capHp;
		int shownHp = solidHp + (s.incap ? 0 : s.tempHp);
		if (shownHp < 0) shownHp = 0;
		if (shownHp > capHp) shownHp = capHp;

		const int barW = scale.Px(42);
		const int barH = scale.Px(5);
		const int x0 = (int)(sx + 0.5f) - scale.Px(39);
		const int y0 = (int)(sy + 0.5f) - scale.Px(34);
		if (x0 < -50 || y0 < -30 || x0 > sw + 20 || y0 > sh + 20) continue;
		const int markX = x0 + scale.Px(3);
		const int barX = x0 + scale.Px(11);
		const int barY = y0 + scale.Px(6);
		const COLORREF hc = (s.hanging && !s.incap) ? RGB(255, 176, 66) : TeamHudHpCol(s);
		const int solidW = capHp > 0 ? (barW * solidHp + capHp / 2) / capHp : 0;
		const int totalW = capHp > 0 ? (barW * shownHp + capHp / 2) / capHp : 0;

		// Small asymmetric survivor marker: no enclosing panel, so clustered teammates
		// occupy only a thin strip above their heads.
		SurfColor(0, 0, 0, 145);
		SurfFill(markX - scale.Px(3), y0 + scale.Px(4), markX + scale.Px(4), y0 + scale.Px(9));
		SurfFill(markX - scale.Px(1), y0 + scale.Px(2), markX + scale.Px(2), y0 + scale.Px(11));
		SurfColor(GetRValue(hc), GetGValue(hc), GetBValue(hc), 240);
		SurfFill(markX - scale.Px(2), y0 + scale.Px(5), markX + scale.Px(3), y0 + scale.Px(8));
		SurfFill(markX, y0 + scale.Px(3), markX + scale.Px(2), y0 + scale.Px(10));

		SurfColor(0, 0, 0, 155);
		SurfFill(barX - 1, barY - 1, barX + barW + 1, barY + barH + 1);
		SurfColor(24, 31, 28, 205);
		SurfFill(barX, barY, barX + barW, barY + barH);
		if (totalW > solidW) {
			SurfColor(238, 190, 74, 225);
			SurfFill(barX + solidW, barY, barX + totalW, barY + barH);
		}
		if (solidW > 0) {
			SurfColor(GetRValue(hc), GetGValue(hc), GetBValue(hc), 238);
			SurfFill(barX, barY, barX + solidW, barY + barH);
		}
		SurfColor(255, 255, 255, 55);
		SurfFill(barX, barY, barX + barW - 3, barY + 1);
		SurfColor(0, 0, 0, 205);
		SurfFill(barX + barW - 3, barY + barH - 1, barX + barW, barY + barH);

		wchar_t hpText[12]{};
		swprintf_s(hpText, 12, L"%d", !s.incap && s.hp > shownHp ? s.hp : shownHp);
		const COLORREF tc = s.incap ? RGB(255, 198, 118) : RGB(228, 244, 232);
		unsigned long hpFont = g_teamWorldFont;
		if (scale.factor != 1.f) {
			int line = 0;
			if (auto scaled = SurfAcquireWorldNamesFont(scale.NamePx(14), &line)) hpFont = scaled;
		}
		SurfTextAt(hpFont, barX + barW + scale.Px(5), y0 - 1, tc, hpText);
	}
}
