#include "hud/suites/orbit/skeeto_orbit_suite.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/suites/common/skeeto_suite_canvas.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "navigation/skeeto_navigation.h"

namespace hud_suite::orbit_suite {
namespace {
// Top drop and feed origin chosen by the squad around the minimap.
struct Page { int drop, feed; bool compact; };
Page page{};
constexpr COLORREF Ion = RGB(108,133,255);

void orbitVitals(const TeamHudSlot& me) {
	const int cx=ui.w/2, hp=health(me);
	const auto c=condition(me);
	const int pulse=c==Coral ? 208-abs(int(ui.now%920)-460)/3 : 84;
	soft(Glow,cx-397,0,794,121,Ink,242);
	soft(Glow,cx-194,0,388,108,c==Coral ? Coral : Ion,pulse);
	soft(Glow,cx-87,0,174,116,Ink,186);
	const auto [solid,total,peak,fade]=healthSpan(me,kTeamHudCardMax,226);
	stamp(OrbitHeart,cx-58,2,c);
	for (int side : {-1,1}) {
		const int origin=ui.px(cx+side*59);
		auto layer=[&](int key,int start,int end,COLORREF tint,int alpha) {
			if (!ui.atlas || end<=start) return;
			auto tile=ui.atlas->marks[key];
			const int offset=ui.px(start);
			tile.x+=offset;
			tile.w=ui.px(end)-offset;
			blit(tile,origin+(side>0 ? offset : -ui.px(end)),ui.px(29),tile.w,tile.h,tint,alpha,side<0);
		};
		layer(OrbitScale,0,236,c,203);
		layer(OrbitWing,0,236,Muted,72);
		if (fade) layer(OrbitWing,total,peak,Coral,fade);
		layer(OrbitWing,0,solid,c,255);
		layer(OrbitWing,solid,total,Paper,248);
		if (total) soft(Glow,cx+side*(59+total)-37,42-21*total*total/(236*236),74,26,c,124);
	}
	centeredNumber(cx,53,hp<100 ? 55 : hp<1000 ? 42 : hp<10000 ? 35 : 30,hp,c==Mint ? Paper : c);
	const auto state=status(me);
	const auto title=state ? state : me.name;
	const int w=(std::min)(220,int(SurfTextWFont(ui.caption.handle,title)/ui.scale)+3+(speaking(me) ? voiceSpan : 0));
	survivorLabel(me,ui.caption,cx-w/2,97,w,title,c);
	if (me.tempHp>0 && !me.incap) stamp(Pill,cx+w/2+8,83,Paper);
	if (me.revive>=0 && me.revive<=1) box(cx-90,113,int(180*me.revive),4,Paper);
}

// VGUI can round both fonts up to its minimum height on small displays.
int orbitLineGap() {
	return (std::max)(24,int(ceilf((ui.caption.linePx+ui.name.linePx)*.5f/ui.scale)));
}
int orbitFeedPitch() { return 2*orbitLineGap()+8; }

int directorOffset() {
	const bool stats=HudSuitePartEnabled(HudPartKills);
	return HudSuiteSiCountOn() ? (stats ? 260 : 201) : (stats ? 210 : 143);
}

void squad(const TeamHudSlot* const* rows,int n) {
	page={0,43,false};
	int mx,my,size;
	if (skeeto_nav::MinimapBounds(mx,my,size)) {
		const int bottom=int((my+size)/ui.scale);
		if (mx<ui.px(379) && my<ui.px(276) && bottom<ui.h-535) page.drop=bottom;
		if (mx+size>ui.px(ui.w-530) && my<ui.px(184) && bottom<=ui.h-212-62*n)
			page.feed=bottom+32;
	}
	// Reserve only the occupied rows. Their foreground remains anchored to
	// the same minimap offset even if the chapter line is switched off.
	const bool mission=HudSuiteMissionOn(),threats=HudSuiteSiCountOn();
	const bool stats=HudSuitePartEnabled(HudPartKills),director=HudSuitePartEnabled(HudPartDirector);
	const int last=director ? directorOffset() : stats ? (threats ? 219 : 169) : threats ? 143 : 108;
	const int first=mission ? 0 : 112;
	if (mission || threats || stats || director)
		soft(Shade,0,page.drop+first,465,last-first+48+(last-first)/5,Ink,181);
	if (ui.self) orbitVitals(*ui.self);
	// When a corner map and a large squad share this column, protect the
	// 62-unit portrait frames by folding each orbit node onto a single line.
	const int stack=4*orbitFeedPitch()+4;
	page.compact=ui.h-page.feed-stack<62*n;
	const int reserve=HudSuitePartEnabled(HudPartFeed) && !page.compact ? stack : 180;
	const int pitch=n ? (std::min)(92,(ui.h-page.feed-reserve)/n) : 0;
	const int faceSize=(std::min)(58,pitch-9);
	const int left=ui.w-326, top=ui.h-36-n*pitch;
	if (n) {
		const int fade=55+n*8;
		soft(Shade,ui.w-438,top-fade,438,ui.h-top+fade,Ink,208,true,true);
	}
	for (int i=0;i<n;++i) {
		const auto& s=*rows[i];
		const auto c=condition(s);
		const int cy=top+pitch*i+pitch/2, face=ui.w-65;
		const int x=face-faceSize/2, y=cy-faceSize/2;
		soft(Glow,face-48,cy-39,96,78,c,s.dead ? 24 : 59);
		const int id=TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
		if (id>=0) {
			tint(s.dead ? Muted : Paper,s.dead ? 114 : 255);
			SurfDrawTextured(ui.px(x),ui.px(y),ui.px(x+faceSize),ui.px(y+faceSize),id);
		} else if (!s.dead) centeredNumber(face,cy,22,i+1,Paper,true);
		if (s.dead) stamp(Dead,face-16,cy-15,Paper);
		stamp(OrbitFrame,face-39,cy-31,c,s.dead ? 115 : 246);
		const auto state=status(s);
		int end=left+218;
		if (!s.dead) end-=number(end,cy-17,health(s)>999 ? 16 : 22,health(s),c,true)+10;
		if (state) {
			const int w=(std::min)(86,int(SurfTextWFont(ui.micro.handle,state)/ui.scale)+3);
			label(ui.micro,end-w,cy-17,w,state,c,true);
			end-=w+8;
		}
		survivorLabel(s,ui.name,left,cy-17,end-left,s.name,s.dead ? Muted : Paper);
		const auto [solid,total,peak,fade]=healthSpan(s,i,218);
		stamp(OrbitRail,left,cy-2,Muted,s.dead ? 50 : 88);
		if (s.dead) continue;
		if (fade) stamp(OrbitRail,left,cy-2,Coral,fade,total,peak);
		stamp(OrbitRail,left,cy-2,c,255,0,solid);
		stamp(OrbitRail,left,cy-2,Paper,255,solid,total);
		if (total) {
			soft(Glow,left+total-22,cy-6,40,18,c,88);
			box(left+total-2,cy-2,2,10,Paper,227);
		}
		if (s.revive>=0 && s.revive<=1) box(left,cy+8,int(218*s.revive),2,Paper);
		const int gear[]={s.gear.nade,s.gear.kit,s.gear.pills};
		for (int k=0;k<3;++k) icon(left+k*33,cy+10,27,22,gear[k]);
		if (director) intensity(s,left+143,cy+21,OrbitMeter,105);
	}
}

void gauge(const Gauge& g) {
	const auto color=gaugeColor(g.fraction,Mint);
	const auto at=verticalGauge(g,38,Paper,color);
	const int cap=ui.px(4);
	gaugePointer(g,at.markerX,at.y+std::clamp(at.skip,cap,g.fill.h-cap),color);
}

void weapon(const Loadout& l) {
	const auto& [gear,kinds,slot,clip,reserve,capacity]=l;
	const int cx=139, cy=ui.h-135;
	const bool loaded=clip>=0 && capacity>0;
	const float fraction=loaded ? (std::min)(1.f,float(clip)/capacity) : 1.f;
	const auto c=fraction<=.15f ? Coral : fraction<=.33f ? Gold : Mint;
	soft(Shade,0,ui.h-320,685,320,Ink,170,false,true);
	if (ui.self==&g_teamHudLocal) {
		const int speed=int(std::clamp(LocalHorizSpeed(),0.f,9999.f)+.5f);
		number(512,cy-34,16,speed,speed>=300 ? Gold : Mint,true);
		stamp(Unit,521,cy-40,Muted);
	}
	soft(Glow,0,cy-133,278,266,c==Mint ? Ion : c,c==Coral ? 224-abs(int(ui.now%920)-460)/3 : 145);
	soft(Glow,cx-107,cy-108,214,216,Ink,249);
	stamp(OrbitDial,cx-103,cy-103,Paper,217);
	stamp(OrbitCharge,cx-103,cy-103,c,57);
	if (ui.atlas && loaded && clip) {
		// Reveal the symmetric sweep by angle, so every notch costs the same ammo.
		auto r=ui.atlas->marks[OrbitCharge];
		const int skip=fraction==1.f ? 0 : ui.px(int(103-85*std::cos(2.5656f*(1-fraction))));
		r.y+=skip;
		r.h-=skip;
		blit(r,ui.px(cx-103),ui.px(cy-103)+skip,r.w,r.h,c,255);
	}
	if (loaded) {
		const int h=clip<100 ? 55 : clip<1000 ? 42 : 30;
		centeredNumber(cx,cy-3,h,clip,c==Mint ? Paper : c,true);
		if (slot==0) centeredNumber(cx,cy+43,20,reserve,Muted);
		icon(cx-45,cy-62,90,26,kinds[slot],gear.melee);
	} else if (slot>=0) icon(cx-45,cy-34,90,68,kinds[slot],gear.melee);
	else stamp(OrbitLogo,cx-38,cy-33,Muted);
	if (slot>=0) label(ui.name,261,cy-34,195,TeamHudWepLabel(kinds[slot]),Paper);
	box(254,cy-9,313,1,Muted,116);
	box(254,cy-10,45,3,c);
	for (int i=0;i<5;++i) {
		const bool active=slot==i;
		const int x=282+70*i, y=cy+45+(i-2)*(i-2)*3-(active ? 9 : 0);
		soft(Glow,x-48,y-48,96,96,active ? Ion : Ink,active ? 173 : 190);
		stamp(OrbitSocket,x-33,y-33,active ? c : Paper,active ? 255 : kinds[i] ? 135 : 57);
		if (active) {
			soft(Glow,x-32,y+4,64,37,c,138);
			box(x-8,y+25,16,3,c);
		}
		if (kinds[i]) icon(x-22,y-16,44,32,kinds[i],gear.melee);
		else box(x-6,y,12,2,Muted);
		centeredNumber(x,y+39,13,i+1,active ? c : Muted);
	}
}

void missionHeader(const char* time) {
	const int y=page.drop;
	soft(Glow,0,y,149,129,Ion,125);
	stamp(OrbitLogo,32,y+20,Mint);
	missionTitle(123,y+42,273);
	int tx=123;
	if (level.chapter>0) {
		tx+=number(tx,y+84,20,level.chapter,Mint,false,true)+7;
		if (level.total>0) {
			box(tx,y+75,2,18,Muted,140);
			tx+=number(tx+9,y+84,16,level.total,Muted,false,true)+16;
		}
	}
	stamp(Clock,tx,y+74,Muted);
	digits(tx+28,y+84,20,time,Paper);
	box(40,y+108,302,1,Mint,126);
	if (level.total>0 && level.chapter>0) {
		const int cells=(std::min)(level.total,16);
		for (int i=0;i<cells;++i) {
			const int start=302*i/cells;
			const bool reached=i*level.total<level.chapter*cells;
			box(40+start,y+107,302/cells-5,3,reached ? Mint : Muted,reached ? 255 : 76);
		}
	}
}

void threat(int, int symbol, int, int value) {
	const auto c = threatColor(symbol,value);
	const int left=symbol==Biohazard ? 42 : symbol==Tank ? 147 : 252;
	const int y=page.drop+143;
	stamp(symbol,left,y-kCommonSizes[symbol].h/2,Mint,value>0 ? 255 : 145);
	number(left+45,y,value>99 ? 16 : 22,value,c,false,true);
}

void kills() {
	const wchar_t* captions[5];
	killCaptions(captions);
	const int y=page.drop+193-(HudSuiteSiCountOn() ? 0 : 50);
	for (int i=0;i<5;++i) {
		const int x=41+68*i, count=ElimCountAt(i);
		label(ui.micro,x,y,i==4 ? 115 : 66,captions[i],Muted);
		number(x,y+26,count>9999 ? 13 : count>999 ? 16 : 22,count,count ? Paper : Muted);
	}
}

void director(bool known, int phase) {
	const int cy=page.drop+directorOffset();
	stamp(DirectorText,41,cy-6,Muted);
	if (known) stamp(Mark(BuildUp+phase),136,cy-7,phaseColor(phase));
	else digits(136,cy,16,"--",Muted);
	if (ui.self) intensity(*ui.self,267,cy,OrbitMeter,105);
}

void clock(const char* text, int) { digits(ui.w-34,ui.h-20,16,text,Muted,true); }

void feedRow(const KillFeedEntry& row,int y,COLORREF victim,float motion) {
	// Stack the callsign above the target. Orbit nodes share a fixed vertical axis.
	const int edge=ui.w-30, end=edge-81;
	const auto beam=row.local ? Mint : Ion;
	const bool compact=page.compact;
	const int aw=feedWidth(ui.caption,row.attacker,compact ? 144 : 205);
	const int vw=feedWidth(ui.name,row.victim,compact ? 136 : 205);
	const int span=(std::max)(aw,vw);
	const int weapon=end-(compact ? vw : span)-48-int(20*motion);
	const int left=weapon-(compact ? aw+112 : 112);
	soft(Glow,left,y-41,edge-left+27,82,Ink,241);
	soft(Glow,weapon-79,y-34,158,68,Ink,164);
	soft(Glow,edge-84,y-33,112,66,beam,65);
	stamp(FeedWing,edge-80,y-20,beam);
	if (row.headshot) stamp(Feed,edge-37,y-15,Gold);
	else stamp(FeedNode,edge-29,y-8,victim);
	const int gap=compact ? 0 : orbitLineGap();
	const int upper=y-gap/2-1;
	const int attackerEnd=compact ? weapon-46 : end;
	label(ui.caption,attackerEnd-aw,upper,aw,row.attacker,row.local ? Mint : Muted,true);
	label(ui.name,end-vw,upper+gap,vw,row.victim,victim,true);
	feedWeapon(row,weapon,y,68);
}

int feedTop() { return page.feed; }

void feed(const KillFeedEntry& row, int i, int& top, COLORREF victim, float motion) {
	feedRow(row,top+i*(page.compact ? 41 : orbitFeedPitch()),victim,motion);
}

int announcementMargin() { return 104; }

void announcement(const Announcement& a) {
	const auto& row=a.row;
	const COLORREF c=a.victim;
	const auto headline=a.headline;
	const int cx=a.cx, y=a.y;
	// The portrait anchors two readings. A pair of satellites converges on the socket.
	const auto beam=row.headshot ? Gold : Mint;
	soft(Glow,cx-278,y-44,556,88,Ink,244);
	soft(Glow,cx-98,y-52,196,104,Ion,183);
	stamp(OrbitSocket,cx-33,y-33,beam);
	toastFace(a,cx);
	const float phase=a.entering*1.35f+.0016f*row.age;
	const int dx=int(42*sinf(phase)),dy=int(42*cosf(phase));
	stamp(FeedNode,cx+dx-8,y+dy-8,beam);
	stamp(FeedNode,cx-dx-8,y-dy-8,c);
	label(ui.name,cx-211,y,151,headline,beam,true);
	label(ui.name,cx+60,y,151,row.victim,c);
}

} // namespace

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Orbit,
		{RGB(242,250,255),RGB(172,202,230),RGB(3,12,33),
			RGB(78,237,255),RGB(255,197,87),RGB(255,77,108)},
		.4f,1460,900,false,Art,
		squad,nullptr,gauge,weapon,
		missionHeader,nullptr,threat,kills,director,
		28,centeredTelemetry,clock,feedTop,feed,announcementMargin,announcement};
	return suite;
}
}
