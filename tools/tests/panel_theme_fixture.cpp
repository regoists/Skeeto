#define NOMINMAX
#include "panels/art/skeeto_panel_illustration.h"
#include "hud/ammo/skeeto_overlay_window.h"
#include "shared/skeeto_animation_clock.h"
#include <cassert>

static std::uint32_t now = 12000;
static std::uint32_t TestMs() { return now; }
#define SkeetoAnimationMs TestMs
#include "panels/skeeto_panel_frame.cpp"
#undef SkeetoAnimationMs

static int epoch, bakes, creates, uploads, stamps, fills, tw, th;
static bool fail;
void* g_surf = &epoch;
int SurfUiFontEpoch() { return epoch; }
void XhairGdiplusInit() { ++bakes; }
XhairGdiBorrow::XhairGdiBorrow() : live(true) {}
XhairGdiBorrow::~XhairGdiBorrow() {}

static int __fastcall Create(void*, void*, bool procedural) {
	assert(procedural);
	return ++creates;
}
SurfRgbaTextureFactory SurfFindRgbaTextureFactory() {
	return {reinterpret_cast<SurfRgbaTextureFactory::CreateId>(&Create), g_surf};
}
void SurfSetTextureRGBA(int, const unsigned char* data, int w, int h, int) {
	using namespace panel_ui::atlas;
	++uploads;
	tw=w;
	th=h;
	assert(w==Width && h==Height);
	for (auto tile : {Banner,SmallBanner,Crest,SmallCrest,Fleck,SmallFleck,Slab,Cap48,Cap32,Cap24,Cap12}) {
		int opaque=0, partial=0;
		for (int y=tile.y; y<tile.y+tile.h; ++y) {
			const auto* row=data+y*w*4;
			assert(!row[4*(tile.x-1)+3] && !row[4*(tile.x+tile.w)+3]);
			for (int x=tile.x; x<tile.x+tile.w; ++x) {
				const auto a=row[4*x+3];
				opaque+=a>=128;
				partial+=a>0 && a<255;
			}
		}
		assert(opaque>tile.w*tile.h/16 && partial>0);
	}
}
bool SurfTryTextureSize(int, int* w, int* h) { *w=tw; *h=th; return !fail; }
void SurfTextAt(unsigned long,int,int,COLORREF,const wchar_t*) {}
int SurfTextWFont(unsigned long,const wchar_t*) { return 0; }
void SurfFill(int x,int y,int r,int b) { assert(x<r && y<b); ++fills; }
void SurfColor(int,int,int,int a) { assert(a>=0 && a<=255); }
bool SurfDrawTexturedUv(int x,int y,int r,int b,int id,float s,float t,float u,float v) {
	assert(x<r && y<b && id>0 && id<=creates);
	assert(0<=s && s<u && u<=1 && 0<=t && t<v && v<=1);
	++stamps;
	return true;
}

static void CheckViews() {
	using namespace panel_ui;
	const PanelStyle defaults{0,85,0,0,1,true,12,15,21};
	PanelStyle style{kPsBgCustom,80,2,2,2,false,93,67,42};
	PanelStyleColors ps{};
	PanelStyleResolve(style,&ps);
	assert(ps.theme==PanelTheme::Classic && ps.bodyR==93 && ps.bodyB==42);
	Warm(style.theme);
	PanelStyleDrawFrame(ps,0,0,1100,400,10,105);
	assert(!bakes && !uploads && !stamps && fills);
	for (int theme=1; theme<int(PanelTheme::Count); ++theme) {
		PanelStyleMenuApply(&style,defaults,PanelStyleMenuAction::Theme,1);
		PanelStyleResolve(style,&ps);
		assert(int(ps.theme)==theme && ps.bgA==204 && ps.edge==2 && !ps.zebra);
		const int before=uploads;
		ps.quiet=true;
		Animate(ps,true,2);
		assert(ps.atlas<0 && uploads==before);
		Warm(ps.theme);
		Warm(ps.theme);
		Animate(ps,true,2);
		assert(ps.atlas==theme && ps.enter==0 && uploads==before+1);
		auto tab=ps;
		tab.quiet=false;
		now+=60;
		Animate(tab,false,0);
		Animate(ps,true,2);
		assert(tab.enter==0 && ps.enter>0 && ps.enter<1);
		now+=280;
		Animate(tab,false,0);
		Animate(ps,true,3);
		assert(tab.enter==1 && ps.enter==0);
		PanelStyleDrawFrame(ps,0,0,860,400,8,130);
		stamps=0;
		Banner(ps,320,2,860,122);
		assert(stamps>1);
		Crest(ps,42,45,46);
		Fleck(ps,51,67,13);
		Fade(ps,25,110,725,143,ps.text,97);
		for (int h : {8,19,32,48,80}) {
			Slab(ps,4,20,18,20+h,ps.text);
			Slab(ps,4,20,510,20+h,ps.text);
		}
		PanelStyleMenuApply(&style,defaults,PanelStyleMenuAction::Motion,0);
		PanelStyleResolve(style,&ps);
		Animate(ps,true,3);
		assert(!ps.motion && ps.enter==1 && ps.phase==.25f);
		stamps=0;
		Banner(ps,0,0,320,72);
		assert(stamps==1 && uploads==before+1);
		PanelStyleMenuApply(&style,defaults,PanelStyleMenuAction::Motion,0);
	}
	PanelStyleMenuApply(&style,defaults,PanelStyleMenuAction::Theme,1);
	PanelStyleResolve(style,&ps);
	assert(ps.theme==PanelTheme::Classic && ps.bodyR==93 && ps.bodyG==67 && ps.bodyB==42);
	PanelStyleMenuApply(&style,defaults,PanelStyleMenuAction::Theme,-1);
	assert(style.theme==PanelTheme::Tsuki);
	PanelStyleMenuApply(&style,defaults,PanelStyleMenuAction::Reset,0);
	assert(style.motion && style.theme==PanelTheme::Classic && style.cr==93 && style.alpha==85);
	assert(bakes==3 && uploads==3 && creates==3);
	ps.theme=PanelTheme::Tide;
	ps.quiet=true;
	++epoch;
	Animate(ps,true,1);
	assert(ps.atlas<0 && uploads==3);
	fail=true;
	ps.quiet=false;
	fills=stamps=0;
	for (int i=0; i<20; ++i) {
		Animate(ps,true,1);
		Slab(ps,0,0,140,23,ps.text);
	}
	assert(ps.atlas<0 && uploads==4 && creates==3 && !stamps && fills==20);
	++epoch;
	fail=false;
	Animate(ps,true,1);
	assert(ps.atlas==1 && uploads==5 && creates==3);
	g_surf=&tw;
	Animate(ps,true,1);
	assert(ps.atlas==4 && uploads==6 && creates==4);
}

int main() {
	Gdiplus::GdiplusStartupInput startup;
	ULONG_PTR token=0;
	assert(Gdiplus::GdiplusStartup(&token,&startup,nullptr)==Gdiplus::Ok);
	CheckViews();
	Gdiplus::GdiplusShutdown(token);
}
