#include "bus/helpers/skeeto_weapon_readout.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/engine/skeeto_netvars.h"
#include "hud/suites/common/skeeto_suite_canvas.h"
#include "shared/ui_ids/hud.generated.h"
#include "hud/suites/common/skeeto_suite_paint.h"
#include "hud/ammo/skeeto_weapon_capacity.h"
#include "view/skeeto_xhair_engine.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_memory_hud.h"
#include "hud/satellite/skeeto_netgraph_hud.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "hud/world/skeeto_director_phase_hud.h"
#include "bus/skeeto_paint_boundary.h"
#include "hud/world/skeeto_map_hud.h"
#include "killfeed/skeeto_killfeed_types.h"
#include <cstdio>

// The fixed paint order. Game data is read here once; suites only place it.
namespace hud_suite {
bool speaking(const TeamHudSlot& slot) {
	// Begin has already verified the local player, including the idle bot.
	if (&slot == ui.self) return ui.speakers.local;
	if (!ui.speakers.remote) return false;
	const int uid = slot.idleOwnerUid > 0 ? slot.idleOwnerUid : slot.userid;
	const int ent = slot.idleOwnerUid > 0 ? EngPlayerForUserID(uid) : slot.ent;
	if (uid <= 0 || ent < 1 || ent > 32 || !(ui.speakers.remote & (1u << (ent-1)))) return false;
	// The roster can outlive the entity index. Only validate positive hits.
	PlayerInfo pi{};
	return EngPlayerInfo(ent,&pi) && pi.userid == uid && !PlayerInfoIsBot(pi);
}

namespace {
void squad() {
	ui.speakers = HudSuitePartEnabled(HudPartVoice) ? VoiceHudSpeakers() : VoiceSpeakers{};
	const TeamHudSlot* rows[kTeamHudCardMax]{};
	const int n=teammates(rows);
	ui.suite->squad(rows,n);
}

// Keep the texture crop and pointer in the same physical pixels. No atlas
// changes or texture uploads during firing, reloading or the empty pulse.
void ammoGauge(int clip, int capacity) {
	if (!ui.atlas || !HudSuitePartEnabled(HudPartAmmo) || clip < 0 || capacity <= 0) return;
	const auto& marks=ui.atlas->marks;
	const int cx=ui.px(ui.w/2), cy=ui.px(ui.h/2);
	const float fraction=(std::min)(1.f,float(clip)/capacity);
	const int pulse=clip ? 255 : int(202+52*cosf(ui.now%900*6.283185f/900));
	const int ghost=clip ? 66 : pulse/2;
	ui.suite->gauge({marks[ArcBase],marks[ArcFill],marks[ArcDetail],marks[ArcTip],cx,cy,clip,fraction,pulse,ghost});
}

void loadout() {
	const auto& me = *ui.self;
	const int active = EntReadHandleIndex(me.sampledPawn,g_offActiveWeapon);
	const auto& gear = me.gear;
	const int kinds[] = {gear.wep,gear.side,gear.nade,gear.kit,gear.pills};
	const int ids[] = {gear.priWepIdx,gear.sideWepIdx,gear.nadeIdx,gear.kitIdx,gear.pillsIdx};
	int slot = -1;
	if (active > 0) {
		for (int i=0; i<5; ++i)
			if (ids[i] == active) slot = i;
	}
	const int kind = slot >= 0 ? kinds[slot] : TW_None;
	if (ui.suite->loadoutHeader) ui.suite->loadoutHeader();

	int clip = -1, reserve = -1;
	const int capacity = kind != TW_None ? WepClipCapResolve(active, kind) : 0;
	if (capacity > 0) {
		ReadWeaponAmmo(me.sampledPawn,active,kind,&clip,slot == 0 ? &reserve : nullptr);
		if (slot == 0 && reserve < 0) reserve = gear.ammo;
	}
	ammoGauge(clip,capacity);
	ui.suite->weapon({gear,kinds,slot,clip,reserve,capacity});
}

template<class Draw>
void drawRow(RECT* bounds, Draw draw) {
	if (!bounds) return draw();
	ui.extent = {};
	ui.measuring = true;
	draw();
	ui.measuring = false;
	*bounds = ui.extent;
}

void mission(DirectorHudBounds* bounds) {
	if (HudSuiteMissionOn()) {
		if (!level.sampled || ui.now-level.sampled >= 1000u) {
			level = {};
			level.sampled = ui.now;
			char stem[80]{};
			MapHudStem(g_elimLastMap,stem,80);
			MapHudChapterCounts(stem,&level.chapter,&level.total);
			wchar_t campaign[64]{};
			MapHudCopyDisplayNames(stem,campaign,64,level.name,80);
			if (!level.name[0]) KillFeedCopyUtf8(level.name,80,stem);
		}
		const DWORD sec = RoundElapsedMs()/1000;
		char time[20];
		if (sec >= 3600) sprintf_s(time,"%lu:%02lu:%02lu",sec/3600,sec/60%60,sec%60);
		else sprintf_s(time,"%02lu:%02lu",sec/60,sec%60);
		drawRow(bounds ? &bounds->mission : nullptr, [&] { ui.suite->missionHeader(time); });
	}
	if (!HudSuiteSiCountOn()) return;
	drawRow(bounds ? &bounds->threats : nullptr, [] {
		if (ui.suite->threatBackdrop) ui.suite->threatBackdrop();
		const auto counts = SiPresenceHudCounts();
		ui.suite->threat(0,Biohazard,SpecialText,counts.special);
		ui.suite->threat(1,Tank,TankText,counts.tanks);
		ui.suite->threat(2,Claws,WitchText,counts.witches);
	});
}

void instruments(DirectorHudBounds* bounds) {
	if (HudSuitePartEnabled(HudPartKills)) drawRow(bounds ? &bounds->kills : nullptr, ui.suite->kills);
	if (HudSuitePartEnabled(HudPartDirector)) {
		int phase = 0;
		const bool known = DirectorTempoRead(&phase) && phase>=0 && phase<=3;
		drawRow(bounds ? &bounds->director : nullptr, [&] { ui.suite->director(known,phase); });
	}
	int line = ui.h-ui.suite->telemetryInset;
	wchar_t text[96]{};
	if (HudSuitePartEnabled(HudPartMemory)) {
		MemoryHudCompact(text);
		ui.suite->telemetry(text,Muted,line);
	}
	if (HudSuitePartEnabled(HudPartNetwork)) {
		NetGraphHudCompact(text);
		ui.suite->telemetry(text,Paper,line);
	}
	if (HudSuitePartEnabled(HudPartTime)) {
		SYSTEMTIME t{};
		GetLocalTime(&t);
		char clock[12];
		sprintf_s(clock,"%02d:%02d:%02d",t.wHour,t.wMinute,t.wSecond);
		ui.suite->clock(clock,line);
	}
}

// One local event, one portrait lookup. Only the surrounding artwork moves
// after entry, so a second kill can replace this one without inheriting motion.
void announce(const KillFeedEntry& row,COLORREF c) {
	const int cx=ui.w/2;
	const int margin=ui.suite->announcementMargin();
	const float entering=1.f-(std::min)(1.f,row.age/180.f);
	const float leaving=(std::max)(0.f,(float(row.age)-1080.f)/170.f);
	const int lift=int(16*entering*entering+10*leaving*leaving);
	const int y=ui.h-margin+lift;
	const int reveal=int(39*(1-entering*entering)*(1-leaving));
	const int portrait=KillFeedBindVictimPortrait(row.victimKind);
	const auto headline=row.headshot ? UiText(UiId::HudSuiteHeadshot,L"爆头") : UiText(UiId::HudSuiteKill,L"击杀");
	ui.suite->announcement({row,c,headline,cx,y,lift,reveal,portrait,entering});
}

void dispatches() {
	const bool feed = HudSuitePartEnabled(HudPartFeed);
	const bool announcement = HudSuitePartEnabled(HudPartAnnouncement);
	if (!feed && !announcement) return;
	bool toast = false;
	int top=ui.suite->feedTop();
	for (int i=0; i<4; ++i) {
		KillFeedEntry row{};
		if (!KillFeedRecent(i,ui.now,row)) break;
		int red, green, blue;
		KillFeedVicRgb(row.victimKind,&red,&green,&blue);
		const COLORREF c = RGB(red,green,blue);
		if (feed) {
			const auto victim=row.infected ? c : Mint;
			const float t=row.age<180u ? (180u-row.age)/180.f :
				row.age>4800u ? (row.age-4800u)/200.f : 0.f;
			const float motion=t*t;
			ui.suite->feed(row,i,top,victim,motion);
		}

		if (!announcement || toast || !row.local || !row.infected || row.age >= 1250u) continue;
		toast = true;
		announce(row,c);
		if (!feed) break;
	}
}

void reticle() {
	if (!ui.atlas || !ui.self || !HudSuitePartEnabled(HudPartReticle) || !XhairSuiteActive()) return;
	const auto r=ui.atlas->marks[Reticle];
	blit(r,ui.centerX-r.w/2,ui.centerY-r.h/2,r.w,r.h,RGB(255,255,255),255);
}
} // namespace

void PaintFrame(DirectorHudBounds* bounds) {
	squad();
	if (ui.self) loadout();
	mission(bounds);
	instruments(bounds);
	dispatches();
	reticle();
}
}
