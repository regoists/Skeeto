#include "hud/signal/skeeto_signal_hud.h"
#include "hud/signal/skeeto_signal_art.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "shared/skeeto_ui_text.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include <algorithm>
#include <array>
#include <cstdio>

namespace {
using namespace signal_art;
constexpr COLORREF Paper = RGB(255,246,220), Muted = RGB(186,184,168), Ink = RGB(8,16,19);
constexpr COLORREF Mint = RGB(119,255,201), Gold = RGB(255,185,38), Coral = RGB(255,108,77);

struct Layout {
	float scale;
	int w, h, atlas;
	DWORD now;
	SurfOwnedHudFont name, caption, title, condensed;
	int px(int v) const { return int(v*scale + .5f); }
};
Layout ui{};
bool presented = false;
int failedEpoch = -1;
struct HealthTrail {
	void* pawn;
	int userid, capacity, last, peak;
	DWORD seen, hit;
};
std::array<HealthTrail,kTeamHudCardMax+1> trails{};
struct Level {
	DWORD sampled;
	int chapter, total;
	wchar_t name[80];
};
Level level{};

void tint(COLORREF c, int a) {
	SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), a);
}

void box(int x, int y, int w, int h, COLORREF c, int a = 255) {
	if (w <= 0 || h <= 0) return;
	tint(c,a);
	SurfFill(ui.px(x),ui.px(y),ui.px(x+w),ui.px(y+h));
}

// Coordinates are in the design viewport. Crop the source at the same
// fraction as the destination so the slant and stripe pitch never swim.
void sprite(Region r, int x, int y, int w, int h, COLORREF color, int a = 255,
	float left = 0, float right = 1, bool flipY = false) {
	if (w <= 0 || h <= 0 || a <= 0 || ui.atlas < 0) return;
	tint(color,a);
	const float u = (r.x + .5f) / Width, du = (r.w - 1.f) / Width;
	const float v0 = (r.y + .5f) / Height, v1 = (r.y + r.h - .5f) / Height;
	if (!SurfDrawTexturedUv(ui.px(x),ui.px(y),ui.px(x+w),ui.px(y+h),ui.atlas,
		u+left*du, flipY ? v1 : v0, u+right*du, flipY ? v0 : v1)) {
		// Leave native panels alone if this Surface cannot draw the atlas.
		ui.atlas = -1;
		failedEpoch = SurfUiFontEpoch();
	}
}

void label(const SurfOwnedHudFont& font, int x, int cy, int width, const wchar_t* text,
	COLORREF color, bool right = false) {
	if (!text || !*text || width <= 0) return;
	const int limit = ui.px(width);
	int tw = SurfTextWFont(font.handle,text);
	wchar_t cut[96]{};
	if (tw > limit) {
		int lo = 0, hi = int((std::min)(wcslen(text), _countof(cut)-4));
		while (lo < hi) {
			const int mid = (lo+hi+1)/2;
			wmemcpy(cut,text,mid);
			wcscpy_s(cut+mid,_countof(cut)-mid,L"...");
			if (SurfTextWFont(font.handle,cut) <= limit) lo = mid;
			else hi = mid-1;
		}
		if (lo && IS_HIGH_SURROGATE(text[lo-1])) --lo;
		if (!lo) return;
		wmemcpy(cut,text,lo);
		wcscpy_s(cut+lo,_countof(cut)-lo,L"...");
		text = cut;
		tw = SurfTextWFont(font.handle,text);
	}
	SurfTextAt(font.handle,ui.px(x) + (right ? limit-tw : 0),ui.px(cy)-font.linePx/2,color,text);
}

int advance(char ch, int h) { return (h*(ch == ':' ? 38 : 68)+50)/100; }

int digits(int x, int cy, int h, const char* value, COLORREF c, bool right = false) {
	int w = h/12;
	for (const char* p=value; *p; ++p) w += advance(*p,h);
	if (right) x -= w;
	for (const char* p=value; *p; ++p) {
		const Region src = *p == ':' ? Colon : *p == '-' ? Dash : Digit(*p-'0');
		sprite(src,x,cy-h/2,(h*src.w+48)/96,h,c);
		x += advance(*p,h);
	}
	return w;
}

