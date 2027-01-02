#include "hud/suites/relay/skeeto_relay_suite.h"
#include "hud/suites/common/skeeto_suite_widgets.h"

namespace hud_suite::relay_suite {
namespace {
widgets::Corners mapDrop{};
constexpr COLORREF White=RGB(255,255,255);

void contact(int x,int y,int w,int h,COLORREF c) {
	box(x,y,w,h,Ink,188);
	soft(Grid,x,y,w,h,c,79);
	box(x,y,3,h,c);
	box(x+w-10,y,10,2,c,218);
	box(x+w-10,y+h-2,10,2,c,218);
}

void vitals(const TeamHudSlot& s) {
	const int x=ui.w/2-434,y=ui.h-136;
	const auto c=condition(s);
	const int hp=health(s);
	// The two scopes and the five switches form one instrument.
	soft(Panel,ui.w/2-522,y-38,1044,174,Ink,193);
	stamp(Scope,x,y,White);
	soft(Glow,x-12,y+5,161,100,c,c==Coral ? 97+int(32*cosf((ui.now%900)*.0069813f)) : 52);
	const int h=hp>9999 ? 30 : hp>999 ? 35 : 55;
	number(x+15,y+53,h,hp,c);
	const auto state=status(s);
	survivorLabel(s,ui.micro,x+20,y+16,184,state ? state : s.name,state ? c : Paper);
	// A trailing phosphor trace follows the scan line. A new frame only
	// slides the texture crop, leaving the graph itself in the atlas.
	const int sweep=int(ui.now%1400)*84/1400;
	const int left=x+133,top=y+27;
	stamp(ECG,left,top,c,84);
	stamp(ECG,left,top,c,235,(std::max)(0,sweep-35),sweep);
	if (sweep<35) stamp(ECG,left,top,c,179,sweep+49);
	box(left+sweep,top,1,39,c,160);
	widgets::velocity(x+211,y+75,Muted);
	healthRail(s,kTeamHudCardMax,x+16,y+86);
}

// All enabled header rows share the same silhouette. Keep its edges
// independent of the map name, including when the title wraps.
void header() {
	const bool mission=HudSuiteMissionOn();
	const bool threats=HudSuiteSiCountOn();
	const bool director=HudSuitePartEnabled(HudPartDirector);
	if (!mission && !threats && !director) return;
	const bool twoRows=mission && (threats || director);
	const int cx=ui.w/2,half=mission || (threats && director) ? 402 : 216;
	soft(Panel,cx-half,0,2*half,twoRows ? 152 : 98,Ink,183);
	if (twoRows) {
		const int left=cx-300;
		box(left,72,600,1,Mint,124);
		box(left,71,11,3,Mint);
		box(left+589,71,11,3,Mint);
	}
}

void squad(const TeamHudSlot* const* rows,int n) {
	header();
	mapDrop=widgets::corners(426,300);
	if (ui.self) vitals(*ui.self);
	if (!n) return;
	// Keep a tall roster on its own side even when it shares the corner with the map.
	const int top=(std::min)(mapDrop.left+22,ui.h-120-n*48);
	const int pitch=(std::min)(86,(ui.h-120-top)/n);
	const int x=24;
	for (int i=0;i<n;++i) {
		const auto& s=*rows[i];
		const auto c=condition(s);
		const int y=top+pitch*i;
		if (pitch<74) {
			contact(x,y,386,44,c);
			widgets::face(s,i,x+8,y+4,36);
			const auto state=status(s);
			const int used=s.dead ? 0 : 7+number(x+274,y+14,16,health(s),c,true);
			survivorLabel(s,ui.micro,x+52,y+14,222-used-(state ? 79 : 0),s.name,Paper);
			if (state) label(ui.micro,x+195-used,y+14,76,state,c);
			healthRail(s,i,x+52,y+26);
			if (!s.dead) {
				widgets::supplies(s,x+294,y+2,20);
				if (HudSuitePartEnabled(HudPartDirector)) intensity(s,x+294,y+33);
			}
			continue;
		}
		contact(x,y,309,70,c);
		widgets::face(s,i,x+10,y+8,54);
		const int start=x+76;
		const int used=s.dead ? 0 : 8+number(start+222,y+16,health(s)>999 ? 16 : 20,health(s),c,true);
		survivorLabel(s,ui.caption,start,y+16,222-used,s.name,s.dead ? Muted : Paper);
		healthRail(s,i,start,y+29);
		const auto state=status(s);
		if (state) label(ui.micro,start,y+55,76,state,c);
		if (s.dead) continue;
		widgets::supplies(s,start+(state ? 77 : 0),y+46,19);
		if (HudSuitePartEnabled(HudPartDirector)) intensity(s,x+232,y+55);
	}
}

void gauge(const Gauge& g) {
	const int x=g.cx-g.base.w/2,y=g.cy+ui.px(47);
	blit(g.base,x,y,g.base.w,g.base.h,Ink,212);
	blit(g.fill,x,y,g.fill.w,g.fill.h,g.clip ? Paper : Coral,g.ghost);
	blit(g.detail,x,y,g.detail.w,g.detail.h,Muted,176);
	const int w=g.clip ? (std::max)(ui.px(5),int(g.fill.w*g.fraction+.5f)) : 0;
	const auto color=gaugeColor(g.fraction,Mint);
	if (w) blit({g.fill.x,g.fill.y,w,g.fill.h},x,y,w,g.fill.h,color,255);
	const float offset=g.fraction*2-1;
	gaugePointer(g,x+w,y+ui.px(27)-int(11*offset*offset*ui.scale),color);
}

void weapon(const Loadout& l) {
	const int cx=ui.w/2,y=ui.h-136,x=cx+210;
	const bool loaded=l.clip>=0 && l.capacity>0;
	const auto c=widgets::rounds(l);
	stamp(Scope,x,y,White);
	soft(Glow,x-25,y-3,182,122,c==Paper ? Gold : c,60);
	if (loaded) {
		const int h=l.clip>999 ? 35 : l.clip>99 ? 55 : 70;
		number(x+16,y+49,h,l.clip,c,false,true);
		if (l.slot==0) number(x+205,y+68,l.reserve>999 ? 16 : 20,l.reserve,Gold,true);
		widgets::activeWeapon(l,x+134,y+16,70,37);
		const int run=std::clamp(int(l.clip*192.f/l.capacity),0,192);
		stamp(Strip,x+16,y+90,Muted,77);
		stamp(Strip,x+16,y+90,c==Paper ? Gold : c,255,0,run);
	} else {
		widgets::activeWeapon(l,x+34,y+24,156,64);
	}

	// Five independent switches. The selected key projects above its socket.
	box(cx-201,y+5,402,102,Ink,101);
	soft(Grid,cx-199,y+5,398,102,Mint,82);
	if (l.slot>=0) {
		stamp(Bolt,cx-192,y+2,Gold);
		widgets::centerText(ui.caption,cx,y+20,310,TeamHudWepLabel(l.kinds[l.slot]),Paper);
	}
	for (int i=0;i<5;++i) {
		const bool live=i==l.slot;
		const int k=cx-193+i*78,ty=y+(live ? 31 : 42);
		const auto color=live ? Gold : l.kinds[i] ? Mint : Muted;
		if (live) soft(Glow,k-14,ty-6,102,75,Gold,133);
		stamp(Plug,k,ty,color,live ? 255 : 151);
		number(k+4,ty+10,13,i+1,color);
		if (l.kinds[i]) icon(k+10,ty+13,55,34,l.kinds[i],l.gear.melee);
		else box(k+29,ty+30,16,2,Muted,148);
	}
}

void mission(const char* time) {
	const int cx=ui.w/2;
	const int w=std::clamp(feedWidth(ui.title,level.name,332),146,332);
	const bool chapter=level.chapter>0;
	const int start=cx-(w+134+(chapter ? 104:0))/2;
	const int title=start+(chapter ? 104 : 0);
	if (chapter) {
		number(start+48,43,22,level.chapter,Gold,true,true);
		box(start+56,31,2,24,Mint);
		number(start+64,43,16,level.total,Muted,false,true);
	}
	missionTitle(title,43,w);
	const int right=title+w+18;
	stamp(Clock,right,34,Mint);
	digits(right+27,43,16,time,Paper);
}

int secondLine() { return HudSuiteMissionOn() ? 103 : 49; }
void threat(int index,int mark,int,int value) {
	const int x=ui.w/2-(HudSuitePartEnabled(HudPartDirector) ? 306 : 156)+106*index;
	const int y=secondLine();
	const auto c=threatColor(mark,value);
	stamp(mark,x,y-kCommonSizes[mark].h/2,value ? c : Muted);
	number(x+43,y,value>99 ? 16 : 22,value,c,false,true);
}

void director(bool known,int phase) {
	const int y=secondLine();
	const int x=ui.w/2+(HudSuiteSiCountOn() ? 15 : -145);
	stamp(DirectorText,x,y-6,Muted);
	widgets::phaseName(x+94,y,known,phase);
	if (ui.self) intensity(*ui.self,x+224,y);
}

void kills() {
	const wchar_t* captions[5];
	killCaptions(captions);
	const int x=ui.w-216,top=ui.h-193;
	soft(Shade,x-47,top-70,263,262,Ink,184,true,true);
	stamp(Target,x,top-1,Mint);
	stamp(KillsText,x+36,top+5,Paper);
	box(x+99,top+11,86,2,Mint,133);
	for (int i=0;i<5;++i) {
		const int cy=top+42+28*i,count=ElimCountAt(i);
		number(x,cy,13,i+1,Mint,false,true);
		label(ui.micro,x+30,cy,72,captions[i],Muted);
		number(x+186,cy,count>9999 ? 13 : 20,count,count ? Paper : Muted,true,true);
	}
}

void telemetry(const wchar_t* text,COLORREF c,int& line) {
	widgets::cornerShade(line,23,(std::min)(490,ui.w/2-440));
	const int limit=(std::min)(380,ui.w/2-484);
	box(25,line-6,4,12,Mint);
	label(ui.micro,38,line,limit,text,c);
	line-=23;
}
void clock(const char* time,int line) {
	widgets::cornerShade(line,23,(std::min)(490,ui.w/2-440));
	stamp(Clock,25,line-11,Gold);
	digits(54,line-2,16,time,Paper);
}

int feedTop() { return mapDrop.right+42; }
void feed(const KillFeedEntry& row,int i,int& top,COLORREF victim,float motion) {
	const int end=ui.w-26+int(17*motion),cy=top+i*46;
	const int aw=feedWidth(ui.caption,row.attacker,141),vw=feedWidth(ui.caption,row.victim,133);
	const int gun=end-47-vw-42,left=gun-43-aw;
	contact(left-32,cy-18,end-left+32,36,row.local ? Gold : Mint);
	number(left-24,cy,13,i+1,Muted);
	label(ui.caption,left,cy,aw,row.attacker,row.local ? Gold : Paper,true);
	feedWeapon(row,gun,cy,65);
	label(ui.caption,gun+42,cy,vw,row.victim,victim);
	if (row.headshot) stamp(Feed,end-38,cy-15,Gold);
	else stamp(Target,end-36,cy-12,victim);
}

int margin() { return ui.self ? 231 : 84; }
void announcement(const Announcement& a) {
	const int cx=a.cx,y=a.y;
	contact(cx-149,y-35,298,70,a.victim);
	toastFace(a,cx-109);
	label(ui.caption,cx-69,y-13,202,a.headline,a.row.headshot ? Gold : Muted);
	label(ui.name,cx-69,y+12,204,a.row.victim,a.victim);
	const int wing=140+a.reveal;
	soft(FeedWing,cx-wing-68,y-17,64,34,a.victim,236);
	soft(FeedWing,cx+wing+4,y-17,64,34,a.victim,236,true);
	if (a.entering>0) box(cx+145-int(288*a.entering),y-34,3,68,Paper,223);
	else box(cx-146,y+33,static_cast<int>((1250-a.row.age)*.27f),2,a.victim,213);
}
}

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Relay,
		{RGB(238,255,235),RGB(167,210,191),RGB(1,16,15),RGB(122,255,179),RGB(255,192,82),RGB(255,94,80)},
		.4f,1460,900,false,Art,
		squad,nullptr,gauge,weapon,mission,nullptr,threat,kills,director,
		32,telemetry,clock,feedTop,feed,margin,announcement};
	return suite;
}
}
