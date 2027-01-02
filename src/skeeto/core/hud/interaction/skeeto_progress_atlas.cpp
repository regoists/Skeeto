#include "hud/interaction/skeeto_progress_atlas.h"
#include "hud/suites/common/skeeto_suite_def.h"
#include "hud/suites/common/skeeto_suite_glyphs.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "platform/skeeto_gdiplus_session.h"
#include <memory>

namespace interaction_hud {
namespace {
using namespace hud_suite::progress;
using hud_suite::DigitRow;
using hud_suite::Fit;
using namespace Gdiplus;

const Art& (*const designs[])() = {
#define SKEETO_HUD_SUITE(id, stem) &hud_suite::stem##_suite::Interaction,
#include "hud/suites/skeeto_hud_suite_list.inl"
#undef SKEETO_HUD_SUITE
};

bool Pack(Sheet& sheet,bool overhead,float scale) {
	const auto& layout=overhead ? sheet.art->overhead : sheet.art->local;
	int y=2;
	const int n=overhead ? _countof(sheet.strips) : 1;
	for(int i=0;i<n;++i) {
		auto& row=sheet.strips[i];
		row.scale=overhead ? (10-i)/8.f : scale;
		const int w=row.px(layout.w), h=row.px(layout.h);
		row.ground={2,y,w,h};
		row.fill={2,y+h+2,w,h};
		y+=2*h+4;
		const int mark=row.px(markerSize);
		row.marker={2,y,mark,mark};
		int x=mark+4;
		const int dh=row.px(layout.digitHeight), dw=(dh*3+2)/4;
		for(auto& glyph:row.digits) {
			glyph={x,y,dw,dh};
			x+=dw+2;
		}
		row.seconds={x,y,(dh*5+6)/12,(dh*7+6)/12};
		y+=(std::max)(mark,dh)+2;
		if(w+4>sheet.w || x+row.seconds.w+2>sheet.w || y>sheet.h) return false;
	}
	return true;
}

bool Bake(Sheet& sheet,const hud_suite::SuiteArt& face,bool overhead,BYTE* pixels) {
	GdiPlusInit();
	GdiPlusBorrow borrow;
	if(!borrow.live) return false;
	Bitmap bitmap(sheet.w,sheet.h,sheet.w*4,PixelFormat32bppARGB,pixels);
	if(bitmap.GetLastStatus()!=Ok) return false;
	Graphics g(&bitmap);
	if(g.GetLastStatus()!=Ok || g.Clear(Color(0,255,255,255))!=Ok) return false;
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	const auto& art=*sheet.art;
	const auto& layout=overhead ? art.overhead : art.local;
	const int n=overhead ? _countof(sheet.strips) : 1;
	DigitRow digits[_countof(sheet.strips)]{};
	hud_suite::plates::Ink ink{g};
	for(int i=0;i<n;++i) {
		const Strip& r=sheet.strips[i];
		digits[i]={r.digits,layout.digitHeight};
		auto layer=[&](Region rect,int width,int height,Layer which) {
			const auto saved=g.Save();
			Fit(g,rect,width,height);
			g.SetClip(Rect(0,0,width,height));
			art.paint(ink,overhead,which);
			g.Restore(saved);
		};
		layer(r.ground,layout.w,layout.h,Layer::Ground);
		layer(r.fill,layout.w,layout.h,Layer::Fill);
		layer(r.marker,markerSize,markerSize,Layer::Marker);
		// A compact lowercase s keeps the decimal readout independent of
		// the configured game font and of the language of the action label.
		Fit(g,r.seconds,16,22);
		ink.curve({13,4},{2,-2},{-2,9},{8,11},4,0xffffff);
		ink.curve({8,11},{20,14},{12,24},{3,18},4,0xffffff);
		g.ResetTransform();
	}
	g.Flush(FlushIntentionSync);
	return g.GetLastStatus()==Ok && BakeDigits(face,pixels,sheet.w,digits,n);
}

bool Upload(const Sheet& sheet,const BYTE* pixels) {
	__try {
		SurfSetTextureRGBA(sheet.id,pixels,sheet.w,sheet.h,1);
	} __except(EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	int w=0,h=0;
	return SurfTryTextureSize(sheet.id,&w,&h) && w==sheet.w && h==sheet.h;
}

struct Cache {
	Sheet sheet{};
	void* surface=nullptr;
	int epoch=-1;
	int ids[3]={-1,-1,-1};
	bool ready=false;
};
} // namespace

const Sheet* ProgressSheet(HudSuite suite,bool overhead,float scale) {
	static Cache local, world;
	auto& cache=overhead ? world : local;
	auto& sheet=cache.sheet;
	const auto& art=designs[int(suite)-1]();
	const int epoch=SurfUiFontEpoch();
	if(cache.surface==g_surf && cache.epoch==epoch && sheet.art==&art
		&& (overhead || sheet.strips[0].scale==scale)) return cache.ready ? &sheet : nullptr;
	if(cache.surface!=g_surf) cache={};
	cache.surface=g_surf;
	cache.epoch=epoch;
	cache.ready=false;
	sheet.art=&art;
	// A procedural texture cannot grow. Reuse one ID per physical storage size.
	const int size=overhead || scale<=1.f ? 0 : (scale<=2.25f ? 1 : 2);
	sheet.w=overhead ? 256 : 512<<size;
	sheet.h=overhead ? 1024 : 256<<size;
	if(!Pack(sheet,overhead,scale)) return nullptr;
	const auto factory=SurfFindRgbaTextureFactory();
	if(!factory.create) return nullptr;
	std::unique_ptr<BYTE[]> pixels(new(std::nothrow) BYTE[sheet.w*sheet.h*4]);
	if(!pixels || !Bake(sheet,hud_suite::FindSuite(suite)->art(),overhead,pixels.get())) return nullptr;
	auto& id=cache.ids[size];
	if(id<0) id=factory.create(factory.surface,true);
	sheet.id=id;
	cache.ready=id>=0 && Upload(sheet,pixels.get());
	return cache.ready ? &sheet : nullptr;
}
}