int number(int x, int cy, int h, int value, COLORREF c, bool right=false, bool pad=false) {
	char buf[16];
	if (value < 0) return digits(x,cy,h,"--",Muted,right);
	sprintf_s(buf,pad ? "%02d" : "%d",value);
	return digits(x,cy,h,buf,c,right);
}

void icon(int x, int y, int w, int h, int kind, const char* melee = nullptr) {
	if (kind == TW_None) return;
	if (!TeamHudTryDrawWepIconLetterbox(ui.px(x),ui.px(y),ui.px(w),ui.px(h),kind,melee))
		label(ui.caption,x,y+h/2,w,TeamHudWepLabel(kind),Paper);
}

void band(Region src, int x, int y, int width, int height, int start, int stop, COLORREF c, int a=255) {
	if (stop <= start) return;
	sprite(src,x+start,y,stop-start,height,c,a,float(start)/width,float(stop)/width);
}

COLORREF condition(const TeamHudSlot& s) {
	if (s.dead) return Muted;
	if (s.cap || s.hanging || s.incap || s.hp <= 24) return Coral;
	if (s.third || s.hp <= 39) return Gold;
	return Mint;
}

const wchar_t* status(const TeamHudSlot& s) {
	if (s.dead) return UiText(UiId::Text_34b1486b,L"死亡");
	if (s.revive >= 0) return UiText(UiId::Text_e8f5f3ea,L"救援");
	if (s.cap) return UiText(UiId::Text_2a093420,L"被控");
	if (s.hanging) return UiText(UiId::Text_9bb4cb32,L"挂边");
	if (s.incap) return UiText(UiId::Text_a51f774c,L"倒地");
	if (s.third) return UiText(UiId::SignalCritical,L"濒死");
	return nullptr;
}

int health(const TeamHudSlot& s) {
	return std::clamp(s.hp,0,9999) + (s.incap || s.dead ? 0 : std::clamp(s.tempHp,0,9999));
}

void healthRail(const TeamHudSlot& s, int index, int x, int y, int w, int h) {
	const int cap = s.incap ? 300 : (s.maxHp > 0 ? s.maxHp : 100);
	const int solid = w*std::clamp(s.hp,0,cap)/cap;
	const int hp = (std::min)(health(s),cap);
	const int total = w*hp/cap;
	const COLORREF c = condition(s);
	sprite(Rail,x,y,w,h,Paper);
	// The live bar never lags. Only the lost portion lingers. Ignore single
	// points of pill decay and discard the trail on a roster or health-cap change.
	auto& t = trails[index];
	if (t.pawn != s.sampledPawn || t.userid != s.userid || t.capacity != cap
		|| ui.now-t.seen > 250u || s.dead || hp > t.last) {
		t = {s.sampledPawn,s.userid,cap,hp,hp,ui.now,0};
	}
	if (ui.now-t.hit >= 420u) t.peak = hp;
	if (t.last-hp > 1) {
		t.peak = (std::max)(t.peak,t.last);
		t.hit = ui.now;
	}
	t.last = hp;
	t.seen = ui.now;
	if (t.peak > hp) {
		const int age = int(ui.now-t.hit);
		band(Bar,x,y,w,h,total,w*t.peak/cap,Coral,190-age*190/420);
	}
	band(Bar,x,y,w,h,0,solid,c);
	band(Stripes,x,y,w,h,solid,total,c);
	if (s.revive >= 0 && s.revive <= 1)
		band(Bar,x,y+h+2,w,4,0,int(w*s.revive),Paper);
}

