#include "hud/suites/rush/skeeto_rush_suite.h"
#include "hud/suites/common/skeeto_suite_widgets.h"

namespace hud_suite::rush_suite {
namespace {
constexpr auto White=RGB(255,255,255), Blue=RGB(29,76,245), Lime=RGB(228,255,38);
widgets::SideDock dock{};
bool feedLeft;

void paintDial(const TeamHudSlot& s) {
	const int x=ui.w-268,y=ui.h-201;
	soft(Shade,ui.w-595,ui.h-272,595,272,Ink,194,true,true);
	stamp(Dial,x,y,White);
	const int hp=health(s);
	const auto color=condition(s);
	// Both ends of the live arc follow the polar dial, not a linear fill.
	const auto span=healthSpan(s,kTeamHudCardMax,1000);
	auto tick=[](int value) { return 120-int(cosf(value*.003141593f)*114); };
	const int a=tick(span.solid),b=tick(span.total);
	stamp(Tach,x+4,y+4,Paper,52);
	if(span.fade) stamp(Tach,x+4,y+4,Coral,span.fade,b,tick(span.peak));
	stamp(Tach,x+4,y+4,color,255,0,a);
	if(b>a) stamp(Tach,x+4,y+4,Paper,232,a,b);
	if(color==Coral) soft(Glow,x+24,y+29,200,119,Coral,65+int(39*cosf((ui.now%680)*.00924f)));
	centeredNumber(x+124,y+100,hp>999 ? 38 : hp>99 ? 55 : 70,hp,Paper);
	const auto state=status(s);
	if (state) widgets::centerText(ui.micro,x+124,y+53,114,state,color);
	else {
		box(x+115,y+47,18,6,color);
		box(x+121,y+41,6,18,color);
	}
	survivorLabel(s,ui.caption,x+44,y+157,153,s.name,Paper);
	if(s.revive>=0 && s.revive<=1) box(x+46,y+173,int(154*s.revive),4,color);
}

void racer(const TeamHudSlot& s,int i,int x,int y,bool compact) {
	const auto c=condition(s);
	const int h=compact ? 46 : 68;
	const auto st=status(s);
	// Keep the driver's number, portrait and transponder in one timing strip.
	const int w=compact ? 369 : 306;
	box(x+23,y,w-23,h,Ink,205);
	box(x+24,y,w-24,3,Blue);
	stamp(Checkers,x+w-105,y+2,Paper,34,0,104);
	stamp(RaceNo,x,y+(h-42)/2,c);
	centeredNumber(x+23,y+h/2,20,i+1,Ink);
	const int face=compact ? 36 : 56;
	widgets::face(s,i,x+48,y+6,face);
	const int left=x+56+face;
	const int hp=health(s);
	const int used=s.dead ? 0 : 6+number(left+176,y+14,hp>999 ? 13 : 16,hp,c,true);
	survivorLabel(s,compact ? ui.micro : ui.caption,left,y+14,176-used,s.name,Paper);
	healthRail(s,i,left,y+27);
	if (st) label(ui.micro,compact ? left+183 : left,compact ? y+22 : y+54,
		compact ? 88 : 101,st,c);
	if(s.dead) return;
	if(!compact) {
		widgets::supplies(s,left+(st ? 109 : 2),y+43,19);
		if (!st && HudSuitePartEnabled(HudPartDirector)) intensity(s,left+100,y+53);
	} else if(!st) widgets::supplies(s,left+187,y+13,21);
}

void squad(const TeamHudSlot* const* rows,int n) {
	const int header=(HudSuiteMissionOn() ? 116 : 0)+(HudSuiteSiCountOn() ? 47 : 0);
	const int floor=ui.h-(ui.self ? 111 : 22);
	const auto map=widgets::corners(470,270,0);
	dock=widgets::dock(map,455,header ? header+32 : 0,floor-n*50);
	// Four rows fit between the left header and eight compact cards,
	// even at minimum height. Keep the right dial unobstructed.
	constexpr int feedHeight=39+3*44+21+2;
	feedLeft=ui.self && HudSuitePartEnabled(HudPartFeed) && map.right>ui.h-201-feedHeight;
	if (feedLeft) {
		dock.feed=dock.roster;
		dock.roster+=feedHeight;
	}
	if (header) {
		if(!dock.y) soft(Shade,dock.x ? ui.w-488 : 0,0,488,header+81,Ink,216,dock.x!=0);
		else soft(Panel,0,dock.y,502,header+53,Ink,219);
	}
	if (ui.self) paintDial(*ui.self);
	if (!n) return;
	const int room=floor-dock.roster;
	// If a map covers most of the left edge, carry only the overflow
	// under the feed. A second column beside the first would cover the toast.
	const int left=(std::min)(n,room/50);
	const int pitch=left ? (std::min)(78,room/left) : 0;
	for (int i=0;i<left;++i)
		racer(*rows[i],i,25,floor-(left-i)*pitch,pitch<73);
	const int top=dock.feed+(HudSuitePartEnabled(HudPartFeed) ? 207 : 19);
	for (int i=left;i<n;++i)
		racer(*rows[i],i,ui.w-391,top+(i-left)*50,true);
}

void gauge(const Gauge& g) {
	const int x=g.cx-g.base.w/2,y=g.cy+ui.px(47);
	blit(g.base,x,y,g.base.w,g.base.h,Ink,222);
	blit(g.fill,x,y,g.fill.w,g.fill.h,g.clip ? Paper : Coral,g.ghost);
	const auto c=gaugeColor(g.fraction,Lime);
	blit(g.detail,x,y,g.detail.w,g.detail.h,g.clip ? Blue : Coral,216);
	const int w=g.clip ? (std::max)(ui.px(4),int(g.fraction*g.fill.w+.5f)) : 0;
	if(w) blit({g.fill.x,g.fill.y,w,g.fill.h},x,y,w,g.fill.h,c,255);
	const float u=2*g.fraction-1;
	gaugePointer(g,x+w,y+ui.px(36)-int(18*u*u*ui.scale),Paper);
}

void gear(const Loadout& l) {
	int x=22;
	for(int i=0;i<5;++i) {
		const bool live=i==l.slot;
		const int y=ui.h-(live ? 96 : 80),w=live ? 116 : 83;
		if(live) {
			const int pulse=72+int(25*cosf((ui.now%1600)*.003927f));
			soft(Glow,x-19,y-18,154,109,Lime,pulse);
		}
		stamp(live ? TrackKey : PitKey,x,y,White,l.kinds[i] ? 255 : 126);
		number(x+17,y+11,13,i+1,Ink);
		icon(x+16,y+13,w-32,live ? 47 : 34,l.kinds[i],l.gear.melee);
		x+=w-10;
	}
}

void weapon(const Loadout& l) {
	gear(l);
	const int right=ui.w-277,y=ui.h-110;
	const auto c=widgets::rounds(l);
	stamp(Checkers,right-176,y-45,Paper,53);
	if (l.clip>=0 && l.capacity>0) {
		const int h=l.clip>999 ? 38 : l.clip>99 ? 55 : 70;
		const int tw=number(right,y,h,l.clip,c,true,true);
		if(l.slot==0) {
			const int q=right-tw;
			stamp(Slash,q-26,y-17,Blue);
			number(q-33,y+7,l.reserve>999 ? 16 : 22,l.reserve,Paper,true);
		}
		const int w=std::clamp(int(l.clip*248.f/l.capacity),0,248);
		stamp(Track,right-251,y+44,Paper);
		stamp(Life,right-251,y+44,c==Paper ? Lime : c,255,0,w);
		widgets::activeWeapon(l,right-217,y-86,115,40);
	} else {
		widgets::activeWeapon(l,right-225,y-66,173,83);
		if(l.slot>=0) label(ui.caption,right-242,y+46,228,TeamHudWepLabel(l.kinds[l.slot]),Paper,true);
	}
	widgets::velocity(right-4,y-62,Lime);
}

void mission(const char* time) {
	const int x=dock.x+25,y=dock.y+26;
	stamp(Helmet,x,y-10,White);
	if(level.chapter>0) {
		number(x+84,y+6,22,level.chapter,Lime,false,true);
		stamp(Tick,x+122,y-5,White);
		number(x+138,y+6,16,level.total,Paper,false,true);
	}
	stamp(Clock,x+202,y-4,Lime);
	digits(x+229,y+7,20,time,Paper);
	missionTitle(x+4,y+77,409);
	box(x,y+106,368,3,Blue);
	box(x,y+106,89,3,Lime);
	const int chase=(ui.now%3600)*252/870;
	if(chase<250) box(x+95+chase,y+106,19,3,Paper,189);
}

void threat(int index,int mark,int,int value) {
	const int x=dock.x+26+114*index,y=dock.y+(HudSuiteMissionOn() ? 163 : 40);
	const auto c=threatColor(mark,value);
	stamp(mark,x,y-kCommonSizes[mark].h/2,value ? Lime : Muted);
	number(x+41,y,22,value,c,false,true);
	if(index<2) stamp(Tick,x+89,y-10,Blue);
}

void kills() {
	const wchar_t* captions[5];
	killCaptions(captions);
	const int cx=ui.w/2;
	soft(Panel,cx-343,0,686,HudSuitePartEnabled(HudPartDirector) ? 144 : 104,Ink,209);
	for(int i=0;i<5;++i) {
		const int x=cx+(i-2)*96+(i==4 ? 21 : 0),count=ElimCountAt(i);
		centeredNumber(x,33,count>999 ? 16 : 30,count,count ? Paper : Muted,true);
		widgets::centerText(ui.micro,x,65,i==4 ? 126 : 94,captions[i],i<2 ? Lime : Paper);
		if(i<4) stamp(Divider,x+39,26,Blue,232);
	}
}

void director(bool known,int phase) {
	const bool stats=HudSuitePartEnabled(HudPartKills);
	const int x=ui.w/2-148,y=stats ? 101 : 39;
	if(!stats) soft(Panel,x-52,y-32,400,64,Ink,214);
	stamp(DirectorText,x,y-6,Paper);
	widgets::phaseName(x+93,y,known,phase);
	if(ui.self) intensity(*ui.self,x+220,y);
}
void telemetry(const wchar_t* text,COLORREF c,int& line) {
	widgets::centerText(ui.micro,ui.w/2,line,377,text,c);
	line-=26;
}
void clock(const char* time,int line) {
	const int x=ui.w/2;
	stamp(Clock,x-65,line-9,Lime);
	digits(x-37,line,16,time,Paper);
}

int feedTop() { return dock.feed+39; }
void feed(const KillFeedEntry& row,int index,int& top,COLORREF victim,float motion) {
	const int y=top+index*44;
	const int aw=feedWidth(ui.caption,row.attacker,137),vw=feedWidth(ui.caption,row.victim,123);
	const int right=feedLeft ? 198+aw+vw-int(14*motion) : ui.w-20+int(14*motion);
	const int gun=right-50-vw-37,left=gun-39-aw;
	box(left-11,y-18,right-left-23,36,Ink,205);
	box(left-11,y-18,right-left-26,3,row.local ? Lime : Blue,242);
	stamp(Checkers,left-51,y-21,Paper,158,0,39);
	stamp(RaceNo,right-46,y-21,row.headshot ? Lime : victim);
	if(row.headshot) stamp(Feed,right-41,y-15,Ink);
	else number(right-32,y,16,index+1,Ink);
	label(ui.caption,left,y,aw,row.attacker,row.local ? Lime : Paper,true);
	feedWeapon(row,gun,y,65);
	label(ui.caption,gun+36,y,vw,row.victim,victim);
}

int margin() { return 79+widgets::telemetryLines()*26; }
void announcement(const Announcement& a) {
	const int x=a.cx-161,y=a.y;
	const int shift=int(48*a.entering*a.entering);
	const auto accent=a.row.headshot ? Lime : White;
	box(x+20,y-34,294,68,Ink,226);
	box(x+26,y-34,283,24,Blue);
	stamp(Checkers,x-65+shift,y-20,White,161,0,58);
	stamp(RaceNo,x-22+shift,y-21,accent);
	if (a.row.headshot) stamp(Feed,x-16+shift,y-15,Ink);
	else stamp(ChevronPair,x-22+shift,y-17,Ink);
	stamp(FeedWing,x+293-shift,y-20,Blue,240);
	stamp(ChevronPair,x+271+a.reveal,y-17,accent);
	toastFace(a,x+49);
	label(ui.micro,x+85,y-22,191,a.headline,Lime);
	label(ui.name,x+85,y+11,198,a.row.victim,a.victim);
	box(x+85,y+31,5*a.reveal,4,accent);
}
}

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Rush,
		{White,RGB(170,199,235),RGB(4,10,29),Lime,RGB(255,180,45),RGB(255,74,53)},
		.4f,1460,900,true,Art,
		squad,nullptr,gauge,weapon,mission,nullptr,threat,kills,director,
		30,telemetry,clock,feedTop,feed,margin,announcement};
	return suite;
}
}
