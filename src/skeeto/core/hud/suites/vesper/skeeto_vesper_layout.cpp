#include "hud/suites/vesper/skeeto_vesper_suite.h"
#include "hud/suites/common/skeeto_suite_widgets.h"

namespace hud_suite::vesper_suite {
namespace {
using namespace widgets;
constexpr COLORREF White=RGB(255,255,255);
int headerX, headerY, starsY, phaseY, feedY;
int shimmer(int offset) {
	return 112+int(136*abs(int((ui.now+offset)%2600)-1300)/1300);
}

// Both wings read from the center outward. Clip before mirroring so one
// change in health advances the same number of physical pixels on each side.
void feathers(const TeamHudSlot& me,int x,int y) {
	constexpr int width=220;
	const auto [solid,total,peak,fade]=healthSpan(me,kTeamHudCardMax,width);
	for (int dir : {-1,1}) {
		const bool left=dir<0;
		const int start=x+dir*70;
		soft(Feather,left ? start-222 : start,y-25,222,82,White,255,left);
		auto band=[&](int from,int to,COLORREF color,int alpha) {
			if (!ui.atlas || to<=from) return;
			auto r=ui.atlas->marks[Plume];
			r.x+=ui.px(from);
			r.w=ui.px(to)-ui.px(from);
			blit(r,ui.px(start)+(left ? -ui.px(to) : ui.px(from)),ui.px(y),r.w,r.h,color,alpha,left);
		};
		band(0,width,Paper,64);
		band(total,peak,Coral,fade);
		band(0,solid,condition(me),255);
		band(solid,total,Paper,255);
		if (total>0) stamp(Nova,start+dir*(std::min)(total,211)-12,y-4,Paper,shimmer(0));
		if (me.revive>=0 && me.revive<=1) {
			const int w=int(180*me.revive);
			box(left ? start-w : start,y+25,w,3,Paper);
		}
	}
}

void vitals(const TeamHudSlot& me) {
	const auto c=condition(me);
	const int cx=ui.w/2,cy=ui.h-103,hp=health(me);
	soft(Panel,cx-359,cy-77,718,169,Ink,205);
	soft(Glow,cx-145,cy-106,290,208,c,c==Coral ? shimmer(0) : 65);
	feathers(me,cx,cy-4);
	stamp(Luna,cx-89,cy-89,White);
	centeredNumber(cx,cy-5,hp>999 ? 30 : hp>99 ? 42 : 55,hp,c==Mint ? Paper : c);
	survivorLabel(me,ui.name,cx-266,cy-35,185,me.name,Paper,true);
	if (const auto state=status(me)) label(ui.caption,cx+82,cy-34,171,state,c);
	else if (me.tempHp>0) stamp(Pill,cx+85,cy-47,Gold);
	velocity(cx+217,cy+54,Paper);
}

void squad(const TeamHudSlot* const* rows,int n) {
	const auto map=corners(442,320);
	const bool mission=HudSuiteMissionOn(),threats=HudSuiteSiCountOn();
	const bool showDirector=HudSuitePartEnabled(HudPartDirector);
	const int stars=mission ? 133 : 45;
	const int phase=stars+(threats ? 50 : 0);
	const int height=showDirector ? phase+40 : threats ? stars+44 : mission ? 123 : 0;
	// Never force the minimum card pitch through the chapter block. If the
	// minimap fills the left rail, dock the whole block above the kill feed.
	const int bottom=ui.h-88;
	constexpr int minPitch=44;
	const bool right=map.left && map.left+height+n*minPitch>bottom;
	headerX=right ? ui.w-426 : 0;
	headerY=right ? 0 : map.left;
	starsY=headerY+stars;
	phaseY=headerY+phase;
	feedY=(right ? height : map.right)+45;
	if (height) {
		const int w=right ? (std::min)(493,ui.w/2-318) : mission ? 493 : 422;
		soft(Shade,right ? ui.w-w : 0,headerY,w,height,Ink,179,right);
	}
	if (ui.self) vitals(*ui.self);
	// Long rosters beside a minimap lose decorative margins before face or gear.
	const int top=map.left+(right ? 0 : height);
	const int pitch=n ? std::clamp((bottom-top)/n,minPitch,98) : 0;
	for(int i=0;i<n;++i) {
		const auto& s=*rows[i];
		const int cy=bottom-pitch*(n-i)+pitch/2;
		const bool compact=pitch<84;
		const bool narrow=pitch<58;
		const int side=narrow ? 34 : compact ? 40 : 56;
		const int x=compact ? 83 : 106;
		const int mid=x-side/2-15;
		const auto c=condition(s);
		soft(Panel,0,cy-pitch/2,narrow ? 485 : 356,pitch,Ink,compact ? 196 : 115);
		if (!compact) {
			stamp(Pennant,mid+22,cy-39,White);
			stamp(Niche,mid-37,cy-42,White);
		} else box(mid-side/2-2,cy-side/2-2,side+4,side+4,Gold,160);
		face(s,i,mid-side/2,cy-side/2,side);
		const int hp=health(s);
		const int baseline=cy-(narrow ? 9 : 17);
		const int used=s.dead ? 0 : number(x+190,baseline,hp>=1000 ? 16 : 22,hp,c,true)+9;
		survivorLabel(s,compact ? ui.caption : ui.name,x,baseline,190-used,s.name,s.dead ? Muted : Paper);
		healthRail(s,i,x,baseline+13);
		const int gearX=narrow ? x+203 : x;
		if (!s.dead) supplies(s,gearX,narrow ? cy-15 : cy+10,compact ? 17 : 22);
		const auto state=status(s);
		const int infoY=cy+(narrow ? 10 : 20);
		if (state) label(ui.micro,gearX+(narrow ? 0 : 77),infoY,narrow ? 87 : 114,state,c,!narrow);
		else if (showDirector) intensity(s,narrow ? gearX : x+115,infoY);
		if (!narrow && (s.cap || s.incap || s.hanging)) stamp(Nova,x+204,cy-15,c,shimmer(i*63));
	}
}

void gauge(const Gauge& g) {
	const auto at=verticalGauge(g,-78,Gold,gaugeColor(g.fraction,Mint));
	gaugePointer(g,at.markerX,at.y+at.skip,g.clip ? Paper : Coral);
}

void weapon(const Loadout& l) {
	const int x=ui.w-376, y=ui.h-68;
	soft(Shade,x-84,y-190,460,258,Ink,188,true,true);
	if (l.clip>=0) {
		const int h=l.clip>999 ? 38 : l.clip>99 ? 55 : 70;
		const int ammo=number(x+264,y-98,h,l.clip,rounds(l),true,true);
		stamp(Nova,x+264,y-104,Gold);
		if (l.slot==0) number(x+292,y-90,l.reserve>999 ? 20 : 22,l.reserve,Paper);
		activeWeapon(l,x+8,y-124,(std::min)(138,246-ammo),47);
	} else activeWeapon(l,x+83,y-133,175,59);
	for (int i=0;i<5;++i) {
		const bool selected=l.slot==i;
		const int cx=x+40+i*70,cy=y+(selected ? -10 : 0);
		const int radius=selected ? 39 : 33;
		stamp(selected ? Facet : Prism,cx-radius,cy-radius,White);
		if (selected) {
			soft(Glow,cx-47,cy-38,94,76,Gold,102);
			stamp(Diadem,cx-45,cy-61,Gold);
		}
		icon(cx-23,cy-15,46,27,l.kinds[i],l.gear.melee);
		number(cx+5,cy+18,13,i+1,selected ? Gold : Paper,true);
	}
}

void mission(const char* time) {
	const int y=headerY+43;
	int left=headerX+34;
	if (level.chapter>0) {
		stamp(Niche,headerX+21,y-39,White);
		centeredNumber(headerX+58,y-5,level.chapter>99 ? 20 : 30,level.chapter,Paper,true);
		if (level.total>0) centeredNumber(headerX+58,y+18,13,level.total,Gold,true);
		left=headerX+108;
	}
	missionTitle(left,y-2,295);
	stamp(Clock,left,y+28,Gold);
	digits(left+31,y+37,20,time,Paper);
}
void threat(int i,int mark,int,int value) {
	const int x=headerX+29+105*i;
	stamp(mark,x,starsY-16,value ? Gold : Muted,value ? 255 : 171);
	number(x+44,starsY,value>99 ? 16 : 22,value,threatColor(mark,value),false,true);
}
void director(bool known,int phase) {
	stamp(DirectorText,headerX+40,phaseY-6,Muted);
	phaseName(headerX+136,phaseY,known,phase);
	if (ui.self) intensity(*ui.self,headerX+259,phaseY);
}
void kills() {
	const int cx=ui.w/2;
	const wchar_t* captions[5];
	killCaptions(captions);
	soft(Panel,cx-318,0,636,95,Ink,208);
	for (int i=0;i<5;++i) {
		const int x=cx+99*(i-2),count=ElimCountAt(i);
		if (i!=0) stamp(Nova,x-62,31,Gold,183);
		centeredNumber(x,31,count>999 ? 16 : 22,count,count ? Paper : Muted);
		centerText(ui.micro,x,57,95,captions[i],Gold);
	}
	stamp(Diadem,cx-45,68,Gold,191);
}
void telemetry(const wchar_t* text,COLORREF c,int& line) {
	cornerShade(line,21,417);
	label(ui.micro,33,line,336,text,c);
	line-=21;
}
void clock(const char* text,int line) {
	cornerShade(line,21,417);
	stamp(Clock,33,line-10,Gold);
	digits(60,line,16,text,Gold);
}

int feedTop() { return feedY; }
void feed(const KillFeedEntry& row,int,int& top,COLORREF victim,float motion) {
	const int right=ui.w-23-int(22*motion);
	const int x=right-(row.headshot ? 41 : 0);
	const int vw=feedWidth(ui.name,row.victim,144),aw=feedWidth(ui.caption,row.attacker,144);
	const int pivot=x-vw-79;
	soft(Shade,pivot-aw-156,top-25,ui.w-pivot+aw+155,56,Ink,194,true);
	stamp(FeedWing,pivot-aw-84,top-20,Gold,row.local ? 253 : 169);
	label(ui.caption,pivot-aw,top,aw,row.attacker,row.local ? Gold : Paper,true);
	feedWeapon(row,pivot+39,top,62);
	label(ui.name,x-vw,top,vw,row.victim,victim,true);
	if (row.headshot) stamp(Feed,right-32,top-15,Gold);
	top+=58;
}
int margin() { return ui.self ? 277 : 97; }
void announce(const Announcement& a) {
	const int x=a.cx,y=a.y;
	soft(Panel,x-239,y-73,478,146,Ink,231);
	soft(Glow,x-142,y-61,130,122,a.victim,124);
	const int reach=108+a.reveal;
	for (int dir : {-1,1}) {
		const int anchor=x+dir*reach;
		soft(FeedWing,dir<0 ? anchor-80 : anchor,y-18,80,40,Gold,241,dir>0);
		stamp(Nova,anchor-12,y-15,Paper);
	}
	stamp(Niche,x-119,y-42,White);
	toastFace(a,x-82);
	label(ui.caption,x-30,y-14,155,a.headline,a.row.headshot ? Gold : Paper);
	label(ui.name,x-30,y+13,155,a.row.victim,a.victim);
}
}
const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Vesper,
		{RGB(255,248,226),RGB(194,192,215),RGB(18,15,43),
			RGB(109,244,229),RGB(255,208,127),RGB(255,99,119)},
		.4f,1460,900,false,Art,squad,nullptr,gauge,weapon,mission,nullptr,threat,kills,director,
		24,telemetry,clock,feedTop,feed,margin,announce};
	return suite;
}
}
