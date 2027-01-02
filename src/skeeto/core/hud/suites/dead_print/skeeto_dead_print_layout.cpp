#include "hud/suites/dead_print/skeeto_dead_print_suite.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/suites/common/skeeto_suite_canvas.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "navigation/skeeto_navigation.h"

namespace hud_suite::dead_print_suite {
namespace {
// Cast placement, shared with the margin notes and feed of the same frame.
struct Page { int leftDrop, rightDrop, castCenter, directorY, feedY; };
Page page{};

void brush(int x, int y, int w, int h, COLORREF color, int alpha=255) {
	soft(Dots,x-w/16,y,w+w/8,h,color,alpha);
}

void printFace(const TeamHudSlot& s, int x, int y, int size, int ordinal) {
	const int id = TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
	brush(x-3,y-2,size+6,size+6,condition(s),216);
	if (id >= 0) {
		tint(s.dead ? Muted : Paper,s.dead ? 134 : 255);
		SurfDrawTextured(ui.px(x),ui.px(y),ui.px(x+size),ui.px(y+size),id);
	} else {
		box(x,y,size,size,Ink,216);
		if (!s.dead && !s.incap && !s.hanging && !s.cap) {
			if (ordinal) number(x+size/2-8,y+size/2,22,ordinal,Paper);
			else label(ui.caption,x+6,y+size/2,size-12,TeamHudCharName(s.character),Paper);
		}
	}
	if (s.dead) stamp(Dead,x+size/2-16,y+size/2-15,Paper);
	else if (s.incap || s.hanging || s.cap) {
		box(x,y,size,size,Coral,82);
		const int half = size/4;
		box(x+size/2-half,y+size/2-4,half*2,8,Paper);
		box(x+size/2-4,y+size/2-half,8,half*2,Paper);
	}
}

void squad(const TeamHudSlot* const* rows, int n) {
	const int center=ui.w/2;
	// Share the same minimap reservation between the cast, margin notes and feed.
	page={};
	int x0=214, x1=ui.w-214;
	int mx,my,size;
	if (skeeto_nav::MinimapBounds(mx,my,size)) {
		const int l=int(mx/ui.scale), r=int((mx+size)/ui.scale);
		const int top=int(my/ui.scale), bottom=int((my+size)/ui.scale);
		if (bottom<ui.h-425) {
			if (l<210 && top<235) page.leftDrop=bottom;
			if (r>ui.w-210 && top<160) page.rightDrop=bottom;
			if (top<210 && r<center) x0=(std::max)(x0,r+8);
			if (top<210 && l>center) x1=(std::min)(x1,l-8);
			if (r>ui.w-550 && top<410) page.feedY=bottom+36;
		}
	}
	constexpr int pitch=264;
	const int limit=std::clamp((x1-x0)/pitch,2,4);
	const int lines=(n+limit-1)/limit;
	const int columns=lines ? (n+lines-1)/lines : 1;
	const int margin=columns*pitch/2;
	page.castCenter=(std::max)(x0+margin,(std::min)(center,x1-margin));
	page.directorY=lines ? lines*91+28 : 39;
	page.feedY=(std::max)({page.feedY,page.rightDrop+200,page.directorY+44});
	const bool director=HudSuitePartEnabled(HudPartDirector);
	for (int i=0;i<n;++i) {
		const auto& s=*rows[i];
		const int row=i/columns;
		const int count=(std::min)(columns,n-row*columns);
		const int x=page.castCenter-count*pitch/2+pitch*(i%columns)+9, y=23+row*91;
		const auto c=condition(s);
		brush(x,y-4,246,78,Ink,108);
		printFace(s,x,y,65,i+1);
		const int l=x+73;
		int end=l+174;
		if (!s.dead) end-=number(end,y+12,health(s)>999 ? 16 : 22,health(s),c,true)+7;
		survivorLabel(s,ui.caption,l,y+12,end-l,s.name,s.dead ? Muted : Paper);
		healthRail(s,i,l,y+27);
		const auto state=status(s);
		if (state) {
			const int w=(std::min)(94,int(SurfTextWFont(ui.micro.handle,state)/ui.scale)+3);
			box(x-1,y+46,w+5,20,Ink,208);
			label(ui.micro,x+1,y+56,w,state,c);
		}
		if (!s.dead) {
			const int gear[]={s.gear.nade,s.gear.kit,s.gear.pills};
			const int shift=state ? 26 : 0;
			for (int k=0;k<3;++k) {
				icon(l+shift+(state ? 24 : 31)*k,y+43,state ? 21 : 26,24,gear[k]);
			}
		}
		if (director) intensity(s,l+103,y+55);
	}

	if (!ui.self) return;
	const auto& me=*ui.self;
	const auto c=condition(me);
	const int cy=ui.h-91;
	soft(Glow,center-498,cy-89,996,176,Ink,109);
	const int hp=health(me);
	const int tall=hp<100 ? 70 : hp<1000 ? 55 : hp<10000 ? 42 : 35;
	const int left=center-350;
	printFace(me,left,cy-23,54,0);
	const int w=number(center-104,cy,tall,hp,c==Mint ? Paper : c,true);
	const int room=246-w-67;
	survivorLabel(me,ui.caption,left+62,cy-10,room,me.name,Paper);
	if (const auto state=status(me)) label(ui.micro,left+62,cy+14,room,state,c);
	else {
		box(left+63,cy+12,17,5,c);
		box(left+69,cy+6,5,17,c);
		if (me.tempHp>0 && !me.incap) stamp(Pill,left+86,cy+1,Gold);
	}
	healthRail(me,kTeamHudCardMax,left,cy+44);

	// The red disk and the wing print use separate plates: only the ink
	// changes on critical health. Keep the crosshair clear.
	const bool critical=c==Coral;
	const int pulse=critical ? 255-abs(int(ui.now%960u)-480)/4 : 200;
	stamp(Rays,center-72,cy-72,critical ? Coral : Gold,pulse);
	stamp(Sun,center-52,cy-52,critical ? Ink : RGB(187,39,28));
	stamp(Moth,center-83,cy-40,Ink);
	stamp(Moth,center-84,cy-42,critical ? Coral : Paper);
}

void loadoutHeader() {
	if (ui.self == &g_teamHudLocal) {
		const int speed = int(std::clamp(LocalHorizSpeed(),0.f,9999.f)+.5f);
		number(ui.w/2+1,ui.h-20,16,speed,speed>=300 ? Gold : Paper,true);
		stamp(Unit,ui.w/2+6,ui.h-26,Paper);
	}
}

void gauge(const Gauge& g) {
	// The spread closes symmetrically towards the central diamond.
	const auto color=gaugeColor(g.fraction,Paper);
	const Region base=g.base, fill=g.fill, trim=g.detail;
	const int cx=g.cx, y=g.cy+ui.px(48), gap=ui.px(4);
	Region wing=fill;
	wing.w=(std::min)(fill.w,(std::max)(ui.px(4),int(fill.w*g.fraction+.5f)));
	for (bool left : {false,true}) {
		const int x=left ? cx-gap-base.w : cx+gap;
		blit(base,x,y,base.w,base.h,Ink,216,left);
		blit(fill,x,y,fill.w,fill.h,g.clip ? Paper : Coral,g.ghost,left);
		blit(trim,x,y,trim.w,trim.h,Gold,175,left);
		if (g.clip) blit(wing,left ? cx-gap-wing.w : x,y,wing.w,wing.h,color,255,left);
	}
	gaugePointer(g,cx,y+ui.px(13),g.fraction<=.33f ? color : Gold);
}

void weapon(const Loadout& l) {
	const auto& [gear,kinds,slot,clip,reserve,capacity]=l;
	const int center=ui.w/2, cy=ui.h-91;
	// Five cards, indexed by distance from the middle. Their outlines turn
	// with the fan while the live item silhouettes stay upright.
	for (int i=0;i<5;++i) {
		const int d=i-2;
		const bool selected=i==slot;
		const int x=ui.w-187+d*61, y=ui.h-86+4*d*d-(selected ? 19 : 0);
		const int card=Card+2*abs(d);
		const auto color=selected ? Paper : kinds[i] ? Gold : Muted;
		soft(card,x-42,y-54,84,108,selected ? RGB(172,40,30) : Ink,selected ? 224 : 108,d<0);
		soft(card+1,x-42,y-54,84,108,color,selected ? 255 : 154,d<0);
		number(x-5+3*d,y-29,13,i+1,color);
		if (kinds[i]) icon(x-26,y-16,52,42,kinds[i],gear.melee);
		else box(x-6,y+4,12,2,Muted);
		if (selected) box(x-10-3*d,y+32,20,3,Paper);
	}
	if (slot<0) return;
	const int kind=kinds[slot], x=center+104;
	const bool loaded=clip>=0 && capacity>0;
	const auto color=loaded && clip*10<=capacity ? Coral : loaded && clip*5<=capacity ? Gold : Paper;
	const int used=loaded ? number(x,cy,clip>999 ? 35 : clip>99 ? 55 : 70,clip,color,false,true)+10 : 0;
	const int remaining=246-used;
	icon(x+used,cy-30,remaining,36,kind,gear.melee);
	if (loaded && slot==0) {
		const int w=number(x+246,cy+23,reserve>999 ? 16 : 20,reserve,Gold,true);
		label(ui.micro,x+used,cy+23,remaining-w-7,TeamHudWepLabel(kind),Paper);
	} else label(ui.caption,x+used,cy+23,remaining,TeamHudWepLabel(kind),Paper,true);
	if (!loaded) {
		brush(x,cy+49,246,6,Gold,190);
		return;
	}
	const int cells=(std::min)(12,capacity);
	const int filled=int((static_cast<long long>((std::min)(clip,capacity))*cells+capacity-1)/capacity);
	for (int i=0;i<cells;++i) {
		const int start=x+i*246/cells;
		const int w=(i+1)*246/cells-i*246/cells;
		const auto tint=i<filled ? (color==Coral ? Coral : Gold) : Paper;
		const int opacity=i<filled ? 255 : 65;
		box(start,cy+48,w-8,11,tint,opacity);
		box(start+w-7,cy+46,3,15,tint,opacity);
	}
}

void missionHeader(const char* time) {
	const int y=ui.h-101;
	soft(Shade,0,y-71,400,172,Ink,108,false,true);
	int tx=32;
	if (level.chapter>0) {
		const int w=level.chapter<100 ? 81 : 105;
		brush(tx,y-26,w,74,RGB(204,48,34));
		const int digitH=level.chapter<100 ? 42 : 30;
		const int shift=level.total>0 ? 0 : 10;
		number(tx+11,y+shift,digitH,level.chapter,Paper,false,true);
		if (level.total>0) {
			const int mid=tx+w/2;
			box(mid-26,y+33,9,1,Paper);
			box(mid+16,y+33,9,1,Paper);
			number(mid-10,y+33,13,level.total,Paper,false,true);
		}
		tx+=w+14;
	}
	missionTitle(tx,y,359-tx);
	stamp(Clock,tx,y+30,Paper);
	digits(tx+28,y+40,20,time,Gold);
	if (level.total>0 && level.chapter>0 && level.chapter<=level.total) {
		const int cells=(std::min)(level.total,16);
		for (int i=0;i<cells;++i) {
			const int progress=level.chapter*cells-i*level.total;
			box(34+i*324/cells,y+66,324/cells-4,5,progress>0 ? Coral : Paper,progress>0 ? 255 : 80);
		}
	}
}

void threatBackdrop() {
	soft(Shade,ui.w-248,page.rightDrop,248,208,Ink,106,true);
}

void threat(int, int symbol, int text, int value) {
	const auto c = threatColor(symbol,value);
	const int y=page.rightDrop+(symbol==Biohazard ? 47 : symbol==Tank ? 91 : 135);
	stamp(symbol,ui.w-67,y-kCommonSizes[symbol].h/2,Paper,value>0 ? 255 : 145);
	stamp(text,ui.w-145-kCommonSizes[text].w,y-8,value==0 ? Muted : Paper);
	number(ui.w-84,y,value>99 ? 16 : 22,value,c,true,true);
}

void kills() {
	const int drop=page.leftDrop;
	soft(Shade,0,drop,251,269,Ink,108);
	const wchar_t* captions[5];
	killCaptions(captions);
	brush(28,drop+24,46,38,Coral);
	stamp(Dead,35,drop+28,Ink);
	stamp(KillsText,84,drop+36,Paper);
	box(143,drop+41,56,1,Paper,170);
	for (int i=0; i<5; ++i) {
		const int count = ElimCountAt(i);
		const auto color = count == 0 ? Muted : i<3 ? Paper : Gold;
		const int tall = count>99999 ? 13 : count>9999 ? 16 : 22;
		const int row=drop+84+i*33;
		label(ui.micro,33,row,104,captions[i],Paper);
		number(200,row,tall,count,color,true,true);
	}
}

void director(bool known, int phase) {
	const int cx=page.castCenter;
	const int line=page.directorY;
	soft(Glow,cx-246,line-27,492,54,Ink,108);
	stamp(DirectorText,cx-155,line-6,Paper);
	if (known) {
		const auto phaseMark=Mark(BuildUp+phase);
		stamp(phaseMark,cx-kCommonSizes[phaseMark].w/2,line-7,phaseColor(phase));
	} else digits(cx-14,line,16,"--",Muted);
	if (ui.self) intensity(*ui.self,cx+77,line);
}

void telemetry(const wchar_t* text, COLORREF color, int& line) {
	label(ui.micro,34,line,384,text,color);
	line-=22;
}

void clock(const char* text, int line) { digits(34,line-5,20,text,Muted); }

void feedRow(const KillFeedEntry& row,int y,COLORREF victim,float motion) {
	// A punched paper stub for the attacker, ink and a skull overprint on the tear.
	const int right=ui.w-57;
	const int end=right-(row.headshot ? 44 : 10);
	const int vw=feedWidth(ui.name,row.victim,165);
	const int split=end-vw-89;
	const int aw=(std::max)(48,feedWidth(ui.name,row.attacker,183));
	const int left=split-aw-38;
	y-=int(8*motion);
	brush(split-17,y-22,right-split+27,44,Ink,234);
	const auto stock=row.local ? Gold : Paper;
	stamp(FeedWing,left,y-20,stock);
	box(left+77,y-19,split-left-77,38,stock);
	label(ui.name,left+29,y,aw,row.attacker,Ink);
	feedWeapon(row,split+44,y,68);
	label(ui.name,end-vw,y,vw,row.victim,victim);
	if (row.headshot) {
		brush(end+2,y-16,40,33,Coral);
		stamp(Feed,end+6,y-15,Paper);
	}
}

int feedTop() { return page.feedY; }

void feed(const KillFeedEntry& row, int i, int& top, COLORREF victim, float motion) {
	feedRow(row,top+i*49,victim,motion);
}

int announcementMargin() { return 222; }

void announcement(const Announcement& a) {
	const auto& row=a.row;
	const COLORREF c=a.victim;
	const auto headline=a.headline;
	const int cx=a.cx, y=a.y;
	const int reveal=a.reveal;
	// A torn photo stub and a red overprint, kept above the moth.
	brush(cx-148,y-37,300,74,Ink,246);
	brush(cx-132,y-32,80,64,Paper);
	toastFace(a,cx-92);
	for (int i=-2;i<=2;++i) box(cx-47,y+12*i-3,3,6,Muted,202);
	const int w=feedWidth(ui.name,headline,146);
	brush(cx-38,y-31,w+20,33,row.headshot ? Coral : Gold);
	label(ui.name,cx-28,y-14,w,headline,Ink);
	label(ui.caption,cx-28,y+15,155,row.victim,c);
	stamp(Tick,cx+136+reveal/3,y-11,Paper);
	stamp(Tick,cx+148+reveal/3,y-11,Coral);
}

} // namespace

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::DeadPrint,
		{RGB(255,239,208),RGB(186,177,157),RGB(16,15,12),
			RGB(191,219,163),RGB(255,191,85),RGB(255,76,52)},
		.4f,1460,900,false,Art,
		squad,loadoutHeader,gauge,weapon,
		missionHeader,threatBackdrop,threat,kills,director,
		173,telemetry,clock,feedTop,feed,announcementMargin,announcement};
	return suite;
}
}
