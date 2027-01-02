#include "hud/suites/mw4/skeeto_mw4_suite.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/suites/common/skeeto_suite_widgets.h"
#include "hud/suites/common/skeeto_tactical.h"
#include <charconv>

namespace hud_suite::mw4_suite {
namespace {
namespace t = tactical;
constexpr DWORD squadColors[]={0xfff5ed54,0xff65bcff,0xff81df83,0xffffa65c,
	0xffc29aff,0xff54ddd5,0xffff93b8,0xffd5dfed,0xff75f4ba};
static_assert(_countof(squadColors)==kTeamHudCardMax+1);
constexpr float rake=t::slope;

// Follow the rails with the portrait and badge centre. Shearing a tiny
// numeral in strips cuts its strokes when a strip boundary crosses it.
void rosterRow(const TeamHudSlot& s,float y,int variant,int index) {
	const bool local=index==kTeamHudCardMax;
	constexpr float x=12;
	const float k=rowSizes[variant], unit=t::scale(), pitch=k*unit;
	const auto& art=Row(variant);
	const float ratio=pitch/art.pixels;
	auto fit=[ratio](int n) { return int(n*ratio+.5f); };
	constexpr float shadeRise=8*29.f/52;
	t::plate(Kit().shade,x+46*k,y-(3+46*rake+shadeRise)*k,114*k,(29+shadeRise)*k,0x380e0d0c);
	const int leftPx=int(x*unit+.5f), topPx=int(y*unit+.5f);
	t::portrait(s,leftPx/unit,topPx/unit,47*k,41*k,leftPx/unit);
	blit(art.frame,leftPx-fit(art.margin),topPx-fit(art.margin+art.frameLift),
		fit(art.frame.w),fit(art.frame.h),RGB(233,229,216),255);
	const unsigned id=local ? 1 : t::badge(s);
	const float endBadge=t::squadNumber(id,x+54.5f*k,y+(5.25f-54.5f*rake)*k,10*k,squadColors[id-1]);
	const float nameX=(std::max)(x+63*k,endBadge+2/unit);
	// Reserve the full microphone height above the rising end of the rail.
	// Keep this baseline steady when a player starts or stops talking.
	const float nameY=y+(std::min)(-k,5*k-11*ui.scale/unit);
	t::name(s,nameX,nameY,x+176*k-nameX,12*k,s.dead ? muted : 0xffe5e5dd,local);

	const bool down=s.incap || s.hanging;
	const int value=down ? (std::max)(s.hp,0) : health(s);
	const int limit=t::maxHealth(s);
	const auto c=condition(s);
	const auto ink=c==Mint ? Paper : c;
	// Every fill clips the same inclined mask. Shared pixel boundaries keep
	// the three spans adjacent, including during temporary health decay.
	const int barX=int((x+61*k)*unit+.5f);
	const float baseline=y*unit-61*pitch*rake;
	const int width=art.health.w;
	const auto rail=[&](Region r,int top,int a,int b,COLORREF color,int alpha=255) {
		if (b<=a) return;
		r.x+=a;
		r.w=b-a;
		blit(r,barX+fit(a),int(baseline+top*pitch+.5f)-fit(art.lift),
			fit(b)-fit(a),fit(r.h),color,alpha);
	};
	const auto span=healthSpan(s,index,width,limit,value);
	const int end=s.dead ? 0 : span.total;
	rail(art.health,17,0,s.dead ? 0 : span.solid,ink);
	rail(art.health,17,span.solid,end,RGB(229,195,136));
	rail(art.health,17,end,width,RGB(25,24,23),131);
	if (span.fade) rail(art.health,17,end,span.peak,Coral,span.fade);
	const int capX=barX+fit(width), capY=int(baseline+16*pitch-width*ratio*rake+.5f);
	tint(RGB(186,205,213),255);
	SurfFill(capX,capY,capX+(std::max)(1,int(.65f*pitch+.5f)),capY+int(6*pitch+.5f));
	// The two amber segments split usable health at half capacity.
	const float total=float(value)/limit;
	for (int j=0;j<2;++j) {
		const int start=int(j*43*art.pixels+.5f), stop=int((j*43+41)*art.pixels+.5f);
		const float fill=s.dead ? 0.f : std::clamp(2*total-j,0.f,1.f);
		const int split=start+int((stop-start)*fill+.5f);
		rail(art.accent,12,start,split,down ? RGB(255,170,85) : RGB(239,104,70));
		rail(art.accent,12,split,stop,RGB(44,36,33),112);
	}
	if (s.dead) return;
	if (s.revive>0 && s.revive<=1) rail(art.accent,23,0,int(width*s.revive),Paper);
	// Use the space below the tilted rail, clear of the name and item slots.
	const float scale=unit/ui.scale;
	const int line=int((y+30*k)*scale);
	number(int((x+61*k)*scale),line,local ? (value>999 ? 16 : 22) : 13,value,ink);
	if (local) {
		widgets::velocity(int((x+146*k)*scale),line,Muted);
		return;
	}
	const int supplies[]={s.gear.nade,s.gear.kit,s.gear.pills};
	const float cy=y+(19-147*rake)*k;
	for (int slot=0;slot<3;++slot) {
		if (!supplies[slot]) continue;
		const float left=x+(153+25*slot)*k;
		t::item(supplies[slot],nullptr,false,left,cy-7*k,15*k,14*k);
		const float tx=left+22*k-t::textWidth("1",10*k);
		t::text("1",10*k,0xb30a1116,tx+.35f,cy+.55f);
		t::text("1",10*k,white,tx,cy);
	}
}

// Recompute these anchors even on the death camera or in self-only mode.
struct Placement {
	int left,top,feed,kills;
} page;

void squad(const TeamHudSlot* const* rows,int n) {
	const int count=n+(ui.self ? 1 : 0);
	const int base=count>8 ? 2 : 0;
	const float zoom=rowSizes[base];
	float bottom=472;
	for (int i=count-1;i>=0;--i) {
		const bool local=i==n;
		const int variant=base+int(!local);
		const float k=rowSizes[variant];
		const float y=bottom-41*k;
		rosterRow(local ? *ui.self : *rows[i],y,variant,local ? kTeamHudCardMax : i);
		bottom=y-2*zoom;
	}
	const bool counters=HudSuitePartEnabled(HudPartKills), log=HudSuitePartEnabled(HudPartFeed);
	const int top=counters && ui.w<1480 ? 95 : 26;
	page={28,top,top+20,0};
	const int h=HudSuiteMissionOn()*80+HudSuiteSiCountOn()*48+HudSuitePartEnabled(HudPartDirector)*55;
	if (!h && !log && !counters) return;
	int mx,my,size;
	if (!skeeto_nav::MinimapBounds(mx,my,size) || my>=ui.px(280)) return;
	const int drop=int((my+size)/ui.scale)+18;
	if (counters && my<ui.px(76) && mx<ui.px(ui.w/2+228) && mx+size>ui.px(ui.w/2-228))
		page.kills=drop<ui.h/2-120 ? drop : ui.h/2+80;
	if (mx<ui.px(505)) {
		if (drop+h<int(bottom*ui.h/480.f)) page.top=(std::max)(top,drop);
		else {
			page.left=ui.w-504;
			page.top=top+(log ? 185 : 0);
		}
	} else if (mx+size>ui.px(ui.w-515) && drop<ui.h-420) {
		page.feed=(std::max)(page.feed,drop+20);
	}
}

void gauge(const Gauge& g) {
	const auto at=verticalGauge(g,49,Gold,gaugeColor(g.fraction,Paper));
	gaugePointer(g,at.markerX,at.y+at.skip,g.clip ? Gold : Coral);
}

void ammunition(int clip,int reserve,float right,float span) {
	using Face=t::DigitFace;
	char a[12],b[12];
	const std::string_view mag(a,size_t(std::to_chars(a,a+sizeof(a),clip).ptr-a));
	std::string_view spare;
	if (reserve>=0) spare={b,size_t(std::to_chars(b,b+sizeof(b),reserve).ptr-b)};
	const float w=t::textWidth(mag,25,Face::LightAmmo)+t::textWidth(spare,18,Face::LightAmmo)+9;
	const float k=(std::min)(1.f,span/w);
	const float x=spare.empty() ? right-4 : right-6-t::textWidth(spare,18*k,Face::LightAmmo)-1.8f;
	const float start=x-t::textWidth(mag,25*k,Face::LightAmmo);
	t::text(mag,25*k,0xc5c8ec96,start+.25f,423.1f,Face::MwHalo);
	if (!spare.empty()) {
		t::text(spare,18*k,0xacc6e49d,x+2.05f,425.3f,Face::MwHalo);
		t::text(spare,18*k,0xffe4e7c9,x+1.8f,424.8f,Face::LightAmmo);
	}
	t::text(mag,25*k,0xfff8f8dc,start,422.5f,Face::LightAmmo);
}

void weapon(const Loadout& l) {
	t::select(l.slot);
	const float gun=t::right()-139;
	const auto& kit=Kit();
	const bool dual=l.gear.side==TW_Pistol && t::dual(l.gear);
	for (const auto& c : cells) {
		const int index=c.slot;
		const float x=gun+c.offset;
		const float weight=t::weight(index);
		kit.background(c,gun,weight);
		if (l.kinds[index]) {
			t::item(l.kinds[index],l.gear.melee,dual && index==1,x+c.w*.12f,c.y+c.h*.12f,
				c.w*.76f,c.h*(c.quantity ? .56f : .76f));
			if (c.quantity) kit.quantity[index].draw(gun);
		}
	}
	kit.keys.draw(gun);

	const int slot=l.slot>=0 ? l.slot : (l.gear.wep ? 0 : 1);
	const int kind=l.kinds[slot];
	const int clip=l.clip>=0 ? l.clip : slot==0 ? l.gear.clip : slot==1 ? l.gear.sideClip : -1;
	const int reserve=slot!=0 || kind==TW_M60 ? -1 : l.reserve>=0 ? l.reserve : l.gear.ammo;
	const float left=gun-91, right=gun-12;
	if (clip>=0) t::quad(left-8,399,99,61,0x84d8e9a0,t::MwAmmoLight);
	for (const auto& band : kit.corners) band.draw(gun);
	if (clip>=0) {
		kit.ticks.draw(gun);
		ammunition(clip,reserve,right,right-left);
	}
	if (kind) t::title(kind,l.gear.melee,dual && slot==1,right,435);
	if (clip>=0) {
		const bool burst=(kind>=TW_Smg && kind<=TW_Mp5) || (kind>=TW_M16 && kind<=TW_M60);
		kit.fire[burst].draw(gun);
	}
}

// Extra suite components use the normal Skeeto canvas. The thin registration
// corners repeat the photo frames without extending the roster's backdrop.
void brackets(int x,int y,int width,int h,COLORREF c) {
	for (int i=0;i<4;++i) {
		const int left=x+(i&1 ? width-12 : 0), top=y+(i&2 ? h-8 : 0);
		blit(Kit().corner,ui.px(left),ui.px(top),ui.px(left+12)-ui.px(left),
			ui.px(top+8)-ui.px(top),c,196,(i&1)!=0,(i&2)!=0);
	}
}

void missionHeader(const char* time) {
	const int x=page.left,y=page.top;
	soft(Glow,x-24,y-16,519,109,Ink,108);
	brackets(x,y,463,70,Muted);
	missionTitle(x+13,y+35,292);
	box(x+316,y+11,1,48,Paper,94);
	digits(x+330,y+47,16,time,Paper);
	if (level.chapter>0) {
		const int gap=number(x+330,y+20,20,level.chapter,Gold,false,true);
		box(x+336+gap,y+14,2,13,Muted);
		number(x+345+gap,y+20,20,level.total>0 ? level.total : -1,Paper,false,true);
	}
}

void threat(int i,int mark,int title,int value) {
	constexpr int start[]={0,132,304},end[]={118,289,462};
	const int x=page.left+start[i], y=page.top+(HudSuiteMissionOn() ? 80 : 0)+18;
	const auto color=threatColor(mark,value);
	stamp(mark,x,y-kCommonSizes[mark].h/2,Mint,value>0 ? 255 : 145);
	stamp(title,x+40,y-8,value>0 ? Paper : Muted);
	number(page.left+end[i],y,value>99 ? 16 : 22,value,color,true,true);
	box(x+40,y+16,end[i]-start[i]-40,2,color,value>0 ? 205 : 70);
}

void director(bool known,int phase) {
	const int x=page.left, y=page.top+(HudSuiteMissionOn() ? 80 : 0)+(HudSuiteSiCountOn() ? 48 : 0);
	stamp(DirectorText,x,y,Muted);
	widgets::phaseName(x,y+30,known,phase);
	// Reuse the roster identifiers, including the local player's idle bot.
	const TeamHudSlot* actors[kTeamHudCardMax+1]={ui.self};
	const int first=ui.self ? 1 : 0;
	const int count=first+teammates(actors+first);
	for (int i=0;i<count;++i) {
		const auto& s=*actors[i];
		const unsigned id=(&s==ui.self) ? 1 : t::badge(s);
		const auto rgb=squadColors[id-1];
		const int cx=x+140+i*38;
		const int value=std::clamp(s.intensity,0,100);
		const auto color=s.dead ? Muted : value>=80 ? Coral : value>=50 ? Gold : Paper;
		stamp(Badge,cx-16,y,RGB(rgb>>16,rgb>>8,rgb),s.dead ? 83 : 245);
		centeredNumber(cx,y+9,13,id,Ink);
		centeredNumber(cx,y+30,13,value,color);
		box(cx-14,y+41,28,2,Muted,65);
		box(cx-14,y+41,28*value/100,2,color);
	}
}

void kills() {
	const int left=ui.w/2-221,y=page.kills;
	const wchar_t* names[5];
	killCaptions(names);
	soft(Glow,left-33,y+5,508,77,Ink,110);
	stamp(KillsText,left,y+31,Gold);
	box(left,y+54,48,2,Gold);
	for (int i=0;i<5;++i) {
		const int cx=left+95+i*76;
		const int value=ElimCountAt(i);
		centeredNumber(cx,y+31,value>99999 ? 13 : value>9999 ? 16 : 22,value,value ? Paper : Muted,true);
		widgets::centerText(ui.micro,cx,y+57,74,names[i],i>=3 ? Gold : Paper);
	}
}

void telemetry(const wchar_t* text,COLORREF color,int& line) {
	label(ui.micro,ui.w-453,line,415,text,color,true);
	box(ui.w-29,line-5,2,10,Gold);
	line-=23;
}

void clock(const char* value,int line) {
	digits(ui.w-38,line,16,value,Paper,true);
	box(ui.w-29,line-5,2,10,Gold);
}

int feedTop() { return page.feed; }

void feed(const KillFeedEntry& row,int i,int& top,COLORREF victim,float motion) {
	const int y=top+i*43, end=ui.w-27+int(motion*17);
	const int vw=feedWidth(ui.caption,row.victim,165), aw=feedWidth(ui.caption,row.attacker,172);
	const int vx=end-vw-(row.headshot ? 40 : 0), cx=vx-48, ax=cx-48-aw;
	soft(Glow,ax-37,y-21,end-ax+44,42,Ink,101);
	stamp(FeedWing,cx-40,y-20,row.local ? Gold : Muted);
	label(ui.caption,ax,y,aw,row.attacker,row.local ? Gold : Paper,true);
	feedWeapon(row,cx,y,59);
	label(ui.caption,vx,y,vw,row.victim,victim);
	if (row.headshot) stamp(Feed,end-32,y-15,Gold);
}

int announcementMargin() {
	// The right-hand kit uses screen height for its width. Lift the toast
	// clear of the magazine glow when it reaches the centre on a 4:3 view.
	return ui.w/2-205<int(ui.h*.5f) ? ui.h*81/480+56 : 108;
}

void announcement(const Announcement& a) {
	const int x=a.cx, y=a.y;
	const auto c=a.row.headshot ? Gold : Paper;
	soft(Glow,x-205,y-57,410,114,Ink,110);
	stamp(Shutter,x-105-a.reveal,y-36,c);
	stamp(Shutter,x+27+a.reveal,y-36,c);
	toastFace(a,x-99);
	label(ui.caption,x-62,y-12,184,a.headline,c);
	label(ui.name,x-62,y+12,184,a.row.victim,a.victim);
	box(x-99-a.reveal,y+34,198+a.reveal*2,2,c,198);
}
}

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Mw4,
		{RGB(243,242,237),RGB(186,205,213),RGB(19,17,16),
		 RGB(228,231,201),RGB(255,193,112),RGB(239,104,70)},
		.5f,1200,820,false,Art,
		squad,nullptr,gauge,weapon,
		missionHeader,nullptr,threat,kills,director,
		212,telemetry,clock,feedTop,feed,announcementMargin,announcement,tactical::prepare};
	return suite;
}
}
