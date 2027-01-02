#include "hud/suites/koi/skeeto_koi_suite.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/suites/common/skeeto_suite_canvas.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "navigation/skeeto_navigation.h"

namespace hud_suite::koi_suite {
namespace {
// Minimap drops and roster height chosen by the squad for this frame.
struct Page { int left, right, roster, margin; };
Page page{};

// The koi and the squad use one health snapshot. The upper current and
// the short strokes have separate native outlines with a common crop.
void koiHealth(const TeamHudSlot& s,int index,int x,int y) {
	const bool own=index==kTeamHudCardMax;
	const auto key=own ? KoiWake : KoiRail;
	const int width=MarkSize(Art(),key).w;
	const auto [solid,total,peak,fade]=healthSpan(s,index,width);
	stamp(key,x,y,Paper,s.dead ? 38 : 80);
	if (s.dead) return;
	if (fade) stamp(key,x,y,Coral,fade,total,peak);
	stamp(key,x,y,condition(s),255,0,solid);
	stamp(key,x,y,Paper,255,solid,total);
	if (own && total>0) stamp(KoiStar,x+total-9,y+1,Gold);
	if (s.revive>=0 && s.revive<=1) box(x,y+MarkSize(Art(),key).h,int(width*s.revive),3,Gold);
}

void squad(const TeamHudSlot* const* rows,int n) {
	page={};
	int mx,my,size;
	if (skeeto_nav::MinimapBounds(mx,my,size)) {
		const int bottom=int((my+size)/ui.scale);
		if (my<ui.px(280) && bottom<ui.h-542) {
			if (mx<ui.px(456)) page.left=bottom;
			if (mx+size>ui.px(ui.w-510)) page.right=bottom;
		}
	}
	const int y=page.left;
	const bool director=HudSuitePartEnabled(HudPartDirector),threats=HudSuiteSiCountOn();
	if (ui.self || director || threats) {
		const int height=ui.self ? 214 : 124;
		const int extra=ui.self ? (int(threats)+int(director))*48 : (threats && director ? 48 : 0);
		soft(Glow,0,y,ui.self ? 538 : 416,height+extra,Ink,219);
	}
	if (ui.self) {
		const auto& me=*ui.self;
		const auto c=condition(me);
		const int hp=health(me);
		soft(KoiWash,36,y+1,480,173,Ink,186);
		stamp(KoiSurf,137,y+102,RGB(255,255,255));
		const int pulse=c==Coral ? 160-abs(int(ui.now%960)-480)/4 : 48;
		soft(Glow,0,y,217,185,c==Coral ? Coral : Gold,pulse);
		koiHealth(me,kTeamHudCardMax,151,y+90);
		stamp(KoiFish,12,y+1,RGB(255,255,255));
		const int h=hp<1000 ? 55 : hp<10000 ? 42 : 35;
		const int start=175+number(160,y+62,h,hp,c==Mint ? Paper : c);
		const auto state=status(me);
		survivorLabel(me,ui.name,start,y+51,440-start,me.name,Paper);
		if (state) label(ui.caption,start,y+78,440-start,state,c);
		else if (me.tempHp>0 && !me.incap) stamp(Pill,start,y+66,Gold);
		else stamp(KoiPetal,start,y+67,Gold);
		if (ui.self==&g_teamHudLocal) {
			const int sy=y+(state || start>317 ? 136 : 79);
			number(402,sy,16,int(std::clamp(LocalHorizSpeed(),0.f,9999.f)+.5f),Muted,true);
			stamp(Unit,409,sy-6,Muted);
		}
	}

	// Keep three teammates in one line. Extra survivors expand upwards,
	// leaving both lower corners available for the optional instruments.
	const int columns=n>4 ? (n+1)/2 : n;
	const int pitch=std::clamp((ui.w-388)/4,266,305);
	page.roster=n ? (n>4 ? 202 : 112) : 0;
	page.margin=n ? (ui.w-columns*pitch)/2 : ui.w/2;
	for (int i=0;i<n;++i) {
		const auto& s=*rows[i];
		const int count=i<columns ? columns : n-columns;
		const int left=ui.w/2-count*pitch/2+(i%columns)*pitch+(pitch-260)/2;
		const int top=ui.h-page.roster+(i/columns)*90+13;
		const auto c=condition(s);
		soft(KoiWash,left-26,top-25,325,118,Ink,213);
		soft(Glow,left-19,top-13,298,103,Ink,160);
		const auto state=status(s);
		stamp(KoiMount,left-8,top-3,s.dead ? Muted : state ? c : Gold,state ? 255 : 206);
		const int face=TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
		if (face>=0) {
			tint(s.dead ? Muted : Paper,s.dead ? 112 : 255);
			SurfDrawTextured(ui.px(left),ui.px(top+5),ui.px(left+56),ui.px(top+61),face);
		} else if (!s.dead) centeredNumber(left+28,top+33,30,i+1,Paper,true);
		if (s.dead) stamp(Dead,left+12,top+18,Gold);
		const int x=left+68;
		const int hp=health(s);
		const int used=s.dead ? 0 : 6+number(x+190,top+14,hp>999 ? 16 : 22,hp,c,true);
		survivorLabel(s,ui.name,x,top+14,190-used,s.name,s.dead ? Muted : Paper);
		koiHealth(s,i,x,top+27);
		if (state) {
			soft(KoiWash,left-12,top+41,97,34,Ink,247);
			const int sw=(std::min)(78,int(SurfTextWFont(ui.micro.handle,state)/ui.scale)+3);
			label(ui.micro,left+28-sw/2,top+57,sw,state,s.dead ? Paper : c);
		}
		if (s.dead) continue;
		const int gear[]={s.gear.nade,s.gear.kit,s.gear.pills};
		for(int j=0;j<3;++j) icon(x+j*32,top+43,25,24,gear[j]);
		if (director) intensity(s,x+113,top+55);
	}
}

void gauge(const Gauge& g) {
	const auto color=gaugeColor(g.fraction,Mint);
	const auto at=verticalGauge(g,47,g.clip ? Gold : Coral,color);
	// Put the tail over the waterline so the final sliver stays visible.
	gaugePointer(g,at.markerX,at.y+at.skip-ui.px(8),g.clip ? RGB(255,255,255) : Coral);
}

void weapon(const Loadout& l) {
	const auto& [gear,kinds,slot,clip,reserve,capacity]=l;
	const int y=page.right, right=ui.w-36;
	const bool loaded=clip>=0 && capacity>0;
	const auto c=loaded && clip*10<=capacity ? Coral : loaded && clip*4<=capacity ? Gold : Paper;
	if (slot>=0) {
		const int wash=loaded ? 456 : 266;
		soft(Glow,ui.w-wash-22,y,wash+22,164,Ink,222);
		soft(KoiWash,ui.w-wash,y+2,wash,161,Ink,193,true);
		const int h=clip>999 ? 35 : clip>99 ? 55 : 70;
		int edge=right;
		if (loaded) {
			if (slot==0) {
				edge-=number(right,y+78,reserve>999 ? 22 : 30,reserve,Gold,true)+11;
				stamp(Slash,edge-18,y+51,Muted);
				edge-=26;
			}
			edge-=number(edge,y+62,h,clip,c,true,true)+18;
		}
		if (loaded) icon(edge-142,y+28,140,42,kinds[slot],gear.melee);
		else icon(edge-73,y+28,72,58,kinds[slot],gear.melee);
		label(ui.caption,edge-182,y+(loaded ? 89 : 105),180,TeamHudWepLabel(kinds[slot]),Paper,true);
		if (loaded) {
			stamp(KoiRail,right-190,y+109,Paper,61);
			const int run=int(190.f*std::clamp(float(clip)/capacity,0.f,1.f));
			stamp(KoiRail,right-190,y+109,c==Paper ? Gold : c,255,190-run);
		}
	}
	// One hanging strip. Only the active lacquer tab breaks the left edge.
	const int pitch=(std::min)(82,(ui.h-y-292)/4);
	const int axis=right-27,top=y+146,bottom=top+pitch*5;
	soft(Glow,axis-102,top-30,165,bottom-top+74,Ink,188);
	box(axis-38,top,76,bottom-top,RGB(15,25,32),188);
	for (int side : {-1,1}) box(axis+side*35,top,1,bottom-top,Gold,137);
	box(axis-44,top-2,88,3,Gold,226);
	box(axis-40,bottom,80,2,Gold,214);
	stamp(KoiKnot,axis-21,bottom,RGB(255,255,255));
	for (int i=0;i<5;++i) {
		const bool chosen=i==slot;
		const int cx=axis-(chosen ? 23 : 6),cy=top+pitch*i+pitch/2;
		if (chosen) {
			stamp(KoiSash,axis-81,cy-34,Gold);
			stamp(KoiSash,axis-81,cy-34,RGB(206,44,23));
		}
		const auto col=chosen ? Paper : kinds[i] ? Gold : Muted;
		number(axis+31,cy-19,13,i+1,col,true);
		if (kinds[i]) icon(cx-24,cy-17,48,38,kinds[i],gear.melee);
		else box(cx-7,cy,14,2,Muted,152);
		if (i<4 && !chosen && slot!=i+1) stamp(KoiPetal,axis-18,cy+pitch/2-10,Gold,154);
	}
}

void missionHeader(const char* time) {
	const int center=ui.w/2;
	const int w=std::clamp(int(SurfTextWFont(ui.title.handle,level.name)/ui.scale)+4,151,351);
	const int tx=center-w/2+(level.chapter>0 ? 47 : 0);
	soft(Glow,center-306,0,612,157,Ink,228);
	if (level.chapter>0) {
		stamp(KoiSeal,tx-97,13,RGB(203,44,21));
		centeredNumber(tx-54,level.total>0 ? 48 : 56,level.chapter>99 ? 20 : 30,level.chapter,Paper,true);
		if (level.total>0) centeredNumber(tx-54,77,13,level.total,Gold,true);
	}
	missionTitle(tx,46,w);
	soft(KoiWash,tx-8,64,w+43,4,Gold,227);
	stamp(KoiPetal,tx,78,Gold);
	digits(tx+46,87,20,time,Paper);
}

void threat(int, int symbol, int, int value) {
	const auto c = threatColor(symbol,value);
	const int left=symbol==Biohazard ? 40 : symbol==Tank ? 148 : 256;
	const int y=page.left+(ui.self ? 170 : 57);
	stamp(symbol,left,y-kCommonSizes[symbol].h/2,Gold,value>0 ? 255 : 145);
	number(left+44,y,value>99 ? 16 : 22,value,c,false,true);
}

void kills() {
	const wchar_t* captions[5];
	killCaptions(captions);
	const int top=ui.h-185;
	soft(Shade,0,top-55,196,240,Ink,106,false,true);
	soft(KoiWash,6,top-44,195,54,Ink,229);
	soft(KoiWash,9,top-40,141,44,RGB(183,38,19),241);
	stamp(KillsText,36,top-26,Paper);
	stamp(KoiPetal,124,top-29,Gold);
	box(24,top-1,1,164,Gold,159);
	for (int i=0;i<5;++i) {
		const int cy=top+13+34*i,count=ElimCountAt(i);
		const int used=number(160,cy,count>999 ? 13 : 20,count,count ? Paper : Muted,true);
		label(ui.micro,36,cy,115-used,captions[i],Muted);
	}
}

void director(bool known, int phase) {
	const int cy=page.left+(HudSuiteSiCountOn() ? (ui.self ? 219 : 105) : (ui.self ? 170 : 57));
	stamp(DirectorText,39,cy-6,Muted);
	if (known) stamp(Mark(BuildUp+phase),130,cy-7,phaseColor(phase));
	else digits(130,cy,16,"--",Muted);
	if (ui.self) intensity(*ui.self,264,cy);
}

void telemetry(const wchar_t* text, COLORREF color, int& line) {
	const int available=(std::min)(384,page.margin-52);
	label(ui.micro,ui.w-32-available,line,available,text,color,true);
	line-=23;
}

void clock(const char* text, int line) { digits(ui.w-32,line-6,16,text,Gold,true); }

void feedRow(const KillFeedEntry& row,int y,COLORREF victim,float motion) {
	// Read along a flowing wash. The red seal lands last, clear of the gear scroll.
	const int right=ui.w-(ui.self ? 206 : 39);
	const int end=right-48;
	const int vw=feedWidth(ui.name,row.victim,(std::min)(161,right-ui.w/2-394));
	const int center=end-vw-30;
	const int aw=feedWidth(ui.name,row.attacker,(std::min)(183,center-ui.w/2-188));
	const int start=center-27-aw;
	const int weapon=start-46;
	y+=int(9*motion);
	soft(KoiWash,weapon-85,y-34,right-weapon+109,68,Ink,234,true);
	stamp(FeedWing,weapon-55-int(14*motion),y-7,Gold,200);
	feedWeapon(row,weapon,y-7,66);
	label(ui.name,start,y,aw,row.attacker,row.local ? Gold : Paper,true);
	stamp(KoiPetal,center-18,y-10,row.local ? Coral : Gold);
	label(ui.name,end-vw,y,vw,row.victim,victim);
	if (row.headshot) stamp(Feed,right-35,y-15-int(8*motion),Coral);
	else stamp(KoiStar,right-28,y-15,Gold,171);
}

int feedTop() { return page.right+(ui.self || ui.w<1660 ? 172 : 56); }

void feed(const KillFeedEntry& row, int i, int& top, COLORREF victim, float motion) {
	feedRow(row,top+i*56,victim,motion);
}

int announcementMargin() { return (std::max)(page.roster+72,88); }

void announcement(const Announcement& a) {
	const auto& row=a.row;
	const COLORREF c=a.victim;
	const auto headline=a.headline;
	const int cx=a.cx, y=a.y;
	const int lift=a.lift, reveal=a.reveal;
	// The seal holds the portrait while the ink and the petals travel outwards.
	soft(KoiWash,cx-163,y-48,285+reveal,96,Ink,239);
	stamp(KoiSeal,cx-131,y-43,RGB(200,43,22));
	toastFace(a,cx-88);
	stamp(KoiPetal,cx-147-reveal,y-10+lift,Gold);
	stamp(KoiPetal,cx+111+reveal,y-10-lift,Gold);
	label(ui.caption,cx-36,y-15,145,headline,row.headshot ? Gold : Paper);
	label(ui.name,cx-36,y+12,145,row.victim,c);
}

} // namespace

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Koi,
		{RGB(255,248,221),RGB(206,197,175),RGB(19,16,17),
			RGB(101,237,192),RGB(255,198,87),RGB(255,87,54)},
		.4f,1460,900,false,Art,
		squad,nullptr,gauge,weapon,
		missionHeader,nullptr,threat,kills,director,
		28,telemetry,clock,feedTop,feed,announcementMargin,announcement};
	return suite;
}
}