void squad() {
	const TeamHudSlot* rows[kTeamHudCardMax]{};
	int n = 0;
	for (const auto& s : g_teamHudSlots) {
		if (s.present) rows[n++] = &s;
		if (n == kTeamHudCardMax) break;
	}
	const int base = ui.h-142, step = n > 4 ? 52 : 66;
	const int top = base-n*step;
	sprite(Shade,0,top-25,548,ui.h-top+25,Ink,211,0,1,true);
	sprite(Dots,0,top,142,ui.h-top,Mint,65,0,1,true);
	for (int i=0; i<n; ++i) {
		const auto& s = *rows[i];
		const int cy = top+i*step+step/2, size = step-9, x = 91-size, y = cy-size/2;
		const auto c = condition(s);
		const int id = TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
		if (id >= 0) {
			tint(s.dead ? Muted : Paper,s.dead ? 135 : 255);
			SurfDrawTextured(ui.px(x),ui.px(y),ui.px(x+size),ui.px(y+size),id);
		} else {
			box(x,y,size,size,Ink,200);
			label(ui.caption,x+2,cy,size-4,TeamHudCharName(s.character),Paper);
		}
		box(x,y,2,size,c);
		box(x,y,size/2,2,c);
		if (s.dead) sprite(Skull,x+size/4,cy-size/4,size/2,size/2,Paper);
		sprite(Badge,104,cy-19,33,19,c);
		number(113,cy-10,14,i+1,Ink);
		const auto state = status(s);
		const int hp = health(s);
		const int remaining = s.dead ? 348 : 342-number(348,cy-10,hp > 999 ? 16 : 21,hp,Paper,true);
		int nameEnd = remaining;
		if (state) {
			const int width = (std::min)(98,int(SurfTextWFont(ui.caption.handle,state)/ui.scale)+3);
			label(ui.caption,remaining-width,cy-10,width,state,c,true);
			nameEnd -= width+6;
		}
		label(ui.name,145,cy-10,nameEnd-145,s.name,s.dead ? Muted : Paper);
		healthRail(s,i,101,cy+6,247,12);
		if (!s.dead) {
			const int gear[] = {s.nade,s.kit,s.pills};
			for (int k=0; k<3; ++k) {
				if (gear[k]) icon(366+36*k,cy-15,29,30,gear[k]);
				else box(376+36*k,cy,9,2,Muted,100);
			}
		}
		box(104,cy+step/2-1,355,1,Paper,48);
	}
	const auto& me = g_teamHudLocal;
	const auto c = condition(me);
	sprite(Shade,0,base-8,605,150,Ink,213,0,1,true);
	sprite(Stripes,31,base+8,37,9,c,200,0,.115f);
	sprite(Cross,36,base+35,44,44,c);
	const int hp = health(me);
	const int tall = hp < 100 ? 69 : hp < 1000 ? 55 : hp < 10000 ? 42 : 33;
	number(86,base+57,tall,hp,Paper);
	const auto state = status(me);
	label(ui.name,222,base+34,state ? 166 : 245,me.name,Paper);
	if (state) label(ui.caption,390,base+34,110,state,c,true);
	else sprite(Diamond,482,base+26,16,16,c);
	healthRail(me,kTeamHudCardMax,215,base+55,289,21);
	if (me.tempHp > 0 && !me.incap) sprite(Pill,512,base+49,27,31,Gold);
	box(34,base+102,489,1,c,148);
	sprite(Slash,522,base+82,10,21,c);
}

