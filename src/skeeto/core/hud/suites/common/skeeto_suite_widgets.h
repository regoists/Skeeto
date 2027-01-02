#pragma once
#include "hud/suites/common/skeeto_suite_canvas.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "navigation/skeeto_navigation.h"

namespace hud_suite::widgets {
// A corner map may occupy either top corner. Query it once per frame.
struct Corners { int left, right; };
inline Corners corners(int edge,int reserve,int rightReserve=535) {
	int x,y,size;
	if (!skeeto_nav::MinimapBounds(x,y,size) || y>=ui.px(280)) return {};
	const int drop=int((y+size)/ui.scale)+8;
	return {x<ui.px(edge) && drop<=ui.h-reserve ? drop : 0,
		x+size>ui.px(ui.w-edge) && drop<=ui.h-rightReserve ? drop : 0};
}

// Mirror a native stamp without rounding its two destination edges
// independently. Otherwise a moving ornament can change width by 1 px.
inline void oriented(int key,int x,int y,COLORREF c,int alpha,bool mirror,bool flip=false) {
	if (!ui.atlas) return;
	const auto r=ui.atlas->marks[key];
	blit(r,ui.px(x),ui.px(y),r.w,r.h,c,alpha,mirror,flip);
}

// Reserve a single block for the enabled rows. If the roster or footer
// needs the remaining space below a left map, dock the header above the feed.
struct SideDock { int x,y,roster,feed; };
inline SideDock dock(Corners map,int width,int height,int limit) {
	if (map.left && height && map.left+height>limit)
		return {ui.w-width,0,map.left,height};
	return {0,map.left,map.left+height,map.right};
}

inline void face(const TeamHudSlot& s,int index,int x,int y,int size) {
	const int id=TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
	if (id>=0) {
		tint(RGB(255,255,255),s.dead ? 85 : 255);
		SurfDrawTextured(ui.px(x),ui.px(y),ui.px(x+size),ui.px(y+size),id);
	} else if (!s.dead) centeredNumber(x+size/2,y+size/2,20,index+1,Paper,true);
	if (s.dead) stamp(Dead,x+size/2-16,y+size/2-15,Paper);
}

inline void supplies(const TeamHudSlot& s,int x,int y,int size=22) {
	const int kinds[]={s.gear.nade,s.gear.kit,s.gear.pills};
	for (int i=0;i<3;++i) icon(x+i*(size+5),y,size,size,kinds[i]);
}

inline void centerText(const SurfOwnedHudFont& font,int cx,int y,int width,const wchar_t* text,COLORREF c) {
	const int w=feedWidth(font,text,width);
	label(font,cx-w/2,y,w,text,c);
}

inline void phaseName(int x,int y,bool known,int phase) {
	if (known) stamp(BuildUp+phase,x,y-7,phaseColor(phase));
	else digits(x,y,16,"--",Muted);
}

inline int telemetryLines() {
	return HudSuitePartEnabled(HudPartMemory)+HudSuitePartEnabled(HudPartNetwork)+HudSuitePartEnabled(HudPartTime);
}

inline void cornerShade(int line,int pitch,int width) {
	const int inset=ui.suite->telemetryInset;
	if (line!=ui.h-inset) return;
	const int height=inset+(telemetryLines()-1)*pitch+33;
	soft(Shade,0,ui.h-height,width,height,Ink,174,false,true);
}

inline void velocity(int right,int cy,COLORREF c) {
	if (ui.self!=&g_teamHudLocal) return;
	number(right-34,cy,16,int(std::clamp(LocalHorizSpeed(),0.f,9999.f)+.5f),c,true);
	stamp(Unit,right-27,cy-6,c);
}

inline COLORREF rounds(const Loadout& l) {
	return l.clip>=0 && l.capacity>0 ? gaugeColor(float(l.clip)/l.capacity,Paper) : Paper;
}

inline void activeWeapon(const Loadout& l,int x,int y,int w,int h) {
	if (l.slot>=0) icon(x,y,w,h,l.kinds[l.slot],l.gear.melee);
}
}
