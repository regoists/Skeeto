#include "hud/suites/common/skeeto_suite_canvas.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/hud.generated.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "killfeed/skeeto_killfeed_types.h"
#include <cstdio>

namespace hud_suite {
void tint(COLORREF c, int a) {
	SurfColor(GetRValue(c), GetGValue(c), GetBValue(c), a);
}

void box(int x, int y, int w, int h, COLORREF c, int a) {
	if (w <= 0 || h <= 0) return;
	tint(c,a);
	const int left=ui.px(x), top=ui.px(y), right=ui.px(x+w), bottom=ui.px(y+h);
	ui.include(left,top,right,bottom);
	SurfFill(left,top,right,bottom);
}

// Supply texel boundaries. Source maps normalized UVs into its own
// half-texel inset, so undo that mapping once (including mirrored fades).
void blit(Region r, int x, int y, int w, int h, COLORREF c, int alpha,
	bool mirror, bool flip) {
	if (w <= 0 || h <= 0 || alpha <= 0 || !ui.atlas) return;
	const Atlas& a = *ui.atlas;
	const float u0 = (r.x-.5f)/(a.width-1), u1 = (r.x+r.w-.5f)/(a.width-1);
	const float v0 = (r.y-.5f)/(a.height-1), v1 = (r.y+r.h-.5f)/(a.height-1);
	tint(c,alpha);
	if (!SurfDrawTexturedUv(x,y,x+w,y+h,a.id,mirror ? u1 : u0,flip ? v1 : v0,
		mirror ? u0 : u1,flip ? v0 : v1)) {
		ui.atlas = nullptr;
		failedEpoch[int(ui.suite->id)] = SurfUiFontEpoch();
	} else ui.include(x,y,x+w,y+h);
}

void soft(int key, int x, int y, int w, int h, COLORREF c, int alpha,
	bool mirror, bool flip) {
	if (!ui.atlas) return;
	blit(ui.atlas->marks[key],ui.px(x),ui.px(y),ui.px(x+w)-ui.px(x),ui.px(y+h)-ui.px(y),
		c,alpha,mirror,flip);
}

// Both ends of a clipped run use the same rounding as its screen position.
void stamp(int key, int x, int y, COLORREF c, int alpha, int from, int to) {
	if (!ui.atlas) return;
	auto r = ui.atlas->marks[key];
	const int left = ui.px(from);
	const int end = to < 0 ? r.w : ui.px(to);
	r.x += left;
	r.w = end-left;
	blit(r,ui.px(x)+left,ui.px(y),r.w,r.h,c,alpha);
}

int label(const SurfOwnedHudFont& font, int x, int cy, int width, const wchar_t* text,
	COLORREF color, bool right) {
	if (!text || !*text || width <= 0) return 0;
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
		if (!lo) return 0;
		wmemcpy(cut,text,lo);
		wcscpy_s(cut+lo,_countof(cut)-lo,L"...");
		text = cut;
		tw = SurfTextWFont(font.handle,text);
	}
	const int left=ui.px(x) + (right ? limit-tw : 0), top=ui.px(cy)-font.linePx/2;
	ui.include(left,top,left+tw,top+font.linePx);
	SurfTextAt(font.handle,left,top,color,text);
	return tw;
}

void survivorLabel(const TeamHudSlot& slot, const SurfOwnedHudFont& font, int x, int cy,
	int width, const wchar_t* text, COLORREF color, bool right) {
	if (!ui.atlas || !speaking(slot)) {
		label(font,x,cy,width,text,color,right);
		return;
	}
	const int span = (std::min)(voiceSpan,width);
	const int tw = label(font,x+(right ? span : 0),cy,width-span,text,color,right);
	const auto r = ui.atlas->voice[(ui.now/220u)%2];
	const int gap = tw ? ui.px(4) : 0;
	const int left = right ? ui.px(x+width)-tw-gap-r.w : ui.px(x)+tw+gap;
	blit(r,left,ui.px(cy)-r.h/2,r.w,r.h,RGB(255,255,255),255);
}