// Read the current magazine every Paint, but use Team HUD's bounded cache
// for slot membership. An empty or transient handle must not light slot 1.
void loadout() {
	const auto& me = g_teamHudLocal;
	const int active = TeamHudReadHandleIdx(me.sampledPawn,g_offActiveWeapon);
	const auto& gear = me;
	const int kinds[] = {gear.wep,gear.side,gear.nade,gear.kit,gear.pills};
	const int ids[] = {gear.priWepIdx,gear.sideWepIdx,gear.nadeIdx,gear.kitIdx,gear.pillsIdx};
	int slot = -1;
	if (active > 0) {
		for (int i=0; i<5; ++i)
			if (ids[i] == active) slot = i;
	}
	const int kind = slot >= 0 ? kinds[slot] : TW_None;
	const int x = ui.w-568, y = ui.h-112;
	sprite(Shade,ui.w-638,ui.h-292,638,292,Ink,225,1,0,true);
	sprite(Dots,ui.w-215,ui.h-180,215,180,Gold,92,1,0,true);
	const int speed = int(std::clamp(LocalHorizSpeed(),0.f,9999.f)+.5f);
	number(x+367,y-124,20,speed,Paper,true);
	label(ui.caption,x+372,y-124,43,L"u/s",Paper);
	sprite(Stripes,x+410,y-129,122,10,Paper,85,0,.39f);
	const int filled = (std::min)(speed,400);
	if (filled) sprite(Stripes,x+410,y-129,122*filled/400,10,speed>=300 ? Gold : Mint,
		255,0,.39f*filled/400);
	box(x+302,y-107,230,1,Muted,170);

	int clip = -1, reserve = -1;
	if (kind && TeamHudGunMaxClipKind(kind) > 0) {
		TeamHudReadGunAmmo(me.sampledPawn,active,kind,&clip,slot == 0 ? &reserve : nullptr);
		if (slot == 0 && reserve < 0) reserve = gear.ammo;
	}
	if (clip >= 0) {
		const int capacity = TeamHudGunMaxClipKind(kind);
		const auto c = clip*10 <= capacity ? Coral : clip*5 <= capacity ? Gold : Paper;
		number(x+162,y-54,clip > 99 ? 59 : 70,clip,c,true);
		if (slot == 0) {
			sprite(Slash,x+171,y-72,19,43,Gold);
			number(x+196,y-50,reserve > 999 ? 30 : 38,reserve,Muted);
		}
	} else if (kind) {
		label(ui.title,x+24,y-53,264,TeamHudWepLabel(kind),Paper,true);
	}
	icon(x+309,y-92,216,74,kind,gear.melee);
	const int offsets[] = {0,139,248,337,426,515};
	for (int i=0; i<5; ++i) {
		const int tx = x+offsets[i], w = offsets[i+1]-offsets[i]+17;
		const bool selected = i == slot;
		sprite(Tile,tx,y,w,73,selected ? Gold : Ink,selected ? 42 : 180);
		sprite(Rim,tx,y,w,73,selected ? Gold : Paper,selected ? 255 : 86);
		number(tx+w/6+6,y+13,13,i+1,selected ? Gold : kinds[i] ? Paper : Muted);
		if (selected) {
			sprite(Stripes,tx+4,y+66,50,7,Gold,255,0,.23f);
			box(tx+w/6+1,y,w*5/6-2,2,Gold);
		}
		if (kinds[i]) icon(tx+w/6,y+19,w*2/3,42,kinds[i],gear.melee);
		else box(tx+w/2-6,y+36,12,2,Muted,85);
	}
}

void mission() {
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
	sprite(Shade,0,0,586,211,Ink,214);
	sprite(Dots,0,0,206,128,Mint,64);
	sprite(Pulse,32,24,63,39,Gold);
	sprite(Slash,108,25,13,36,Paper);
	int tx = 137;
	if (level.chapter > 0) {
		tx += number(tx,43,35,level.chapter,Gold,false,true) + 8;
		sprite(Slash,tx,25,14,36,Paper);
		tx += 22;
		tx += number(tx,43,35,level.total > 0 ? level.total : -1,Paper,false,true) + 21;
	}
	label(ui.title,tx,43,504-tx,level.name,Paper);
	sprite(Clock,37,77,22,22,Paper);
	const DWORD sec = RoundElapsedMs()/1000;
	char time[20];
	if (sec >= 3600) sprintf_s(time,"%lu:%02lu:%02lu",sec/3600,sec/60%60,sec%60);
	else sprintf_s(time,"%02lu:%02lu",sec/60,sec%60);
	const int start = 71+digits(71,88,20,time,Paper)+23;
	if (level.total > 0 && level.chapter > 0 && level.chapter <= level.total) {
		const int cells = (std::min)(level.total,16);
		for (int i=0; i<cells; ++i) {
			const int a = start + (434-start)*i/cells;
			const int b = start + (434-start)*(i+1)/cells;
			const int progress = level.chapter*cells - i*level.total;
			sprite(Badge,a,82,b-a-3,11,progress>0 ? Gold : Muted,progress>0 ? 230 : 85);
		}
	}
	box(34,113,447,1,Paper,93);
	const auto counts = SiPresenceHudCounts();
	const auto counter = [](Region symbol, int x, int w, const wchar_t* name, int value, int end) {
		const auto c = value <= 0 ? Muted : value > 1 && symbol.x != Skull.x ? Coral :
			symbol.x == Skull.x && value < 5 ? Paper : Gold;
		sprite(symbol,x,125,w,35,c);
		label(ui.condensed,x+w+7,144,end-x-w-43,name,Paper);
		number(end,144,value > 99 ? 16 : 22,value,c,true,true);
	};
	counter(Skull,35,38,L"SI",counts.special,146);
	counter(Tank,170,46,L"TANK",counts.tanks,315);
	counter(Witch,341,35,L"WITCH",counts.witches,492);
}

