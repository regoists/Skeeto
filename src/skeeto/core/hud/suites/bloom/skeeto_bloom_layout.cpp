#include "hud/suites/bloom/skeeto_bloom_suite.h"
#include "hud/suites/common/skeeto_suite_widgets.h"

namespace hud_suite::bloom_suite {
namespace {
constexpr auto White=RGB(255,255,255), Rose=RGB(255,163,201), Sky=RGB(188,217,255);
widgets::SideDock dock{};
int gearTop;
bool feedLeft;

// A few individually timed petals drift across the corners of the bough.
// Reflection changes their facing without resampling the small illustration.
void drift(int x,int y,int direction,int index) {
	const int cycle=2830+441*index;
	const float f=((ui.now+index*1093u)%cycle)/float(cycle);
	const float sway=sinf(6.283185f*f);
	const int dx=int(73*f+19*sway);
	widgets::oriented(Petal,x+dx*direction,y+int(f*82),White,int(903*f*(1-f)),direction<0,index%2==0);
}

void vitals(const TeamHudSlot& s) {
	const int cx=ui.w/2,cy=ui.h-83;
	const auto c=condition(s);
	const int hp=health(s);
	soft(Panel,cx-492,cy-82,984,164,Ink,221);
	for (int side : {-1,1}) {
		const int x=side<0 ? cx-462 : cx+206;
		widgets::oriented(Bough,x,cy-62,White,255,side>0);
		drift(cx+side*344,cy-59,-side,side<0 ? 1 : 2);
		drift(cx+side*425,cy-83,-side,side<0 ? 3 : 4);
	}
	const float breath=cosf((ui.now%3600)*.00174533f);
	soft(Glow,cx-105,cy-68,210,140,c==Coral ? Coral : Rose,137+int(45*breath));
	stamp(Blossom,cx-49,cy-49+int(3*breath),White);
	const auto state=status(s);
	survivorLabel(s,ui.caption,cx-242,cy-44,174,state ? state : s.name,state ? c : Paper,true);
	number(cx-67,cy,hp>999 ? 35 : 55,hp,c==Coral ? c : Paper,true);
	healthRail(s,kTeamHudCardMax,cx-247,cy+36);
	if (ui.self==&g_teamHudLocal) widgets::velocity(cx+47,cy+58,Paper);
}

int extras() {
	return (HudSuiteSiCountOn() ? 56 : 0)+(HudSuitePartEnabled(HudPartDirector) ? 39 : 0)
		+(HudSuitePartEnabled(HudPartKills) ? 74 : 0);
}

void companion(const TeamHudSlot& s,int i,int x,int y,bool compact) {
	const int left=x+(compact ? 52 : 75);
	const auto c=condition(s);
	const auto state=status(s);
	const int hp=health(s);
	const int h=compact ? 48 : 78;
	soft(Panel,x-24,y,371,h,Ink,194);
	const int face=compact ? 40 : 60;
	widgets::face(s,i,x,y+(h-face)/2,face);
	stamp(Bud,x-10,y+(h+face)/2-18,White);
	if (!compact) stamp(Silk,left+103,y+13,White,s.dead ? 119 : 214);
	const int line=y+(compact ? 15 : 19);
	const int end=left+(compact ? 154 : 193);
	const int used=s.dead ? 0 : 6+number(end,line,hp>999 || compact ? 16 : 20,hp,c,true);
	survivorLabel(s,ui.caption,left,line,end-left-used,s.name,Paper);
	healthRail(s,i,left,line+(compact ? 12 : 14));
	const int right=compact ? end+13 : left;
	const int cy=compact ? y+24 : y+60;
	if(state) label(ui.micro,right,cy,compact ? 94 : 115,state,c);
	if(s.dead) return;
	if(!state || !compact) {
		widgets::supplies(s,right+(state ? 119 : 0),cy-10,20);
		if(!state && !compact && HudSuitePartEnabled(HudPartDirector)) intensity(s,right+119,cy);
	}
}

void squad(const TeamHudSlot* const* rows,int n) {
	const int header=extras();
	const int bottom=ui.h-129;
	const auto map=widgets::corners(413,302,298);
	dock=widgets::dock(map,426,header ? header+44 : 0,bottom-50*n);
	if (header) {
		if(dock.y) soft(Panel,0,dock.y,460,header+64,Ink,204);
		else soft(Shade,dock.x ? ui.w-459 : 0,0,459,header+93,Ink,218,dock.x!=0);
	}
	// An unusually low right-side map may leave space for the feed or
	// for equipment, but not for both. Move the feed above the roster.
	feedLeft=HudSuitePartEnabled(HudPartFeed) && map.right>ui.h-510;
	if(feedLeft) {
		dock.feed=dock.roster;
		dock.roster+=219;
	}
	gearTop=feedLeft ? map.right : dock.feed+(HudSuitePartEnabled(HudPartFeed) ? 218 : 0);
	if(ui.self) vitals(*ui.self);
	if(!n) return;
	const int space=bottom-dock.roster;
	const int left=(std::min)(n,space/50);
	const int pitch=left ? (std::min)(89,space/left) : 0;
	const int y=std::clamp(ui.h*3/5-pitch*left/2,dock.roster,bottom-pitch*left);
	for (int i=0;i<left;++i) companion(*rows[i],i,25,y+pitch*i,pitch<81);
	for (int i=left;i<n;++i)
		companion(*rows[i],i,ui.w-471,gearTop+(i-left)*50,true);
}

void gauge(const Gauge& g) {
	const auto c=gaugeColor(g.fraction,Rose);
	const auto track=verticalGauge(g,gaugeOffset,Sky,c);
	gaugePointer(g,track.markerX+ui.px(6),track.y+track.skip,Paper);
}

void weapon(const Loadout& l) {
	const int cx=ui.w/2,cy=ui.h-83;
	const auto color=widgets::rounds(l);
	if(l.clip>=0 && l.capacity>0) {
		widgets::activeWeapon(l,cx+64,cy-57,101,30);
		const int w=number(cx+68,cy,l.clip>999 ? 35 : l.clip>99 ? 42 : 55,l.clip,color,false,true);
		if(l.slot==0) {
			const int x=cx+76+w;
			stamp(Petal,x,cy+2,White);
			number(x+22,cy+10,l.reserve>999 ? 16 : 20,l.reserve,Sky);
		}
		stamp(Track,cx+56,cy+36,Paper);
		const int fill=std::clamp(int(191.f*l.clip/l.capacity),0,191);
		stamp(Life,cx+56,cy+36,color==Paper ? Rose : color,255,0,fill);
	} else if(l.slot>=0) {
		widgets::activeWeapon(l,cx+74,cy-42,144,65);
		widgets::centerText(ui.caption,cx+144,cy+39,160,TeamHudWepLabel(l.kinds[l.slot]),Rose);
	}
	// When a large map and four feed rows occupy the right edge, hang
	// the rings in two staggered columns instead of shrinking the icons.
	const int bottom=ui.h-104;
	const bool paired=bottom-gearTop<4*89;
	const int bow[]={0,13,19,13,0};
	for (int i=0;i<5;++i) {
		const bool selected=i==l.slot;
		const int dx=paired ? (i%2)*102 : bow[i];
		const int x=ui.w-110-dx-(selected ? 12 : 0);
		const int y=bottom-(4-i)*(paired ? 46 : 89);
		if(selected) {
			soft(Glow,x-36,y-14,147,114,Rose,188+int(36*sinf((ui.now%2450)*.0025646f)));
			if(!paired) stamp(Spray,x-76,y+35,White);
		}
		stamp(Wreath,x,y,White,selected ? 255 : l.kinds[i] ? 198 : 114);
		stamp(Pip,x-3,y,selected ? Rose : Ink,selected ? 255 : 232);
		centeredNumber(x+10,y+13,16,i+1,selected ? Ink : Paper);
		icon(x+14,y+22,58,40,l.kinds[i],l.gear.melee);
	}
}

void mission(const char* time) {
	const int cx=ui.w/2;
	soft(Panel,cx-387,0,774,139,Ink,212);
	const int w=std::clamp(feedWidth(ui.title,level.name,375),99,375);
	missionTitle(cx-w/2,44,w);
	const int gap=(std::max)(133,w/2+12);
	const float sway=sinf((ui.now%5500)*.0011424f);
	stamp(Moonrise,cx-gap-155,1,White);
	stamp(Lantern,cx+gap+18,0,White);
	stamp(Spray,cx+gap+9,56,White);
	stamp(Bud,cx+gap+107,31,White);
	widgets::oriented(Petal,cx+gap+92+int(8*sway),17+int(5*sway),White,186,true);
	const int x=cx+(level.chapter>0 ? -110 : -62);
	if(level.chapter>0) {
		number(x+34,90,20,level.chapter,Rose,true,true);
		stamp(Petal,x+42,83,White);
		number(x+66,90,16,level.total,Sky,false,true);
	}
	const int timer=x+(level.chapter>0 ? 114 : 0);
	stamp(Clock,timer,80,Rose);
	digits(timer+26,90,16,time,Paper);
	stamp(Cloud,cx-258,76,Sky,44);
	widgets::oriented(Cloud,cx+114,75,Sky,57,true);
}

void threat(int index,int mark,int,int value) {
	const int x=dock.x+26+index*110,y=dock.y+50;
	const auto c=threatColor(mark,value);
	stamp(mark,x,y-kCommonSizes[mark].h/2,value ? Rose : Muted);
	number(x+43,y,22,value,c,false,true);
	if(index<2) stamp(Petal,x+85,y-9,White);
}
void director(bool known,int phase) {
	const int y=dock.y+41+(HudSuiteSiCountOn() ? 56 : 0);
	stamp(DirectorText,dock.x+31,y-6,Rose);
	widgets::phaseName(dock.x+126,y,known,phase);
	if (ui.self) intensity(*ui.self,dock.x+256,y);
}

void kills() {
	const int y=dock.y+extras()-34;
	const wchar_t* captions[5];
	killCaptions(captions);
	for(int i=0;i<5;++i) {
		const int count=ElimCountAt(i);
		const int x=dock.x+43+70*i+(i==4 ? 33 : 0);
		centeredNumber(x,y+8,count>999 ? 13 : 20,count,count ? Paper : Muted,true);
		widgets::centerText(ui.micro,x,y+35,i==4 ? 128 : 68,captions[i],i<2 ? Sky : Rose);
	}
}
void telemetry(const wchar_t* text,COLORREF c,int& line) {
	widgets::cornerShade(line,26,386);
	label(ui.micro,28,line,(std::min)(325,ui.w/2-460),text,c);
	line-=26;
}
void clock(const char* time,int line) {
	widgets::cornerShade(line,26,386);
	stamp(Bud,23,line-13,White);
	digits(60,line,16,time,Paper);
}

int feedTop() { return dock.feed+39; }
void feed(const KillFeedEntry& row,int i,int& top,COLORREF victim,float motion) {
	const int y=top+48*i+int(9*motion);
	const int aw=feedWidth(ui.caption,row.attacker,126),vw=feedWidth(ui.caption,row.victim,132);
	const int x=feedLeft ? 190+vw+aw : ui.w-23,gun=x-85-vw,start=gun-41-aw;
	soft(Panel,start-60,y-24,x-start+78,48,Ink,216);
	stamp(Bud,start-35,y-13,White,row.local ? 255 : 164);
	label(ui.caption,start,y,aw,row.attacker,row.local ? Rose : Paper,true);
	feedWeapon(row,gun,y,71);
	label(ui.caption,gun+40,y,vw,row.victim,victim);
	if(row.headshot) stamp(Feed,x-36,y-15,Rose);
	else stamp(Petal,x-32,y-7,White);
}

int margin() { return ui.self ? 228 : 96; }
void announcement(const Announcement& a) {
	const int x=a.cx,y=a.y;
	soft(Panel,x-225,y-55,450,110,Ink,216);
	stamp(Wreath,x-163,y-43,White);
	toastFace(a,x-120);
	label(ui.caption,x-62,y-14,196,a.headline,a.row.headshot ? Rose : Sky);
	label(ui.name,x-62,y+14,197,a.row.victim,a.victim);
	stamp(Spray,x+48,y+18,White);
	const int arc=148+a.reveal;
	stamp(FeedWing,x-arc-45,y-31,Rose,213);
	widgets::oriented(FeedWing,x+arc-23,y-47,Paper,222,true);
	for(int i : {-1,1}) {
		const float t=a.row.age/1250.f;
		const int offset=144+int(88*t);
		const int dy=int(122*t*t-48*t);
		widgets::oriented(Petal,x+i*offset,y-26+dy,White,int(245*(1-t)),i<0);
	}
}
}

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Bloom,
		{RGB(255,247,237),RGB(204,190,225),RGB(29,11,38),RGB(153,250,222),RGB(255,209,114),RGB(255,95,119)},
		.4f,1460,900,false,Art,
		squad,nullptr,gauge,weapon,mission,nullptr,threat,kills,director,
		29,telemetry,clock,feedTop,feed,margin,announcement};
	return suite;
}
}
