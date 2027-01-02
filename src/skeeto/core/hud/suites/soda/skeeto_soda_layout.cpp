#include "hud/suites/soda/skeeto_soda_suite.h"
#include "hud/suites/common/skeeto_suite_widgets.h"

namespace hud_suite::soda_suite {
namespace {
constexpr COLORREF candy=RGB(255,115,188),white=RGB(255,255,255);
struct Layout { int left,right,roster; };
Layout layout{};

void vital(const TeamHudSlot& me) {
	const int y=layout.left+17;
	const auto c=condition(me);
	const auto state=status(me);
	soft(Shade,0,layout.left,503,180,Ink,178);
	soft(Dots,0,layout.left,400,176,candy,120);
	const int bob=int(3*sinf(ui.now%1800*6.283185f/1800));
	stamp(Kitten,13,y+bob,white);
	if (ui.now%3640<126 || me.incap) stamp(Blink,51,y+bob+63,white);
	stamp(Spark,11,y+18-bob,Gold);
	stamp(Spark,133,y+105+2*bob,c);
	const int hp=health(me),h=hp<1000 ? 70 : hp<10000 ? 55 : 42;
	number(177,y+49,h,hp,Ink);
	const int x=185+number(174,y+44,h,hp,c==Mint ? Paper : c);
	survivorLabel(me,ui.name,x,y+28,448-x,me.name,Paper);
	if (state) label(ui.caption,x,y+57,448-x,state,c);
	else if (me.tempHp>0) stamp(Pill,x,y+43,Gold);
	const auto [solid,total,peak,fade]=healthSpan(me,kTeamHudCardMax,260);
	const int row=y+89;
	stamp(HeartRow,170,row+3,Ink);
	stamp(HeartRow,170,row,Muted,133);
	if (fade) stamp(HeartRow,170,row,Coral,fade,total,peak);
	stamp(HeartRow,170,row,c,255,0,solid);
	stamp(HeartRow,170,row,Gold,255,solid,total);
	if (me.revive>=0 && me.revive<=1) box(170,row+25,int(me.revive*260),3,Gold);
	widgets::velocity(430,y+134,Paper);
}

void squad(const TeamHudSlot* const* rows,int n) {
	const auto drop=widgets::corners(445,535);
	layout={drop.left,drop.right,n>4 ? 222 : n ? 122 : 0};
	const bool mission=HudSuiteMissionOn(),kills=HudSuitePartEnabled(HudPartKills);
	if (mission || kills) {
		const int height=mission && kills ? 196 : 113;
		soft(Panel,ui.w/2-306,0,612,height,Ink,181);
	}
	// The readouts sit immediately above the keycaps. Extend their shared
	// underlay upward as rows are enabled, or leave only the readouts in deathcam.
	const int lines=widgets::telemetryLines();
	if (ui.self) {
		vital(*ui.self);
		const int height=lines ? ui.suite->telemetryInset+59+(lines-1)*21 : 250;
		soft(Shade,ui.w-495,ui.h-height,495,height,Ink,178,true,true);
	} else if (lines) {
		const int y=ui.h-ui.suite->telemetryInset;
		soft(Panel,ui.w-455,y-31-(lines-1)*21,455,62+(lines-1)*21,Ink,172);
	}
	const int cols=n>4 ? (n+1)/2 : n;
	const int pitch=(std::min)(277,(ui.w-431)/4);
	for (int i=0;i<n;++i) {
		const auto& s=*rows[i];
		const int x=26+i%cols*pitch,y=ui.h-layout.roster+(i/cols)*100;
		const auto c=condition(s);
		const auto state=status(s);
		const int h=health(s);
		stamp(Ribbon,x+4,y,white);
		stamp(Keycap,x,y+8,c);
		stamp(Keycap,x,y+5,Paper);
		widgets::face(s,i,x+9,y+14,50);
		const int tail=x+221;
		const int used=s.dead ? 0 : 8+number(tail,y+23,h>999 ? 16 : 22,h,c,true);
		survivorLabel(s,ui.caption,x+78,y+22,148-used,s.name,s.dead ? Muted : Paper);
		healthRail(s,i,x+74,y+38);
		if (state) {
			stamp(Gum,x-4,y+57,Ink);
			widgets::centerText(ui.micro,x+34,y+71,72,state,s.dead?Paper:c);
		}
		if (s.dead) continue;
		widgets::supplies(s,x+75,y+53,19);
		if (HudSuitePartEnabled(HudPartDirector)) intensity(s,x+151,y+62);
	}
}

void gauge(const Gauge& g) {
	const auto r=g.fill;
	const int x=g.cx-r.w/2,y=g.cy+ui.px(40);
	const int w=g.clip ? (std::min)(r.w,(std::max)(ui.px(7),int(g.fraction*r.w+.5f))) : 0;
	const auto c=gaugeColor(g.fraction,Mint);
	blit(g.base,x,y,r.w,r.h,Ink,203);
	blit(r,x,y,r.w,r.h,g.clip ? Paper : Coral,g.ghost);
	if (w) blit({r.x,r.y,w,r.h},x,y,w,r.h,c,255);
	blit(g.detail,x,y,r.w,r.h,Paper,220);
	const float k=g.fraction-.5f;
	gaugePointer(g,x+w,y+ui.px(int(25-32*k*k)),g.clip?candy:Coral);
}

void weapon(const Loadout& l) {
	const int right=ui.w-27,y=ui.h-96;
	soft(Dots,ui.w-350,y-83,350,179,candy,110,true,true);
	const bool loaded=l.capacity>0 && l.clip>=0;
	if (l.slot>=0) {
		const int cy=y-67;
		int edge=right-8;
		if (loaded) {
			const auto c=widgets::rounds(l);
			if (l.slot==0) {
				stamp(Gum,right-76,cy+1,candy);
				centeredNumber(right-38,cy+15,l.reserve>9999 ? 13 : 20,l.reserve,Ink);
				edge-=79;
			}
			const int h=l.clip>999 ? 42 : l.clip>99 ? 55 : 70;
			number(edge+3,cy+5,h,l.clip,Ink,true,true);
			edge-=number(edge,cy,h,l.clip,c,true,true)+13;
			stamp(Spark,edge-15,cy-45,Gold);
		}
		widgets::activeWeapon(l,edge-144,cy-40,142,46);
		label(ui.micro,edge-202,cy+22,199,TeamHudWepLabel(l.kinds[l.slot]),Paper,true);
	}
	for (int i=0;i<5;++i) {
		const bool selected=l.slot==i;
		const int x=right-372+76*i,top=y-(selected?16:0);
		stamp(Keycap,x,top+4,selected?candy:Ink,215);
		stamp(Keycap,x,top,selected?Gold:Paper,selected?255:145);
		soft(Keycap,x+3,top+3,62,58,Ink,selected?211:186);
		if (l.kinds[i]) icon(x+6,top+12,56,41,l.kinds[i],l.gear.melee);
		else box(x+27,top+33,14,3,Muted,150);
		soft(Bubble,x-4,top-6,24,23,selected?Gold:Paper,252);
		centeredNumber(x+8,top+6,13,i+1,Ink);
		if (selected) stamp(Spark,x+48,top-9,Paper);
	}
}

void mission(const char* time) {
	const int cx=ui.w/2;
	const int w=std::clamp(feedWidth(ui.title,level.name,350),155,350);
	const int x=cx-w/2+(level.chapter>0 ? 44 : 0);
	if (level.chapter>0) {
		stamp(Bubble,x-103,19,candy);
		centeredNumber(x-74,43,20,level.chapter,Ink,true);
		centeredNumber(x-36,43,16,level.total,Ink,true);
		stamp(Slash,x-62,20,Ink);
	}
	missionTitle(x,41,w);
	stamp(Clock,cx-62,72,Gold);
	digits(cx-32,81,20,time,Paper);
}

int counterY() { return layout.left+(ui.self?200:48); }
void threat(int i,int mark,int,int value) {
	const int x=31+121*i,y=counterY();
	const auto c=threatColor(mark,value);
	stamp(Bubble,x,y-20,Ink,192);
	stamp(Bubble,x,y-24,value?c:Muted,value?245:156);
	stamp(mark,x+8,y-kCommonSizes[mark].h/2,Ink);
	centeredNumber(x+66,y,value>99?16:22,value,Ink,true);
}
void director(bool known,int phase) {
	const int cy=counterY()+(HudSuiteSiCountOn()?52:0);
	soft(Lozenge,21,cy-22,338,48,white,220);
	stamp(DirectorText,37,cy-6,candy);
	widgets::phaseName(130,cy,known,phase);
	if (ui.self) intensity(*ui.self,264,cy);
}
void kills() {
	const wchar_t* labels[5]; killCaptions(labels);
	const int y=HudSuiteMissionOn()?133:48;
	for (int i=0;i<5;++i) {
		const int x=ui.w/2+(i-2)*93,count=ElimCountAt(i);
		stamp(Gum,x-38,y-18,Ink,211);
		centeredNumber(x,y-4,count>9999?13:20,count,i<3?Mint:Gold);
		widgets::centerText(ui.micro,x,y+23,92,labels[i],Paper);
	}
}
void telemetry(const wchar_t* text,COLORREF color,int& line) {
	label(ui.micro,ui.w-416,line,383,text,color,true);
	line-=21;
}
void clock(const char* text,int line) {
	digits(ui.w-33,line,16,text,Mint,true);
}
int feedTop() { return layout.right+49; }
void feed(const KillFeedEntry& row,int i,int& top,COLORREF victim,float motion) {
	const int cy=top+54*i+int(7*motion);
	const int right=ui.w-33+int(9*motion);
	const int end=right-52;
	const int vw=feedWidth(ui.caption,row.victim,134);
	const int gun=end-vw-42;
	const int aw=feedWidth(ui.caption,row.attacker,144);
	const int x=gun-42-aw;
	soft(Lozenge,x-18,cy-22,right-x+13,48,white,255);
	label(ui.caption,x,cy,aw,row.attacker,row.local?Gold:Paper);
	feedWeapon(row,gun,cy,64);
	label(ui.caption,end-vw,cy,vw,row.victim,victim);
	if (row.headshot) {
		soft(Bubble,right-44,cy-21,42,42,candy,255);
		stamp(Feed,right-39,cy-15-int(8*motion),Ink);
	} else stamp(Spark,right-33,cy-12,victim);
}
int margin() { return layout.roster ? layout.roster+84 : 108; }
void announce(const Announcement& a) {
	const int x=a.cx,y=a.y;
	soft(Panel,x-242,y-86,484,172,Ink,213);
	stamp(Burst,x-147,y-54,white);
	toastFace(a,x-74);
	soft(Bubble,x-29,y-33,179,69,Ink,212);
	label(ui.name,x-11,y+13,149,a.row.victim,a.victim);
	label(ui.caption,x-11,y-13,149,a.headline,a.row.headshot?Gold:Paper);
	stamp(FeedWing,x+98+a.reveal,y-21,candy);
	stamp(Spark,x-133-a.reveal,y-42+a.lift,Paper);
	stamp(Spark,x+92+a.reveal,y+25-a.lift,Gold);
}
}
const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Soda,
		{RGB(255,252,235),RGB(210,199,240),RGB(37,23,67),
			RGB(91,255,224),RGB(255,236,87),RGB(255,89,118)},
		.4f,1460,900,false,Art,squad,nullptr,gauge,weapon,
		mission,nullptr,threat,kills,director,
		252,telemetry,clock,feedTop,feed,margin,announce};
	return suite;
}
}