void dispatches() {
	bool toast = false;
	for (int i=0; i<4; ++i) {
		KillFeedEntry row{};
		if (!KillFeedRecent(i,ui.now,row)) break;
		const int slide = row.age < 150u ? int(150u-row.age)/6 :
			row.age > 4800u ? int(row.age-4800u)/9 : 0;
		const int cy = 43+41*i, right = ui.w-32+slide;
		const int victim = (std::min)(164,int(SurfTextWFont(ui.name.handle,row.victim)/ui.scale)+3);
		const int target = right-(row.headshot ? 39 : 0);
		const int slash = target-victim-21;
		sprite(Shade,slash-351,cy-21,ui.w-(slash-351),44,Ink,172,1,0);
		if (row.headshot) sprite(Skull,right-30,cy-15,32,30,Gold);
		label(ui.name,target-victim,cy,victim,row.victim,row.infected ? Coral : Mint,true);
		sprite(Slash,slash,cy-11,10,22,row.local ? Gold : Mint);
		if (row.weapon) icon(slash-78,cy-15,66,30,row.weapon,row.melee);
		else sprite(Chevron,slash-57,cy-14,29,28,Paper);
		label(ui.name,slash-285,cy,197,row.attacker,row.local ? Paper : Mint,true);

		if (toast || !row.local || !row.infected || row.age >= 1250u) continue;
		toast = true;
		const int cx = ui.w/2;
		const int y = ui.h-104+int(row.age<150u ? (150u-row.age)/8 : 0);
		const auto c = row.headshot ? Gold : Mint;
		const int spread = (std::min)(39,int(row.age/5u));
		sprite(Glow,cx-185,y-61,370,122,Ink,220);
		sprite(Glow,cx-120,y-49,112,98,c,row.age<240u ? int(240u-row.age)/2 : 0);
		sprite(Skull,cx-111,y-24,52,48,c);
		label(ui.name,cx-48,y-10,146,row.headshot ? UiText(UiId::SignalHeadshot,L"爆头")
			: UiText(UiId::SignalKill,L"击杀"),Paper);
		label(ui.caption,cx-48,y+14,146,row.victim,c);
		box(cx-123-spread,y,spread,2,c);
		box(cx+102,y,spread,2,c);
	}
}
} // namespace

bool SignalHudWanted() {
	return g_optSignalHud && !HudCustomHidden() && !g_hudPostMissionQuiet
		&& g_dbgLocalTeam.load(std::memory_order_relaxed) == 2
		&& !TeamHudLocalIsSpectating() && !HudLayoutSubPage();
}

bool SignalHudReplacingStock() {
	return presented && SignalHudWanted();
}

void SignalHudReset() {
	presented = false;
	level = {};
	trails = {};
}

bool SignalHudBegin() {
	presented = false;
	if (!SignalHudWanted() || IdleSwapHudQuietActive() || failedEpoch == SurfUiFontEpoch()) return false;
	const auto& me = g_teamHudLocal;
	if (!me.present || me.dead || me.ent != EngLocal() || me.sampledPawn != EntGet(me.ent)
		|| !me.nadeValid || g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000
		|| !MenuEnsureSurf() || SurfUiFontsHeld()) return false;
	int sw,sh;
	if (!SurfGetScreenSize(&sw,&sh) || sw <= 0 || sh <= 0) return false;
	ui.scale = (std::min)(sw/1500.f,sh/945.f);
	ui.w = int(sw/ui.scale+.5f);
	ui.h = int(sh/ui.scale+.5f);
	ui.now = GetTickCount();
	ui.atlas = signal_art::Acquire();
	if (ui.atlas < 0) return false;
	constexpr int flags = kFontFlagAntiAlias | kFontFlagDropShadow;
	constexpr int italic = flags | 0x001; // vgui::ISurface::FONTFLAG_ITALIC
	if (!SurfAcquireOwnedHudFont(ui.name,ui.px(24),800,italic)
		|| !SurfAcquireOwnedHudFont(ui.caption,ui.px(18),700,flags)
		|| !SurfAcquireOwnedHudFont(ui.title,ui.px(37),900,italic)
		|| !SurfAcquireOwnedHudFont(ui.condensed,ui.px(23),800,italic,"Bahnschrift Condensed"))
		return false;
	return true;
}

void SignalHudPaint() {
	squad();
	loadout();
	mission();
	dispatches();
	presented = ui.atlas >= 0;
}
