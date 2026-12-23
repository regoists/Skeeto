#include "hud/suites/signal/skeeto_signal_suite.h"
#include "hud/suites/common/skeeto_suite_canvas.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "navigation/skeeto_navigation.h"

namespace hud_suite::signal_suite {
namespace {
void corner(bool right, bool bottom, COLORREF color, int alpha) {
	if (!ui.atlas) return;
	const auto r = ui.atlas->marks[Dots];
	blit(r,right ? ui.px(ui.w)-r.w : 0,bottom ? ui.px(ui.h)-r.h : 0,r.w,r.h,color,alpha,right,bottom);
}

void squad(const TeamHudSlot* const* rows, int n) {
	if (!n && !ui.self) return;
	const int base = ui.h-132, step = n > 4 ? 52 : 64;
	const int top = base-n*step;
	soft(Shade,0,top-72,618,ui.h-top+72,Ink,151,false,true);
	for (int i=0; i<n; ++i) {
		const auto& s = *rows[i];
		const int cy = top+i*step+step/2, size = step-10, x = 87-size, y = cy-size/2;
		const auto c = condition(s);
		soft(Shade,0,cy-step/2+1,575,step+7,Ink,119);
		const int id = TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
		box(x,y,size,size,Ink,168);
		if (id >= 0) {
			tint(s.dead ? Muted : RGB(255,255,255),s.dead ? 130 : 255);
			SurfDrawTextured(ui.px(x),ui.px(y),ui.px(x+size),ui.px(y+size),id);
		} else if (!s.dead) {
			label(ui.caption,x+2,cy,size-4,TeamHudCharName(s.character),Paper);
		}
		box(x-2,y,2,size,c);
		box(x,y,size/3,1,c);
		if (s.dead) stamp(Dead,x+size/2-16,cy-15,Paper);
		stamp(Badge,102,cy-20,c);
		number(113,cy-10,13,i+1,Ink);
		const auto state = status(s);
		const int hp = health(s);
		const int remaining = s.dead ? 338 : 331-number(338,cy-10,hp > 999 ? 16 : 22,hp,Paper,true);
		int nameEnd = remaining;
		if (state) {
			const int width = (std::min)(98,int(SurfTextWFont(ui.caption.handle,state)/ui.scale)+3);
			label(ui.caption,remaining-width,cy-10,width,state,c,true);
			nameEnd -= width+6;
		}
		label(ui.name,142,cy-10,nameEnd-142,s.name,s.dead ? Muted : Paper);
		healthRail(s,i,99,cy+7);
		if (!s.dead) {
			box(354,cy-14,1,29,Paper,48);
			const int gear[] = {s.nade,s.kit,s.pills};
			for (int k=0; k<3; ++k) {
				if (gear[k]) icon(368+37*k,cy-15,30,31,gear[k]);
				else box(379+37*k,cy,8,2,Muted,84);
			}
		}
	}
	if (!ui.self) return;
	const auto& me = *ui.self;
	const auto c = condition(me);
	soft(Shade,0,base-15,652,147,Ink,227,false,true);
	corner(false,true,c,129);
	box(31,base+2,471,1,Paper,72);
	stamp(Cross,31,base+34,c);
	const int hp = health(me);
	const int tall = hp < 100 ? 70 : hp < 1000 ? 55 : hp < 10000 ? 42 : 35;
	number(80,base+55,tall,hp,Paper);
	const auto state = status(me);
	label(ui.name,222,base+32,state ? 157 : 224,me.name,Paper);
	if (state) label(ui.caption,382,base+32,108,state,c,true);
	else stamp(Accent,447,base+30,c,177);
	healthRail(me,kTeamHudCardMax,210,base+54);
	if (me.tempHp > 0 && !me.incap) stamp(Pill,501,base+48,Gold);
}

void loadoutHeader() {
	const int x = ui.w-546, y = ui.h-103;
	soft(Shade,ui.w-713,ui.h-304,713,304,Ink,222,true,true);
	corner(true,true,Gold,163);
	if (ui.self == &g_teamHudLocal) {
		const int speed = int(std::clamp(LocalHorizSpeed(),0.f,9999.f)+.5f);
		number(x+335,y-117,20,speed,Paper,true);
		stamp(Unit,x+342,y-121,Paper);
		stamp(Speed,x+380,y-121,Paper,76);
		const int filled = (std::min)(speed,400);
		stamp(Speed,x+380,y-121,speed>=300 ? Gold : Mint,255,0,kCommonSizes[Speed].w*filled/400);
	}
}

void gauge(const Gauge& g) {
	const auto color=gaugeColor(g.fraction,Mint);
	const auto at=verticalGauge(g,47,Paper,color);
	gaugePointer(g,at.markerX,at.y+at.skip,g.clip ? Paper : Coral);
}

void weapon(const Loadout& l) {
	const auto& [me,kinds,slot,clip,reserve,capacity]=l;
	const int kind = slot >= 0 ? kinds[slot] : TW_None;
	const int x = ui.w-546, y = ui.h-103;
	if (clip >= 0) {
		const auto c = clip*10 <= capacity ? Coral : clip*5 <= capacity ? Gold : Paper;
		number(x+152,y-56,clip > 99 ? 55 : 70,clip,c,true);
		if (slot == 0) {
			stamp(Slash,x+162,y-76,Gold);
			number(x+189,y-52,reserve > 999 ? 30 : 38,reserve,Paper);
		}
	}
	// The large silhouette, caption and its slot all share the same identity.
	if (kind) {
		label(ui.caption,x+292,y-86,220,TeamHudWepLabel(kind),Gold,true);
		icon(x+303,y-72,205,55,kind,me.melee);
	}
	constexpr int offsets[] = {0,142,254,341,428};
	constexpr int plates[] = {Plate,Secondary,Item,Item,Item};
	constexpr int rims[] = {Edge,SecondaryEdge,ItemEdge,ItemEdge,ItemEdge};
	for (int i=0; i<5; ++i) {
		const int tx = x+offsets[i], w = MarkSize(Art(),plates[i]).w;
		const bool selected = i == slot;
		stamp(plates[i],tx,y,Ink,231);
		if (selected) {
			stamp(plates[i],tx,y,Gold,54);
			soft(Glow,tx,y+12,w,63,Gold,43);
			const int phase = int(ui.now%2600u);
			if (phase < 910) soft(Glow,tx+16+(w-60)*phase/910,y+3,43,61,Gold,65);
		}
		stamp(rims[i],tx,y,selected ? Gold : Paper,selected ? 255 : 67);
		number(tx+21,y+13,13,i+1,selected ? Gold : kinds[i] ? Paper : Muted);
		if (selected) {
			box(tx+17,y,w-18,3,Gold);
			stamp(Accent,tx+4,y+57,Gold);
		}
		if (kinds[i]) icon(tx+17,y+17,w-34,39,kinds[i],me.melee);
		else box(tx+w/2-5,y+35,10,2,Muted,80);
	}
}

void missionHeader(const char* time) {
	const int bottom = (HudSuiteSiCountOn() ? 151 : 99) + (HudSuitePartEnabled(HudPartDirector) ? 60 : 0);
	soft(Shade,0,0,679,bottom+94,Ink,219);
	corner(false,false,Mint,125);
	stamp(Pulse,33,27,Gold);
	int tx = 108;
	if (level.chapter > 0) {
		tx += number(tx,43,35,level.chapter,Gold,false,true) + 9;
		stamp(Divider,tx,26,Paper);
		tx += 23;
		tx += number(tx,43,35,level.total > 0 ? level.total : -1,Paper,false,true) + 20;
	}
	const int titleEnd = HudSuitePartEnabled(HudPartKills) ? (std::min)(558,ui.w/2-239) : 558;
	const int available = titleEnd-tx;
	missionTitle(tx,43,available);
	stamp(Clock,34,78,Paper);
	const int start = 65+digits(65,88,20,time,Paper)+21;
	if (level.total > 0 && level.chapter > 0 && level.chapter <= level.total) {
		const int cells = (std::min)(level.total,16);
		for (int i=0; i<cells; ++i) {
			const int a = start + (483-start)*i/cells;
			const int b = start + (483-start)*(i+1)/cells;
			const int progress = level.chapter*cells - i*level.total;
			const bool current = progress > 0 && progress <= level.total;
			box(a,current ? 84 : 86,b-a-4,current ? 8 : 4,progress>0 ? Gold : Paper,
				current ? 255 : progress>0 ? 174 : 77);
		}
	}
}

void threatBackdrop() {
	if (!HudSuiteMissionOn()) soft(Shade,0,110,520,50,Ink,219);
}

void threat(int index, int symbol, int text, int value) {
	constexpr int left[] = {33,168,343}, right[] = {137,310,482};
	const int x=left[index], end=right[index];
	const auto c = threatColor(symbol,value);
	stamp(symbol,x,133-kCommonSizes[symbol].h/2,Mint,value > 0 ? 255 : 145);
	stamp(text,x+kCommonSizes[symbol].w+8,125,value == 0 ? Muted : Paper);
	number(end,133,value > 99 ? 16 : 22,value,c,true,true);
}

void kills() {
	const int center = ui.w/2;
	const int y = 46;
	soft(Glow,center-299,0,598,119,Ink,211);
	const wchar_t* captions[5];
	killCaptions(captions);
	stamp(KillsText,center-221,y-14,Paper);
	stamp(Accent,center-221,y+9,Mint,202);
	for (int i=0; i<5; ++i) {
		const int x = center-152+i*75;
		const int count = ElimCountAt(i);
		const auto color = count == 0 ? Muted : i<3 ? Mint : Gold;
		const int tall = count>99999 ? 13 : count>9999 ? 16 : 22;
		number(x,y-10,tall,count,color,false,true);
		label(ui.micro,x,y+15,i==4 ? 112 : 75,captions[i],Paper);
	}
}

void director(bool known, int phase) {
	const int y=HudSuiteSiCountOn() ? 185 : 133;
	stamp(DirectorText,34,y-16,Muted);
	if (known) stamp(Mark(BuildUp+phase),34,y+5,phaseColor(phase));
	else digits(34,y+12,22,"--",Muted);

	// Keep portraits in the same order as the squad. Use a second row
	// on expanded servers, with enough room for the local survivor + 8.
	const TeamHudSlot* players[kTeamHudCardMax+1] = {ui.self};
	const int local = ui.self ? 1 : 0;
	const int count = local + teammates(players+local);
	const int columns = count>8 ? 5 : 4;
	const int step = columns==5 ? 66 : 82;
	const int face = columns==5 ? 24 : 32;
	for (int i=0; i<count; ++i) {
		const auto& s = *players[i];
		const int x = 163+(i%columns)*step;
		const int cy = y+(count>4 ? (i/columns)*40 : 0);
		const int value = std::clamp(s.intensity,0,100);
		const auto c = s.dead ? Muted : value>=80 ? Coral : value>=50 ? Gold : Mint;
		const int id = TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
		if (id >= 0) {
			tint(RGB(255,255,255),s.dead ? 92 : 255);
			SurfDrawTextured(ui.px(x),ui.px(cy-face/2),ui.px(x+face),ui.px(cy+face/2),id);
		} else if (!i && ui.self) stamp(Cross,x-5,cy-20,Mint);
		else {
			stamp(Badge,x-3,cy-10,c);
			number(x+8,cy,13,i,Ink);
		}
		const int left = x+face+4;
		number(left,cy-6,16,value,value ? c : Paper);
		stamp(Rhythm,left,cy+6,Paper,65);
		if (value) stamp(Rhythm,left,cy+6,c,255,0,(std::max)(4,36*value/100));
	}
}

void telemetry(const wchar_t* text, COLORREF color, int& line) {
	const int center = ui.w/2;
	soft(Glow,center-287,line-27,574,54,Ink,205);
	const int w = (std::min)(392,int(SurfTextWFont(ui.micro.handle,text)/ui.scale)+2);
	label(ui.micro,center-w/2,line,w,text,color);
	line -= 21;
}

void clock(const char* text, int) { digits(ui.w-513,ui.h-220,20,text,Muted); }

void feedRow(const KillFeedEntry& row,int y,COLORREF victim,float motion) {
	// Keep the target on the finish line. The weapon rides a raked tab.
	const int right=ui.w-32+int(22*motion);
	const int end=right-(row.headshot ? 42 : 0);
	const int vw=feedWidth(ui.name,row.victim,162);
	const int tab=end-vw-89;
	const int aw=feedWidth(ui.name,row.attacker,192);
	const int left=tab-aw-10;
	const auto accent=row.local ? Gold : Mint;
	soft(Shade,left-108,y-19,right-left+116,48,Ink,202,true);
	stamp(FeedWing,tab,y-20,accent,row.local ? 148 : 83);
	box(tab+68,y+16,end-tab-68,2,victim,202);
	label(ui.name,left,y,aw,row.attacker,row.local ? Paper : Mint,true);
	feedWeapon(row,tab+48,y,52);
	label(ui.name,end-vw,y,vw,row.victim,victim,true);
	if (row.headshot) stamp(Feed,right-32,y-15,Gold);
}

int feedTop() {
	return HudSuitePartEnabled(HudPartKills) && ui.w/2<818 ? 103 : 43;
}

void feed(const KillFeedEntry& row, int i, int& top, COLORREF victim, float motion) {
	if (!i) {
		// Leave the minimap unobstructed if it occupies the feed corner.
		int mx, my, size;
		if (skeeto_nav::MinimapBounds(mx,my,size) && mx+size > ui.px(ui.w-530)
			&& my < ui.px(top+158) && my+size < ui.px(ui.h-485))
			top = (std::max)(top,43+int((my+size)/ui.scale));
	}
	feedRow(row,top+i*44,victim,motion);
}

int announcementMargin() { return 104; }

void announcement(const Announcement& a) {
	const auto& row=a.row;
	const COLORREF c=a.victim;
	const auto headline=a.headline;
	const int cx=a.cx, y=a.y;
	const int reveal=a.reveal;
	// Twin waveforms open from the centre of the broadcast.
	const auto beam=row.headshot ? Gold : Mint;
	soft(Glow,cx-249,y-55,498,110,Ink,254);
	for (int side : {-1,1})
		stamp(Pulse,cx+side*(150+reveal)-27,y-16,beam,235,19-reveal/2,35+reveal/2);
	toastFace(a,cx-88);
	stamp(Divider,cx-52,y-17,beam);
	label(ui.caption,cx-28,y-14,154,headline,beam);
	label(ui.name,cx-28,y+12,154,row.victim,c);
}

} // namespace

const Suite& Definition() {
	static constexpr Suite suite{HudSuite::Signal,
		{RGB(255,246,220),RGB(178,192,191),RGB(8,17,21),
			RGB(107,249,204),RGB(255,185,38),RGB(255,108,77)},
		.5f,0,0,true,Art,
		squad,loadoutHeader,gauge,weapon,
		missionHeader,threatBackdrop,threat,kills,director,
		28,telemetry,clock,feedTop,feed,announcementMargin,announcement};
	return suite;
}
}
