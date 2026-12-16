#include "hud/ammo/skeeto_weapon_capacity.h"
#include "hud/signal/skeeto_signal_hud.h"
#include "hud/signal/skeeto_signal_art.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "hud/satellite/skeeto_si_presence_hud.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "navigation/skeeto_navigation.h"
#include "killfeed/skeeto_killfeed_mod.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "shared/skeeto_ui_text.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/satellite/skeeto_memory_hud.h"
#include "hud/satellite/skeeto_netgraph_hud.h"
#include "killfeed/skeeto_killfeed_types.h"
#include "hud/world/skeeto_director_phase_hud.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include <cmath>
#include <algorithm>
#include <array>
#include <cstdio>

namespace {
using namespace signal_art;
constexpr COLORREF Paper = RGB(255,246,220), Muted = RGB(178,192,191), Ink = RGB(8,17,21);
constexpr COLORREF Mint = RGB(107,249,204), Gold = RGB(255,185,38), Coral = RGB(255,108,77);

struct Layout {
	float scale;
	int w, h;
	const Atlas* atlas;
	DWORD now;
	SurfOwnedHudFont name, caption, title, micro;
	const TeamHudSlot* self;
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
	wchar_t lines[8][80];
	int lineCount, width, fontEpoch;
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

// Supply texel boundaries. Source maps normalized UVs into its own
// half-texel inset, so undo that mapping once (including mirrored fades).
void blit(Region r, int x, int y, int w, int h, COLORREF c, int alpha,
	bool mirror = false, bool flip = false) {
	if (w <= 0 || h <= 0 || alpha <= 0 || !ui.atlas) return;
	const Atlas& a = *ui.atlas;
	const float u0 = (r.x-.5f)/(a.width-1), u1 = (r.x+r.w-.5f)/(a.width-1);
	const float v0 = (r.y-.5f)/(a.height-1), v1 = (r.y+r.h-.5f)/(a.height-1);
	tint(c,alpha);
	if (!SurfDrawTexturedUv(x,y,x+w,y+h,a.id,mirror ? u1 : u0,flip ? v1 : v0,
		mirror ? u0 : u1,flip ? v0 : v1)) {
		ui.atlas = nullptr;
		failedEpoch = SurfUiFontEpoch();
	}
}

void soft(Mark key, int x, int y, int w, int h, COLORREF c, int alpha,
	bool mirror=false, bool flip=false) {
	if (!ui.atlas) return;
	blit(ui.atlas->marks[key],ui.px(x),ui.px(y),ui.px(x+w)-ui.px(x),ui.px(y+h)-ui.px(y),
		c,alpha,mirror,flip);
}

void corner(bool right, bool bottom, COLORREF color, int alpha) {
	if (!ui.atlas) return;
	const auto r = ui.atlas->marks[Dots];
	blit(r,right ? ui.px(ui.w)-r.w : 0,bottom ? ui.px(ui.h)-r.h : 0,r.w,r.h,color,alpha,right,bottom);
}

// Both ends of a clipped run use the same rounding as its screen position.
void stamp(Mark key, int x, int y, COLORREF c, int alpha=255, int from=0, int to=-1) {
	if (!ui.atlas) return;
	auto r = ui.atlas->marks[key];
	const int left = ui.px(from);
	const int end = to < 0 ? r.w : ui.px(to);
	r.x += left;
	r.w = end-left;
	blit(r,ui.px(x)+left,ui.px(y),r.w,r.h,c,alpha);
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
	for (const char* p=value; *p && ui.atlas; ++p) {
		const auto& art = *ui.atlas;
		const auto r = *p == ':' ? art.colon : *p == '-' ? art.dash : art.numbers[h][*p-'0'];
		blit(r,ui.px(x),ui.px(cy)-r.h/2,r.w,r.h,c,255);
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

void healthRail(const TeamHudSlot& s, int index, int x, int y) {
	const bool self = index == kTeamHudCardMax;
	const auto fill = self ? Life : Bar;
	const auto w = sizes[fill].w, h = sizes[fill].h;
	const int cap = s.incap ? 300 : (s.maxHp > 0 ? s.maxHp : 100);
	const int solid = w*std::clamp(s.hp,0,cap)/cap;
	const int hp = (std::min)(health(s),cap);
	const int total = w*hp/cap;
	const COLORREF c = condition(s);
	stamp(self ? Track : Rail,x,y,Paper);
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
		stamp(fill,x,y,Coral,190-age*190/420,total,w*t.peak/cap);
	}
	stamp(fill,x,y,c,255,0,solid);
	stamp(self ? Buffer : Stripes,x,y,c,255,solid,total);
	if (s.revive >= 0 && s.revive <= 1)
		box(x,y+h+2,int(w*s.revive),3,Paper);
}

void squad() {
	const TeamHudSlot* rows[kTeamHudCardMax]{};
	int n = 0;
	for (const auto& s : g_teamHudSlots) {
		if (s.present && &s != ui.self) rows[n++] = &s;
		if (n == kTeamHudCardMax) break;
	}
	const int base = ui.h-132, step = n > 4 ? 52 : 64;
	const int top = base-n*step;
	soft(Shade,0,top-72,618,ui.h-top+72,Ink,151,false,true);
	for (int i=0; i<n; ++i) {
		const auto& s = *rows[i];
		const int cy = top+i*step+step/2, size = step-10, x = 87-size, y = cy-size/2;
		const auto c = condition(s);
		soft(Shade,0,cy-step/2+1,575,step+7,Ink,119);
		const int id = TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
		box(x,y,size,size,Ink,168);
		if (id >= 0) {
			tint(s.dead ? Muted : RGB(255,255,255),s.dead ? 130 : 255);
			SurfDrawTextured(ui.px(x),ui.px(y),ui.px(x+size),ui.px(y+size),id);
		} else if (!s.dead) {
			label(ui.caption,x+2,cy,size-4,TeamHudCharName(s.character),Paper);
		}
		box(x-2,y,2,size,c);
		box(x,y,size/3,1,c);
		if (s.dead) stamp(Dead,x+size/2-13,cy-12,Paper);
		stamp(Badge,102,cy-20,c);
		number(113,cy-10,13,i+1,Ink);
		const auto state = status(s);
		const int hp = health(s);
		const int remaining = s.dead ? 338 : 331-number(338,cy-10,hp > 999 ? 16 : 22,hp,Paper,true);
		int nameEnd = remaining;
		if (state) {
			const int width = (std::min)(98,int(SurfTextWFont(ui.caption.handle,state)/ui.scale)+3);
			label(ui.caption,remaining-width,cy-10,width,state,c,true);
			nameEnd -= width+6;
		}
		label(ui.name,142,cy-10,nameEnd-142,s.name,s.dead ? Muted : Paper);
		healthRail(s,i,99,cy+7);
		if (!s.dead) {
			box(354,cy-14,1,29,Paper,48);
			const int gear[] = {s.nade,s.kit,s.pills};
			for (int k=0; k<3; ++k) {
				if (gear[k]) icon(368+37*k,cy-15,30,31,gear[k]);
				else box(379+37*k,cy,8,2,Muted,84);
			}
		}
	}
	const auto& me = *ui.self;
	const auto c = condition(me);
	soft(Shade,0,base-15,652,147,Ink,227,false,true);
	corner(false,true,c,129);
	box(31,base+2,471,1,Paper,72);
	stamp(Cross,31,base+34,c);
	const int hp = health(me);
	const int tall = hp < 100 ? 70 : hp < 1000 ? 55 : hp < 10000 ? 42 : 35;
	number(80,base+55,tall,hp,Paper);
	const auto state = status(me);
	label(ui.name,222,base+32,state ? 157 : 224,me.name,Paper);
	if (state) label(ui.caption,382,base+32,108,state,c,true);
	else stamp(Accent,447,base+30,c,177);
	healthRail(me,kTeamHudCardMax,210,base+54);
	if (me.tempHp > 0 && !me.incap) stamp(Pill,501,base+48,Gold);
}


// Clip the ribbon at native pixel boundaries so its track stays registered.
void ammoArc(int clip, int capacity) {
	if (!ui.atlas || !SignalEnabled(SigAmmo) || clip < 0 || capacity <= 0) return;
	const auto base = ui.atlas->marks[ArcBase];
	auto fill = ui.atlas->marks[ArcFill];
	const int x = ui.px(ui.w/2+50), y = ui.px(ui.h/2)-fill.h/2;
	blit(base,x,y,base.w,base.h,Ink,195);
	blit(fill,x,y,fill.w,fill.h,Paper,65);
	if (!clip) return;
	const float fraction = (std::min)(1.f,float(clip)/capacity);
	const int visible = (std::min)(fill.h,(std::max)(ui.px(3),int(fill.h*fraction+.5f)));
	const int skip = fill.h-visible;
	fill.y += skip;
	fill.h = visible;
	const auto color = fraction <= .15f ? Coral : fraction <= .33f ? Gold : Mint;
	blit(fill,x,y+skip,fill.w,fill.h,color,250);
}

void loadout() {
	const auto& me = *ui.self;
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
	const int x = ui.w-546, y = ui.h-103;
	soft(Shade,ui.w-713,ui.h-304,713,304,Ink,222,true,true);
	corner(true,true,Gold,163);
	if (ui.self == &g_teamHudLocal) {
		const int speed = int(std::clamp(LocalHorizSpeed(),0.f,9999.f)+.5f);
		number(x+335,y-117,20,speed,Paper,true);
		stamp(Unit,x+342,y-121,Paper);
		stamp(Speed,x+380,y-121,Paper,76);
		const int filled = (std::min)(speed,400);
		stamp(Speed,x+380,y-121,speed>=300 ? Gold : Mint,255,0,sizes[Speed].w*filled/400);
	}

	int clip = -1, reserve = -1;
	const int capacity = kind != TW_None ? WepClipCapResolve(active, kind) : 0;
	if (capacity > 0) {
		TeamHudReadGunAmmo(me.sampledPawn,active,kind,&clip,slot == 0 ? &reserve : nullptr);
		if (slot == 0 && reserve < 0) reserve = gear.ammo;
	}
	ammoArc(clip,capacity);
	if (clip >= 0) {
		const auto c = clip*10 <= capacity ? Coral : clip*5 <= capacity ? Gold : Paper;
		number(x+152,y-56,clip > 99 ? 55 : 70,clip,c,true);
		if (slot == 0) {
			stamp(Slash,x+162,y-76,Gold);
			number(x+189,y-52,reserve > 999 ? 30 : 38,reserve,Paper);
		}
	}
	// The large silhouette, caption and its slot all share the same identity.
	if (kind) {
		label(ui.caption,x+292,y-86,220,TeamHudWepLabel(kind),Gold,true);
		icon(x+303,y-72,205,55,kind,gear.melee);
	}
	constexpr int offsets[] = {0,142,254,341,428};
	constexpr Mark plates[] = {Plate,Secondary,Item,Item,Item};
	constexpr Mark rims[] = {Edge,SecondaryEdge,ItemEdge,ItemEdge,ItemEdge};
	for (int i=0; i<5; ++i) {
		const int tx = x+offsets[i], w = sizes[plates[i]].w;
		const bool selected = i == slot;
		stamp(plates[i],tx,y,Ink,231);
		if (selected) {
			stamp(plates[i],tx,y,Gold,54);
			soft(Glow,tx,y+12,w,63,Gold,43);
			const int phase = int(ui.now%2600u);
			if (phase < 910) soft(Glow,tx+16+(w-60)*phase/910,y+3,43,61,Gold,65);
		}
		stamp(rims[i],tx,y,selected ? Gold : Paper,selected ? 255 : 67);
		number(tx+21,y+13,13,i+1,selected ? Gold : kinds[i] ? Paper : Muted);
		if (selected) {
			box(tx+17,y,w-18,3,Gold);
			stamp(Accent,tx+4,y+57,Gold);
		}
		if (kinds[i]) icon(tx+17,y+17,w-34,39,kinds[i],gear.melee);
		else box(tx+w/2-5,y+35,10,2,Muted,80);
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
	// One continuous background for the complete mission group.
	const int bottom = 151 + (SignalEnabled(SigDirector) ? 60 : 0);
	soft(Shade,0,0,679,bottom+94,Ink,219);
	corner(false,false,Mint,125);
	stamp(Pulse,33,27,Gold);
	int tx = 108;
	if (level.chapter > 0) {
		tx += number(tx,43,35,level.chapter,Gold,false,true) + 9;
		stamp(Divider,tx,26,Paper);
		tx += 23;
		tx += number(tx,43,35,level.total > 0 ? level.total : -1,Paper,false,true) + 20;
	}
	const int titleEnd = SignalEnabled(SigKills) ? (std::min)(558,ui.w/2-239) : 558;
	const int available = titleEnd-tx;
	const auto& font = SurfTextWFont(ui.title.handle,level.name) <= ui.px(available) ? ui.title :
		SurfTextWFont(ui.name.handle,level.name) <= ui.px(available) ? ui.name : ui.caption;
	if (SurfTextWFont(font.handle,level.name) <= ui.px(available)) {
		label(font,tx,43,available,level.name,Paper);
	} else {
		// Page very long workshop titles in two-line groups without cutting a surrogate pair.
		auto& lines = level.lines;
		int& n = level.lineCount;
		if (!n || level.width != ui.px(available) || level.fontEpoch != SurfUiFontEpoch()) {
			level.width = ui.px(available);
			level.fontEpoch = SurfUiFontEpoch();
			n = 0;
			for (const wchar_t* p=level.name; *p && n<_countof(lines); ++n) {
				int lo=1, hi=int(wcslen(p));
				while (lo<hi) {
					const int mid=(lo+hi+1)/2;
					wcsncpy_s(lines[n],p,mid);
					if (SurfTextWFont(font.handle,lines[n]) <= level.width) lo=mid;
					else hi=mid-1;
				}
				if (p[lo] && IS_HIGH_SURROGATE(p[lo-1])) lo += lo>1 ? -1 : 1;
				wcsncpy_s(lines[n],p,lo);
				p+=lo;
			}
		}
		const int first = int(ui.now/4000u%((n+1)/2))*2;
		label(font,tx,31,available,lines[first],Paper);
		if (first+1<n) label(font,tx,55,available,lines[first+1],Paper);
	}
	stamp(Clock,34,78,Paper);
	const DWORD sec = RoundElapsedMs()/1000;
	char time[20];
	if (sec >= 3600) sprintf_s(time,"%lu:%02lu:%02lu",sec/3600,sec/60%60,sec%60);
	else sprintf_s(time,"%02lu:%02lu",sec/60,sec%60);
	const int start = 65+digits(65,88,20,time,Paper)+21;
	if (level.total > 0 && level.chapter > 0 && level.chapter <= level.total) {
		const int cells = (std::min)(level.total,16);
		for (int i=0; i<cells; ++i) {
			const int a = start + (483-start)*i/cells;
			const int b = start + (483-start)*(i+1)/cells;
			const int progress = level.chapter*cells - i*level.total;
			const bool current = progress > 0 && progress <= level.total;
			box(a,current ? 84 : 86,b-a-4,current ? 8 : 4,progress>0 ? Gold : Paper,
				current ? 255 : progress>0 ? 174 : 77);
		}
	}
	const auto counts = SiPresenceHudCounts();
	const auto counter = [](Mark symbol, Mark text, int x, int value, int end) {
		const auto c = value <= 0 ? Muted : symbol == Biohazard ? (value < 5 ? Paper : Gold)
			: (value == 1 ? Gold : Coral);
		const auto identity = symbol == Biohazard ? Paper : symbol == Tank ? Gold : Coral;
		stamp(symbol,x,133-sizes[symbol].h/2,identity,value > 0 ? 255 : 145);
		stamp(text,x+sizes[symbol].w+8,125,value == 0 ? Muted : Paper);
		number(end,133,value > 99 ? 16 : 22,value,c,true,true);
	};
	counter(Biohazard,SpecialText,33,counts.special,137);
	counter(Tank,TankText,168,counts.tanks,310);
	counter(Claws,WitchText,343,counts.witches,482);
}

void killStrip() {
	const int center = ui.w/2;
	const int y = 46;
	soft(Glow,center-299,0,598,119,Ink,211);
	const wchar_t* captions[] = {
		UiText(UiId::Text_b1024cf3,L"特感"), UiText(UiId::TabBoardColCi,L"普感"),
		UiText(UiId::SignalMelee,L"刀杀"), UiText(UiId::SignalSkeet,L"空爆"),
		UiText(UiId::SignalMeleeSkeet,L"刀爆")
	};
	stamp(KillsText,center-221,y-14,Paper);
	stamp(Accent,center-221,y+9,Mint,202);
	for (int i=0; i<5; ++i) {
		const int x = center-152+i*75;
		const int count = ElimCountAt(i);
		const auto color = count == 0 ? Muted : i<3 ? Mint : Gold;
		const int tall = count>99999 ? 13 : count>9999 ? 16 : 22;
		number(x,y-10,tall,count,color,false,true);
		label(ui.micro,x,y+15,i==4 ? 112 : 75,captions[i],Paper);
	}
}

void directorStrip(int y) {
	int phase = 0;
	const bool known = DirectorTempoRead(&phase) && phase>=0 && phase<=3;
	const COLORREF phases[] = {Gold,Coral,Paper,Mint};
	stamp(DirectorText,34,y-16,Muted);
	if (known) stamp(Mark(BuildUp+phase),34,y+5,phases[phase]);
	else digits(34,y+12,22,"--",Muted);

	// Keep portraits in the same order as the squad. Use a second row
	// on expanded servers, with enough room for the local survivor + 8.
	const TeamHudSlot* players[kTeamHudCardMax+1] = {ui.self};
	int count = 1;
	for (const auto& s : g_teamHudSlots)
		if (s.present && &s != ui.self && count <= kTeamHudCardMax) players[count++] = &s;
	const int columns = count>8 ? 5 : 4;
	const int step = columns==5 ? 66 : 82;
	const int face = columns==5 ? 24 : 32;
	for (int i=0; i<count; ++i) {
		const auto& s = *players[i];
		const int x = 163+(i%columns)*step;
		const int cy = y+(count>4 ? (i/columns)*40 : 0);
		const int value = std::clamp(s.intensity,0,100);
		const auto c = s.dead ? Muted : value>=80 ? Coral : value>=50 ? Gold : Mint;
		const int id = TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
		if (id >= 0) {
			tint(RGB(255,255,255),s.dead ? 92 : 255);
			SurfDrawTextured(ui.px(x),ui.px(cy-face/2),ui.px(x+face),ui.px(cy+face/2),id);
		} else if (!i) stamp(Cross,x-5,cy-20,Mint);
		else {
			stamp(Badge,x-3,cy-10,c);
			number(x+8,cy,13,i,Ink);
		}
		const int left = x+face+4;
		number(left,cy-6,16,value,value ? c : Paper);
		stamp(Rhythm,left,cy+6,Paper,65);
		if (value) stamp(Rhythm,left,cy+6,c,255,0,(std::max)(4,36*value/100));
	}
}

void instruments() {
	if (SignalEnabled(SigKills)) killStrip();
	if (SignalEnabled(SigDirector)) directorStrip(185);
	const int center = ui.w/2;
	int line = ui.h-28;
	auto telemetry = [&](const wchar_t* text, COLORREF color) {
		soft(Glow,center-287,line-27,574,54,Ink,205);
		const int w = (std::min)(392,int(SurfTextWFont(ui.micro.handle,text)/ui.scale)+2);
		label(ui.micro,center-w/2,line,w,text,color);
		line -= 21;
	};
	wchar_t text[96]{};
	if (SignalEnabled(SigMemory)) {
		MemoryHudCompact(text);
		telemetry(text,Muted);
	}
	if (SignalEnabled(SigNetwork)) {
		NetGraphHudCompact(text);
		telemetry(text,Paper);
	}
	if (SignalEnabled(SigTime)) {
		SYSTEMTIME t{};
		GetLocalTime(&t);
		char clock[12];
		sprintf_s(clock,"%02d:%02d:%02d",t.wHour,t.wMinute,t.wSecond);
		digits(ui.w-513,ui.h-220,20,clock,Muted);
	}
}

void dispatches() {
	const bool feed = SignalEnabled(SigFeed);
	const bool announce = SignalEnabled(SigAnnouncement);
	if (!feed && !announce) return;
	bool toast = false;
	// At narrow aspect ratios a long attacker/victim pair can reach the counters.
	int top = SignalEnabled(SigKills) && ui.w/2 < 818 ? 103 : 43;
	for (int i=0; i<4; ++i) {
		KillFeedEntry row{};
		if (!KillFeedRecent(i,ui.now,row)) break;
		int red, green, blue;
		KillFeedVicRgb(row.victimKind,&red,&green,&blue);
		const COLORREF c = RGB(red,green,blue);
		if (feed) {
			if (!i) {
				// Leave the minimap unobstructed if it occupies the feed corner.
				int mx, my, size;
				if (skeeto_nav::MinimapBounds(mx,my,size) && mx+size > ui.px(ui.w-530)
					&& my < ui.px(top+152) && my+size < ui.px(ui.h-485))
					top = (std::max)(top,43+int((my+size)/ui.scale));
			}
			const int slide = row.age < 150u ? int(150u-row.age)/6 :
				row.age > 4800u ? int(row.age-4800u)/9 : 0;
			const int cy = top+41*i, right = ui.w-32+slide;
			const int victim = (std::min)(164,int(SurfTextWFont(ui.name.handle,row.victim)/ui.scale)+3);
			const int target = right-(row.headshot ? 39 : 0);
			const int slash = target-victim-21;
			soft(Shade,slash-351,cy-21,ui.w-(slash-351),44,Ink,172,true);
			if (row.headshot) stamp(Feed,right-30,cy-15,Gold);
			label(ui.name,target-victim,cy,victim,row.victim,row.infected ? c : Mint,true);
			stamp(Tick,slash,cy-11,row.local ? Gold : Mint);
			if (row.weapon) icon(slash-78,cy-15,66,30,row.weapon,row.melee);
			else stamp(Chevron,slash-57,cy-14,Paper);
			label(ui.name,slash-285,cy,197,row.attacker,row.local ? Paper : Mint,true);
		}

		if (!announce || toast || !row.local || !row.infected || row.age >= 1250u) continue;
		toast = true;
		const int cx = ui.w/2;
		const int y = ui.h-104+int(row.age<150u ? (150u-row.age)/8 : 0);
		const int portrait = KillFeedBindVictimPortrait(row.victimKind);
		const int spread = (std::min)(39,int(row.age/5u));
		soft(Glow,cx-185,y-61,370,122,Ink,220);
		soft(Glow,cx-120,y-49,112,98,c,row.age<240u ? int(240u-row.age)/2 : 0);
		if (portrait >= 0) {
			tint(RGB(255,255,255),255);
			SurfDrawTextured(ui.px(cx-109),ui.px(y-24),ui.px(cx-61),ui.px(y+24),portrait);
		} else if (row.victimKind == kKfVicWitch) {
			stamp(Witch,cx-101,y-16,c);
		} else {
			stamp(Toast,cx-111,y-24,c);
		}
		label(ui.name,cx-48,y-10,146,row.headshot ? UiText(UiId::SignalHeadshot,L"爆头")
			: UiText(UiId::SignalKill,L"击杀"),Paper);
		label(ui.caption,cx-48,y+14,146,row.victim,c);
		box(cx-123-spread,y,spread,2,c);
		box(cx+102,y,spread,2,c);
		if (!feed) break;
	}
}
} // namespace

bool SignalHudWanted() {
	return g_optSignalHud && !HudCustomHidden() && !g_hudPostMissionQuiet
		&& !HudLayoutSubPage()
		&& (g_dbgLocalTeam.load(std::memory_order_relaxed) == 1
			|| (g_dbgLocalTeam.load(std::memory_order_relaxed) == 2 && !TeamHudLocalIsSpectating()));
}

bool SignalHudNeedsKillFeed() {
	return (SignalEnabled(SigFeed) || SignalEnabled(SigAnnouncement)) && SignalHudReplacingStock();
}

bool SignalHudReplacingStock() {
	return presented && SignalHudWanted();
}

void SignalHudReset() {
	presented = false;
	level = {};
	ui.self = nullptr;
	trails = {};
}

bool SignalHudBegin() {
	presented = false;
	if (!SignalHudWanted() || IdleSwapHudQuietActive() || failedEpoch == SurfUiFontEpoch()) return false;
	ui.self = &g_teamHudLocal;
	if (g_dbgLocalTeam.load(std::memory_order_relaxed) == 1) {
		ui.self = nullptr;
		for (const auto& slot : g_teamHudSlots)
			if (slot.present && slot.idleOwnerUid > 0 && slot.idleOwnerUid == g_localUserId) {
				ui.self = &slot;
				break;
			}
		if (!ui.self) return false;
	} else if (ui.self->ent != EngLocal()) return false;
	const auto& me = *ui.self;
	if (!me.present || me.dead || !me.sampledPawn || me.sampledPawn != EntGet(me.ent)
		|| !me.nadeValid || g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000
		|| !MenuEnsureSurf() || SurfUiFontsHeld()) return false;
	int sw,sh;
	if (!SurfGetScreenSize(&sw,&sh) || sw <= 0 || sh <= 0) return false;
	ui.scale = std::clamp((std::min)(sw/1500.f,sh/1024.f),.5f,2.25f);
	ui.w = int(sw/ui.scale+.5f);
	ui.h = int(sh/ui.scale+.5f);
	ui.now = GetTickCount();
	ui.atlas = signal_art::Acquire(ui.scale);
	if (!ui.atlas) return false;
	constexpr int flags = kFontFlagAntiAlias | kFontFlagDropShadow;
	constexpr int italic = flags | 0x001; // vgui::ISurface::FONTFLAG_ITALIC
	if (!SurfAcquireOwnedHudFont(ui.name,ui.px(24),800,italic)
		|| !SurfAcquireOwnedHudFont(ui.caption,ui.px(18),700,flags)
		|| !SurfAcquireOwnedHudFont(ui.micro,ui.px(15),700,flags)
		|| !SurfAcquireOwnedHudFont(ui.title,ui.px(36),900,italic))
		return false;
	return true;
}

void SignalHudPaint() {
	squad();
	loadout();
	mission();
	instruments();
	dispatches();
	presented = ui.atlas != nullptr;
}
