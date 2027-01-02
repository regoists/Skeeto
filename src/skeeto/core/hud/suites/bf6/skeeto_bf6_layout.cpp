#include "hud/suites/bf6/skeeto_bf6_suite.h"
#include "hud/suites/common/skeeto_suite_widgets.h"
#include "hud/suites/common/skeeto_tactical.h"
#include <charconv>

namespace hud_suite::bf6_suite {
namespace {
namespace kit = tactical;
using Face = kit::DigitFace;

// The original uses a 480-high canvas. The local row is always nearest
// the lower edge. Even eight peers plus the local row fit at full pitch.
void rosterRow(const TeamHudSlot& s,int index,float top) {
	const bool local=index==kTeamHudCardMax;
	constexpr float x=15, width=136;
	const bool down=s.incap || s.hanging;
	const int value=down ? (std::max)(s.hp,0) : health(s);
	const auto c=condition(s);
	const DWORD color=s.dead || s.hp<0 ? 0xff9eabb0 : c==Coral ? 0xffff8a7e
		: c==Gold ? 0xfff7c975 : local ? 0xffe7ffd9 : 0xffaeff89;
	// Track tenths of a layout unit so the two spans meet at high DPI.
	const auto span=healthSpan(s,index,int(width*10),kit::maxHealth(s),value);
	if (s.dead || s.hp<0) {
		kit::quad(x,top+9,width,7,0x469ca8ae,kit::HealthStrip);
	} else {
		if (span.solid) kit::quad(x,top+9,span.solid*.1f,7,color,kit::HealthStrip);
		if (span.total>span.solid)
			kit::quad(x+span.solid*.1f,top+9,(span.total-span.solid)*.1f,7,color,kit::TemporaryHealthStrip);
		if (span.fade) kit::quad(x+span.total*.1f,top+9,(span.peak-span.total)*.1f,7,
			(DWORD(span.fade)<<24)|0xff8a7e,kit::HealthStrip);
		if (s.revive>0 && s.revive<=1) kit::quad(x,top+15,width*s.revive,1,0xffedf8fc);
	}
	const float middle=top+5.25f;
	const float scale=kit::scale()/ui.scale;
	const int right=int((x+width)*scale);
	float nameWidth=width-44;
	kit::quad(x+40.5f,middle-4,.7f,8,0xb7b8cbb7);
	if (local) {
		healthCross(color);
		char digits[12];
		const auto end=std::to_chars(digits,digits+sizeof digits,value).ptr;
		kit::text({digits,size_t(end-digits)},10.5f,color,x+8,middle,Face::Ammo);
		widgets::velocity(right,int((top+21)*scale),Muted);
	} else if (!s.dead) {
		const int used=number(right,int(middle*scale),13,value,c,true);
		nameWidth-=(used+6)/scale;
		const int kinds[]={s.gear.nade,s.gear.kit,s.gear.pills};
		for (int i=0;i<3;++i) if (kinds[i])
			kit::item(kinds[i],nullptr,false,x+1+13*i,middle-4.4f,8.8f,8.8f);
	}
	const DWORD title=s.dead ? 0xffbec9ce : down || s.idleOwnerUid>0 ? 0xfff2cb95
		: local ? 0xffe7ffd9 : 0xffacfb87;
	kit::name(s,x+45,middle,nameWidth,10.2f,title);
}

struct WeaponRow {
	float iconX,iconHeight,clipFont,reserveFont,reserveRise;
};
constexpr WeaponRow primary{16,15,23,9,4.5f}, secondary{13,11.5f,11,8,0};

float readout(std::string_view text,float size,DWORD color,float right,float cy,Face face) {
	const float x=right-kit::textWidth(text,size,face);
	kit::text(text,size,0xb30a1116,x+.35f,cy+.55f,face);
	kit::text(text,size,color,x,cy,face);
	return x;
}

void ammo(const WeaponRow& row,int clip,int reserve,float right,float cy,float minLeft) {
	char mag[12],stock[12]={'/'};
	const auto end=std::to_chars(mag,mag+sizeof mag,clip).ptr;
	const std::string_view count(mag,size_t(end-mag));
	constexpr float gap=2.6f;
	float width=kit::textWidth(count,row.clipFont,Face::Ammo);
	std::string_view extra;
	if (reserve>=0) {
		const auto last=std::to_chars(stock+1,stock+sizeof stock,reserve).ptr;
		extra={stock,size_t(last-stock)};
		width+=kit::textWidth(extra,row.reserveFont)+gap;
	}
	const float fit=(std::min)(1.f,(right-minLeft)/width);
	if (!extra.empty())
		right=readout(extra,row.reserveFont*fit,0xff9bafb9,right,cy-row.reserveRise,Face::Label)-gap*fit;
	readout(count,row.clipFont*fit,0xffb4c8d2,right,cy,Face::Ammo);
}

void gun(const Loadout& l,int i,const WeaponRow& row) {
	const int kind=l.kinds[i];
	if (!kind) return;
	const auto [left,top,width,height]=equipmentPanel(i,true);
	const float right=left+width,cy=top+height/2;
	kit::item(kind,l.gear.melee,kind==TW_Pistol && kit::dual(l.gear),
		left+row.iconX,cy-row.iconHeight/2,45,row.iconHeight,false);

	// Active rounds are sampled during this paint. The other row retains
	// the inventory snapshot, including while holding a utility item.
	const int clip=l.slot==i && l.clip>=0 ? l.clip : i ? l.gear.sideClip : l.gear.clip;
	const int reserve=i || kind==TW_M60 ? -1 : l.slot==0 && l.reserve>=0 ? l.reserve : l.gear.ammo;
	if (clip>=0) ammo(row,clip,reserve,right-6,cy,left+row.iconX+47.5f);
}

void weapon(const Loadout& l) {
	kit::select(l.slot);
	for (int i=2;i<5;++i) {
		const int kind=l.kinds[i];
		const auto [left,top,width,height]=equipmentPanel(i,kind!=0);
		if (kind) kit::item(kind,nullptr,false,left+width/2-7,top+height/2-7,14,14);
	}
	gun(l,0,primary);
	gun(l,1,secondary);
}

// Optional instruments use the suite canvas. Leave both inventory corners
// untouched, and drop only the group under an enabled minimap.
struct Anchors { int left,center,right; };
Anchors anchors{};

void squad(const TeamHudSlot* const* rows,int n) {
	const float top=469.f-16.f*(n+int(ui.self!=nullptr));
	for (int i=0;i<n;++i) rosterRow(*rows[i],i,top+16*i);
	if (ui.self) rosterRow(*ui.self,kTeamHudCardMax,selfTop);

	anchors={};
	if (!(HudSuiteMissionOn() || HudSuiteSiCountOn() || HudSuitePartEnabled(HudPartKills)
		|| HudSuitePartEnabled(HudPartDirector) || HudSuitePartEnabled(HudPartFeed))) return;
	int x,y,size;
	if (!skeeto_nav::MinimapBounds(x,y,size) || y>=ui.px(201)) return;
	const int drop=int((y+size)/ui.scale)+8;
	if (x<ui.px(378) && y<ui.px(110) && drop+106<int(top*ui.h/480)) anchors.left=drop;
	if (x<ui.px(ui.w/2+272) && x+size>ui.px(ui.w/2-272) && y<ui.px(150) && drop+145<ui.h/2-40)
		anchors.center=drop;
	if (x+size>ui.px(ui.w-438) && drop+196<ui.h*4/5) anchors.right=drop;
}

void gauge(const Gauge& g) {
	const auto c=gaugeColor(g.fraction,Paper);
	const auto rail=verticalGauge(g,41,Muted,c);
	gaugePointer(g,rail.markerX,rail.y+rail.skip,c);
}

void mission(const char* time) {
	const int cy=anchors.center+47;
	const int width=std::clamp(feedWidth(ui.title,level.name,278),139,278);
	const bool chapter=level.chapter>0;
	const int span=width+(chapter ? 102 : 0)+153;
	const int x=ui.w/2-span/2,title=x+(chapter ? 102 : 0);
	box(x-5,cy-28,span+10,56,Ink,102);
	box(x-5,cy-28,34,2,Mint);
	if (chapter) {
		stamp(Objective,x+2,cy-13,Mint);
		number(x+61,cy,level.chapter>99 ? 13 : 20,level.chapter,Paper,true,true);
		box(x+66,cy-10,1,20,Muted);
		number(x+72,cy,level.total>99 ? 13 : 16,level.total>0 ? level.total : -1,Muted,false,true);
	}
	missionTitle(title,cy,width);
	stamp(Clock,title+width+12,cy-10,Muted);
	digits(title+width+39,cy,16,time,Paper);
	box(x+span-29,cy+26,34,2,Mint);
}

void threat(int i,int mark,int,int value) {
	const int x=32+111*i,cy=anchors.left+40;
	const auto c=threatColor(mark,value);
	box(x-2,cy-20,106,40,Ink,105);
	stamp(mark,x+3,cy-kCommonSizes[mark].h/2,Mint,value ? 255 : 145);
	number(x+94,cy,value>99 ? 16 : 22,value,c,true,true);
}

void director(bool known,int phase) {
	const int cy=anchors.left+(HudSuiteSiCountOn() ? 83 : 37);
	box(30,cy-17,328,34,Ink,105);
	box(30,cy-17,3,34,known ? phaseColor(phase) : Muted);
	stamp(DirectorText,43,cy-6,Muted);
	widgets::phaseName(138,cy,known,phase);
	if (ui.self) intensity(*ui.self,271,cy);
}

void kills() {
	const wchar_t* tags[5];
	killCaptions(tags);
	const int y=anchors.center+(HudSuiteMissionOn() ? 82 : 19);
	for (int i=0;i<5;++i) {
		const int x=ui.w/2+(i-2)*99,count=ElimCountAt(i);
		box(x-47,y,94,56,Ink,97);
		centeredNumber(x,y+17,count>99999 ? 13 : count>999 ? 16 : 22,count,count ? Paper : Muted);
		widgets::centerText(ui.micro,x,y+42,90,tags[i],i<3 ? Mint : Gold);
	}
}

// At 4:3 the two weapon rows extend farther inboard than the squad.
// Reserve space for the utility slots before centering the footer.
int footerCenter() {
	return ui.self ? (std::min)(ui.w/2,ui.w-int(ui.h*227.f/480)-212) : ui.w/2;
}
void telemetry(const wchar_t* text,COLORREF c,int& line) {
	const int x=footerCenter(),width=feedWidth(ui.micro,text,390);
	box(x-width/2-7,line-10,width+14,20,Ink,94);
	label(ui.micro,x-width/2,line,width,text,c);
	line-=22;
}
void clock(const char* time,int line) {
	const int x=footerCenter();
	box(x-63,line-11,126,22,Ink,94);
	stamp(Clock,x-56,line-10,Mint);
	digits(x-27,line,16,time,Paper);
}

int feedTop() { return anchors.right+39; }
void feed(const KillFeedEntry& row,int i,int& top,COLORREF victim,float motion) {
	const int right=ui.w-25+int(16*motion),cy=top+44*i;
	const int aw=feedWidth(ui.caption,row.attacker,138),vw=feedWidth(ui.caption,row.victim,146);
	const int end=right-(row.headshot ? 43 : 10),gun=end-vw-40,x=gun-40-aw;
	box(x-10,cy-18,right-x+10,36,Ink,107);
	box(x-10,cy-18,3,36,row.local ? Mint : Muted);
	label(ui.caption,x,cy,aw,row.attacker,row.local ? Mint : Paper,true);
	feedWeapon(row,gun,cy,64);
	label(ui.caption,end-vw,cy,vw,row.victim,victim);
	if (row.headshot) stamp(Feed,right-36,cy-15,Gold);
}

int margin() { return 100+22*widgets::telemetryLines(); }
void announcement(const Announcement& a) {
	const int x=footerCenter(),y=a.y;
	const auto c=a.row.headshot ? Gold : Mint;
	box(x-125,y-33,250,66,Ink,108);
	toastFace(a,x-92);
	label(ui.caption,x-54,y-13,171,a.headline,c);
	label(ui.name,x-54,y+12,171,a.row.victim,a.victim);
	const int reach=41+a.reveal;
	soft(FeedWing,x-120-reach,y-31,reach,62,c,246);
	soft(FeedWing,x+120,y-31,reach,62,c,246,true);
}
}

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Bf6,
		{RGB(237,248,252),RGB(186,205,213),RGB(16,25,32),
			RGB(174,255,137),RGB(247,201,117),RGB(255,138,126)},
		.4f,1460,900,false,Art,
		squad,nullptr,gauge,weapon,mission,nullptr,threat,kills,director,
		24,telemetry,clock,feedTop,feed,margin,announcement,kit::prepare};
	return suite;
}
}