static int advance(char ch, int h) { return (h*(ch == ':' ? 38 : 68)+50)/100; }

int digits(int x, int cy, int h, const char* value, COLORREF c, bool right) {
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

int number(int x, int cy, int h, int value, COLORREF c, bool right, bool pad) {
	char buf[16];
	if (value < 0) return digits(x,cy,h,"--",Muted,right);
	sprintf_s(buf,pad ? "%02d" : "%d",value);
	return digits(x,cy,h,buf,c,right);
}

void centeredNumber(int x,int cy,int h,int value,COLORREF color,bool pad) {
	char text[16];
	if (value<0) strcpy_s(text,"--");
	else sprintf_s(text,pad ? "%02d" : "%d",value);
	digits(x-int(strlen(text))*advance('0',h)/2,cy,h,text,color);
}

void icon(int x, int y, int w, int h, int kind, const char* melee) {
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
	if (s.third) return UiText(UiId::HudSuiteCritical,L"濒死");
	return nullptr;
}

int health(const TeamHudSlot& s) {
	return std::clamp(s.hp,0,9999) + (s.incap || s.dead ? 0 : std::clamp(s.tempHp,0,9999));
}

HealthSpan healthSpan(const TeamHudSlot& s,int index,int w) {
	const int cap = s.incap ? 300 : (s.maxHp > 0 ? s.maxHp : 100);
	return healthSpan(s,index,w,cap,health(s));
}

HealthSpan healthSpan(const TeamHudSlot& s,int index,int w,int cap,int value) {
	const int solid = w*std::clamp(s.hp,0,cap)/cap;
	const int hp = (std::min)(value,cap);
	const int total = w*hp/cap;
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
	const int fade=t.peak>hp ? 190-int(ui.now-t.hit)*190/420 : 0;
	return {solid,total,w*t.peak/cap,fade};
}

void healthRail(const TeamHudSlot& s, int index, int x, int y) {
	const bool self = index == kTeamHudCardMax;
	const auto fill = self ? Life : Bar;
	const auto w = MarkWidth(ui.suite->art(),fill), h = kCommonSizes[fill].h;
	const auto [solid,total,peak,fade]=healthSpan(s,index,w);
	const COLORREF c = condition(s);
	stamp(self ? Track : Rail,x,y,Paper);
	if (fade) stamp(fill,x,y,Coral,fade,total,peak);
	stamp(fill,x,y,c,255,0,solid);
	stamp(self ? Buffer : Stripes,x,y,c,255,solid,total);
	if (s.revive >= 0 && s.revive <= 1)
		box(x,y+h+2,int(w*s.revive),3,Paper);
}

void intensity(const TeamHudSlot& s, int x, int y, int meter, int track) {
	const int value = std::clamp(s.intensity,0,100);
	const auto c = s.dead ? Muted : value>=80 ? Coral : value>=50 ? Gold : Paper;
	const int top=y-MarkSize(ui.suite->art(),meter).h/2;
	stamp(meter,x,top,Paper,track);
	if (value) stamp(meter,x,top,c,255,0,(std::max)(4,36*value/100));
	number(x+42,y,13,value,c);
}

// The squad panels and SIGNAL's director portraits follow the same visibility
// rule. Resolve the local survivor (including an idle bot) before filtering.
int teammates(const TeamHudSlot** rows) {
	if (HudSuitePartEnabled(HudPartSelfOnly)) return 0;
	int n = 0;
	for (const auto& s : g_teamHudSlots) {
		if (s.present && &s != ui.self) rows[n++] = &s;
		if (n == kTeamHudCardMax) break;
	}
	return n;
}

void missionTitle(int tx,int cy,int available) {
	const auto& font = SurfTextWFont(ui.title.handle,level.name) <= ui.px(available) ? ui.title :
		SurfTextWFont(ui.name.handle,level.name) <= ui.px(available) ? ui.name : ui.caption;
	if (SurfTextWFont(font.handle,level.name) <= ui.px(available)) {
		label(font,tx,cy,available,level.name,Paper);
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
		label(font,tx,cy-12,available,lines[first],Paper);
		if (first+1<n) label(font,tx,cy+12,available,lines[first+1],Paper);
	}
}

COLORREF threatColor(int mark, int value) {
	return value <= 0 ? Muted : mark == Biohazard ? (value < 5 ? Paper : Gold)
		: (value == 1 ? Gold : Coral);
}

COLORREF phaseColor(int phase) {
	const COLORREF phases[] = {Gold,Coral,Paper,Mint};
	return phases[phase];
}

void killCaptions(const wchar_t* (&captions)[5]) {
	captions[0]=UiText(UiId::Text_b1024cf3,L"特感");
	captions[1]=UiText(UiId::TabBoardColCi,L"普感");
	captions[2]=UiText(UiId::HudSuiteMelee,L"刀杀");
	captions[3]=UiText(UiId::HudSuiteSkeet,L"空爆");
	captions[4]=UiText(UiId::HudSuiteMeleeSkeet,L"刀爆");
}

// Feed entries borrow the kill recorder's strings for this Paint only.
// Each suite keeps its own visual order and motion, with no second event queue.
int feedWidth(const SurfOwnedHudFont& font,const wchar_t* text,int limit) {
	return (std::min)(limit,int(SurfTextWFont(font.handle,text)/ui.scale)+4);
}

// Memory and network share one centered footer in the suites using this layout.
void centeredTelemetry(const wchar_t* text,COLORREF color,int& line) {
	const int center=ui.w/2;
	if (line==ui.h-ui.suite->telemetryInset) {
		const int extra=HudSuitePartEnabled(HudPartMemory) && HudSuitePartEnabled(HudPartNetwork) ? 21 : 0;
		soft(Glow,center-287,line-27-extra,574,54+extra,Ink,205);
	}
	const int w=(std::min)(392,int(SurfTextWFont(ui.micro.handle,text)/ui.scale)+2);
	label(ui.micro,center-w/2,line,w,text,color);
	line-=21;
}

void feedWeapon(const KillFeedEntry& row,int cx,int cy,int width) {
	if (row.weapon) icon(cx-width/2,cy-14,width,28,row.weapon,row.melee);
	else stamp(Chevron,cx-14,cy-14,Paper);
}

void toastFace(const Announcement& a, int x) {
	const int y=a.y;
	if (a.portrait>=0) {
		tint(RGB(255,255,255),255);
		SurfDrawTextured(ui.px(x-24),ui.px(y-24),ui.px(x+24),ui.px(y+24),a.portrait);
	} else if (a.row.victimKind==kKfVicWitch) stamp(Witch,x-16,y-16,a.victim);
	else stamp(Toast,x-26,y-24,a.victim);
}

void gaugePointer(const Gauge& g, int x, int y, COLORREF c) {
	blit(g.tip,x-g.tip.w/2,y-g.tip.h/2,g.tip.w,g.tip.h,c,g.pulse);
}

VerticalGauge verticalGauge(const Gauge& g, int dx, COLORREF trim, COLORREF color) {
	const Region base=g.base, fill=g.fill, detail=g.detail;
	const int x=g.cx+ui.px(dx), y=g.cy-base.h/2;
	blit(base,x,y,base.w,base.h,Ink,205);
	blit(fill,x,y,fill.w,fill.h,g.clip ? Paper : Coral,g.ghost);
	blit(detail,x,y,detail.w,detail.h,trim,195);
	const int visible=g.clip ? (std::min)(fill.h,(std::max)(ui.px(3),int(fill.h*g.fraction+.5f))) : 0;
	const int skip=fill.h-visible;
	if (g.clip) blit({fill.x,fill.y+skip,fill.w,visible},x,y+skip,fill.w,visible,color,250);
	const auto& art=ui.suite->art();
	const float v=float(skip)/fill.h;
	const int markerX=x+int(art.gaugePointerX(v)*fill.w/art.gauge.w+.5f);
	return {x,y,skip,markerX};
}
}
