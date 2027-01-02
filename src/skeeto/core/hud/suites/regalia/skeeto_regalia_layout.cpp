#include "hud/suites/regalia/skeeto_regalia_suite.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/suites/common/skeeto_suite_widgets.h"

namespace hud_suite::regalia_suite {
namespace {
constexpr auto White=RGB(255,255,255), Brass=RGB(233,192,114), Jade=RGB(101,255,211);
widgets::SideDock dock{};
bool feedLeft;
int galleryRows;

void sparkle(int x,int y,float t) {
	const int a=int(232*4*t*(1-t));
	soft(Glow,x-30,y-30,60,60,Brass,a/2);
	stamp(Spark,x-20,y-20,White,a);
}

void vitals(const TeamHudSlot& s) {
	const int x=10,y=ui.h-168;
	const int hp=health(s);
	const auto c=condition(s);
	soft(Shade,0,y-64,540,232,Ink,222,false,true);
	// A travelling reflection follows the gold edge. Leave the dial clear.
	stamp(Fan,x,y,White);
	const float t=(ui.now%5900)/1490.f;
	if (t<1) {
		const float angle=(t-.5f)*2.42f;
		sparkle(x+122+int(sinf(angle)*111),y+135-int(cosf(angle)*111),t);
	}
	soft(Glow,x+31,y+43,182,94,c,c==Coral ? 81+int(30*cosf((ui.now%760)*.008267f)) : 55);
	centeredNumber(x+122,y+103,hp>9999 ? 30 : hp>999 ? 38 : hp>99 ? 42 : 55,hp,c==Coral ? c : Paper);
	const auto state=status(s);
	const int left=x+232;
	survivorLabel(s,ui.caption,left+14,y+71,184,s.name,Paper);
	healthRail(s,kTeamHudCardMax,left,y+87);
	box(left+1,y+113,195,1,Brass,170);
	stamp(Jewel,left-9,y+102,White);
	if (state) label(ui.micro,left+12,y+132,86,state,c);
	else stamp(Keystone,left+3,y+109,White,211);
	widgets::velocity(left+191,y+132,Brass);
}

void gallery(const TeamHudSlot& s,int i,int x,int y) {
	const auto c=condition(s);
	const auto state=status(s);
	stamp(Cartouche,x,y,White);
	widgets::face(s,i,x+15,y+18,50);
	box(x+15,y+68,50,2,c);
	const int left=x+74;
	survivorLabel(s,ui.caption,left,y+23,112,s.name,s.dead ? Muted : Paper);
	healthRail(s,i,left,y+38);
	const bool longState=state && (health(s)>99 || SurfTextWFont(ui.micro.handle,state)>ui.px(78));
	if (!s.dead) {
		if(longState) {
			box(x+14,y+45,52,24,Ink,222);
			centeredNumber(x+40,y+57,13,health(s),c);
		} else number(left,y+65,health(s)>999 ? 13 : 16,health(s),c);
		if(!state) widgets::supplies(s,x+124,y+55,17);
	}
	if (state) label(ui.micro,left+(longState ? 0 : 34),y+65,longState ? 112 : 78,state,c,true);
}

void squad(const TeamHudSlot* const* rows,int n) {
	const int stats=(HudSuitePartEnabled(HudPartKills) ? 204 : 0)+(HudSuitePartEnabled(HudPartDirector) ? 66 : 0);
	const int lines=widgets::telemetryLines();
	const int ceiling=lines ? ui.h-ui.suite->telemetryInset-(lines-1)*29-26 : ui.h-183;
	const auto map=widgets::corners(427,246,0);
	dock=widgets::dock(map,374,stats,ceiling);
	// Keep four rows clear of the magazine and active weapon.
	constexpr int feedHeight=39+3*47+23;
	feedLeft=ui.self && map.right>ui.h-201-feedHeight;
	if (feedLeft) dock.feed=dock.roster;
	if (ui.self) vitals(*ui.self);
	const int cols=std::clamp((ui.w-862)/208,2,4);
	galleryRows=(n+cols-1)/cols;
	for(int i=0;i<n;++i) {
		const int row=i/cols, count=(std::min)(cols,n-row*cols);
		const int x=ui.w/2-104*count+3+208*(i%cols);
		gallery(*rows[i],i,x,ui.h-104-89*(galleryRows-1-row));
	}
}

void gauge(const Gauge& g) {
	const auto c=gaugeColor(g.fraction,Jade);
	const auto placed=verticalGauge(g,46,Brass,c);
	gaugePointer(g,placed.markerX+ui.px(7),placed.y+placed.skip,Paper);
}

void weapon(const Loadout& l) {
	const int left=ui.w-427,bottom=ui.h-24;
	const auto c=widgets::rounds(l);
	soft(Shade,ui.w-525,ui.h-258,525,258,Ink,221,true,true);
	const int right=ui.w-27,cy=bottom-140;
	if (l.clip>=0) {
		const int clipW=number(right,cy,l.clip>999 ? 35 : l.clip>99 ? 42 : 55,l.clip,c,true,true);
		const int divider=right-clipW-15;
		stamp(Jewel,divider-10,cy-7,White);
		if(l.slot==0) number(divider-18,cy+8,22,l.reserve,Brass,true);
		const int iconRight=divider-(l.slot==0 ? 103 : 19);
		widgets::activeWeapon(l,iconRight-111,cy-20,111,46);
	} else if (l.slot>=0) {
		widgets::activeWeapon(l,right-144,cy-25,140,58);
		label(ui.caption,left+8,cy+5,233,TeamHudWepLabel(l.kinds[l.slot]),Paper,true);
	}
	for(int i=0;i<5;++i) {
		const bool active=i==l.slot;
		const int x=left+82*i,y=bottom-62-8*i-(active ? 8 : 0);
		stamp(active ? Selected : Socket,x,y,White,l.kinds[i] ? 255 : 137);
		if(active) {
			stamp(Jewel,x+29,y-11,White);
			const auto t=(ui.now%4600)/820.f;
			if(t<1) sparkle(x+12+int(54*t),y+54,t);
		}
		number(x+10,y+13,13,i+1,active ? Paper : Brass);
		icon(x+11,y+16,56,35,l.kinds[i],l.gear.melee);
	}
}

void mission(const char* time) {
	const int cx=ui.w/2;
	// A single shadow under the marquee and the optional threat row.
	soft(Panel,cx-374,0,748,HudSuiteSiCountOn() ? 164 : 122,Ink,201);
	const bool chapter=level.chapter>0;
	const int w=std::clamp(feedWidth(ui.title,level.name,336),126,336);
	const int start=cx-(w+(chapter ? 105 : 0)+134)/2;
	const int tx=start+(chapter ? 105 : 0),tick=tx+w+19;
	if(chapter) {
		number(start+41,43,22,level.chapter,Brass,true,true);
		stamp(Jewel,start+45,31,White);
		number(start+69,43,16,level.total,Muted,false,true);
	}
	missionTitle(tx,43,w);
	stamp(Clock,tick,34,Brass);
	digits(tick+26,43,16,time,Paper);
	for (int d : {-1,1}) {
		const int x=cx+(d<0 ? -254 : 58);
		box(x,83,196,1,Brass,209);
		box(x+(d<0 ? 45 : 0),87,151,1,Brass,128);
	}
	stamp(Keystone,cx-58,67,White);
}

int secondY() { return HudSuiteMissionOn() ? 127 : 40; }
void threatBackdrop() {
	if (!HudSuiteMissionOn()) soft(Panel,ui.w/2-222,secondY()-31,444,62,Ink,180);
}
void threat(int index,int mark,int,int value) {
	const int x=ui.w/2-152+110*index,cy=secondY();
	const auto color=threatColor(mark,value);
	stamp(mark,x,cy-kCommonSizes[mark].h/2,value ? Brass : Muted);
	number(x+42,cy,value>99 ? 16 : 22,value,color,false,true);
	if(index<2) stamp(Jewel,x+87,cy-11,White,175);
}

int tabTop() { return 30+dock.y; }
void kills() {
	const wchar_t* captions[5];
	killCaptions(captions);
	const int x=dock.x+29,y=tabTop();
	const bool lower=HudSuitePartEnabled(HudPartDirector);
	if (dock.y || dock.x) soft(Panel,dock.x,y-28,372,lower ? 302 : 252,Ink,218);
	else soft(Shade,0,0,450,lower ? 357 : 294,Ink,203);
	box(x+12,y+18,210,1,Brass,141);
	stamp(Keystone,x,y-13,White);
	stamp(KillsText,x+157,y-2,Brass);
	for (int i=0;i<5;++i) {
		const int cy=y+40+30*i,count=ElimCountAt(i);
		stamp(Jewel,x+12,cy-11,White,count ? 255 : 112);
		label(ui.micro,x+40,cy,135,captions[i],Paper);
		number(x+222,cy,count>9999 ? 13 : 16,count,count ? Jade : Muted,true,true);
	}
}
void director(bool known,int phase) {
	const int y=tabTop()+(HudSuitePartEnabled(HudPartKills) ? 204 : 0);
	if (HudSuitePartEnabled(HudPartKills)) box(dock.x+40,y-21,210,1,Brass,187);
	else soft(Panel,dock.x,y-29,372,58,Ink,215);
	stamp(DirectorText,dock.x+40,y-6,Brass);
	widgets::phaseName(dock.x+130,y,known,phase);
	if(ui.self) intensity(*ui.self,dock.x+254,y);
}

void telemetry(const wchar_t* text,COLORREF c,int& line) {
	const int left=32;
	if (line==ui.h-ui.suite->telemetryInset)
		soft(Panel,1,line-25-(widgets::telemetryLines()-1)*29,437,50+(widgets::telemetryLines()-1)*29,Ink,183);
	label(ui.micro,left,line,362,text,c);
	line-=29;
}
void clock(const char* time,int line) {
	if(line==ui.h-ui.suite->telemetryInset) soft(Panel,0,line-25,198,50,Ink,186);
	stamp(Clock,32,line-10,Brass);
	digits(62,line,16,time,Paper);
}

int feedTop() { return dock.feed+39; }
void feed(const KillFeedEntry& row,int i,int& top,COLORREF victim,float motion) {
	const int y=top+47*i;
	const int vw=feedWidth(ui.caption,row.victim,127),aw=feedWidth(ui.caption,row.attacker,127);
	const int right=feedLeft ? 202+aw+vw-int(17*motion) : ui.w-32+int(17*motion);
	const int gun=right-84-vw,left=gun-41-aw;
	soft(Panel,left-51,y-23,right-left+65,46,Ink,224);
	stamp(Jewel,left-30,y-11,White);
	label(ui.caption,left,y,aw,row.attacker,row.local ? Brass : Paper,true);
	feedWeapon(row,gun,y,66);
	label(ui.caption,gun+39,y,vw,row.victim,victim);
	if(row.headshot) stamp(Feed,right-38,y-15,Brass);
	else stamp(Jewel,right-29,y-11,White,153);
	box(left,y+19,right-left-23,1,Brass,119);
}

int margin() { return 95+89*galleryRows; }
void announcement(const Announcement& a) {
	const int cx=a.cx,y=a.y;
	soft(Panel,cx-233,y-57,466,114,Ink,233);
	const int spread=115+a.reveal;
	stamp(Wing,cx-spread-84,y-19,White);
	widgets::oriented(Wing,cx+spread,y-19,White,255,true);
	stamp(Keystone,cx-58,y-60,White);
	toastFace(a,cx-103);
	label(ui.caption,cx-62,y-15,a.row.headshot ? 141 : 189,a.headline,a.row.headshot ? Brass : Jade);
	label(ui.name,cx-62,y+14,195,a.row.victim,a.victim);
	if(a.row.headshot) stamp(Feed,cx+82,y-28,Brass);
	box(cx-115,y+35,230,1,Brass,207);
	if(a.row.age<460) sparkle(cx-115+int(a.row.age/2),y+35,a.row.age/460.f);
}
}

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Regalia,
		{RGB(255,246,217),RGB(180,211,196),RGB(2,17,23),Jade,RGB(255,201,102),RGB(255,110,83)},
		.4f,1460,900,false,Art,
		squad,nullptr,gauge,weapon,mission,threatBackdrop,threat,kills,director,
		220,telemetry,clock,feedTop,feed,margin,announcement};
	return suite;
}
}
