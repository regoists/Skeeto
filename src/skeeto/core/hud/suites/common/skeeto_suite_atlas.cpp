#include "hud/suites/common/skeeto_suite_glyphs.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "platform/skeeto_gdiplus_session.h"
#include <memory>

namespace hud_suite {
using namespace Gdiplus;
namespace {
// The Source procedural material uses point sampling. Pack raster sizes
// independently instead of resampling a single large glyph in the game.
bool Pack(Atlas& a, float scale) {
	for (auto& mark : a.marks) mark={};
	struct Shelf { int y, h, used; };
	Shelf rows[48]{};
	int count = 0, nextY = 2;
	auto pack = [&](Region& r, int w, int h) {
		for (int i=0; i<count; ++i) {
			auto& row = rows[i];
			if (h > row.h || row.used+w+2 > a.width) continue;
			r = {row.used,row.y,w,h};
			row.used += w+2;
			return true;
		}
		if (count == _countof(rows) || nextY+h+2 > a.height || w+4 > a.width) return false;
		rows[count++] = {nextY,h,w+4};
		r = {2,nextY,w,h};
		nextY += h+2;
		return true;
	};
	// The larger designs need height-ordered shelves to fit both existing texture sizes.
	Region* queue[kMaxMarks + 10*_countof(heights) + 2 + _countof(a.voice)];
	int pending=0;
	auto place = [&](Region& r,int w,int h) {
		if (a.art->packInOrder) return pack(r,w,h);
		r = {0,0,w,h};
		queue[pending++]=&r;
		return true;
	};
	auto px = [scale](int v) { return int(v*scale+.5f); };
	const SuiteArt& art=*a.art;
	MarkList list;
	art.marks(list);
	for (int n=0; n<list.count; ++n) {
		const int i=list.ids[n];
		if (i==Reticle) {
			// Even dimensions keep the point on the exact screen axis at 1:1.
			const int d=2*(std::max)(14,px(kCommonSizes[i].w/2));
			if (!place(a.marks[i],d,d)) return false;
			continue;
		}
		const bool gauge = i>=ArcBase && i<=ArcDetail;
		const auto size = gauge ? art.gauge : MarkSize(art,i);
		const bool fixed = i == Shade || i == Glow || i == art.unscaledMark;
		if (!place(a.marks[i],fixed ? size.w : px(gauge ? size.w : MarkWidth(art,i)),fixed ? size.h : px(size.h))) return false;
	}
	for (int h : heights) {
		for (auto& d : a.numbers[h])
			if (!place(d,px((h*3+2)/4),px(h))) return false;
	}
	if (!place(a.colon,px(7),px(20)) || !place(a.dash,px(13),px(22))) return false;
	for (auto& icon : a.voice)
		if (!place(icon,px(30),px(22))) return false;
	if (!art.packInOrder) {
		std::sort(queue,queue+pending,[](const Region* a,const Region* b) {
			return a->h!=b->h ? a->h>b->h : a->w>b->w;
		});
		for (int i=0;i<pending;++i)
			if (!pack(*queue[i],queue[i]->w,queue[i]->h)) return false;
	}
	return true;
}

bool Bake(BYTE* data, const Atlas& a) {
	GdiPlusInit();
	GdiPlusBorrow borrow;
	if (!borrow.live) return false;
	Bitmap bitmap(a.width,a.height,4*a.width,PixelFormat32bppARGB,data);
	if (bitmap.GetLastStatus() != Ok) return false;
	Graphics g(&bitmap);
	if (g.GetLastStatus() != Ok || g.Clear(Color(0,255,255,255)) != Ok) return false;
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	g.Flush(FlushIntentionSync);
	if (!Figures(g,data,a)) return false;
	Symbols(g,a);
	if (a.art->vectorPlates) a.art->vectorPlates(g,a);
	if (!Legends(g,a)) return false;
	g.SetCompositingMode(CompositingModeSourceOver);
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	for (int phase=0;phase<2;++phase) {
		Fit(g,a.voice[phase],30,22);
		a.art->voice(g,phase);
	}
	g.Flush(FlushIntentionSync);
	return g.GetLastStatus() == Ok;
}

} // namespace

bool UploadSheet(int id, const BYTE* data, int width, int height) {
	__try {
		SurfSetTextureRGBA(id,data,width,height,1);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	int w, h;
	return SurfTryTextureSize(id,&w,&h) && w == width && h == height;
}

const Atlas* Acquire(float scale, const SuiteArt& art, bool reticle, Size canvas) {
	static Atlas a{};
	static int ids[] = {-1,-1};
	static float lastScale = 0;
	static Size lastCanvas{};
	static int epoch = -1;
	static void* surface = nullptr;
	static bool ready = false, hasReticle = false;
	const int current = SurfUiFontEpoch();
	if (surface == g_surf && epoch == current && scale == lastScale && a.art == &art
		&& canvas.w == lastCanvas.w && canvas.h == lastCanvas.h && (!reticle || hasReticle))
		return ready ? &a : nullptr;
	if (surface != g_surf) ids[0] = ids[1] = -1;
	surface = g_surf;
	epoch = current;
	lastScale = scale;
	lastCanvas = canvas;
	a.art = &art;
	hasReticle = reticle;
	ready = false;
	const auto factory = SurfFindRgbaTextureFactory();
	if (!factory.create) return nullptr;
	// Source procedural texture IDs cannot grow after their first upload.
	// Keep one per supported POT size across mode and UI resets.
	const int large = scale > 1.6f;
	a.width = large ? 2048 : 1024;
	a.height = 1024;
	if (!Pack(a,scale)) return nullptr;
	std::unique_ptr<BYTE[]> pixels(new (std::nothrow) BYTE[a.width*a.height*4]);
	if (!pixels || !Bake(pixels.get(),a)) return nullptr;
	// Source multiplies the mask RGB by the live tint. Keep cutout edges
	// white even when GDI+ rounded a low-alpha channel down.
	for (int key : {Feed,FeedWing,Dead,Biohazard,Tank,Claws}) {
		const auto r=a.marks[key];
		for (int y=0;y<r.h;++y) {
			auto p=pixels.get()+4*((r.y+y)*a.width+r.x);
			for (int x=0;x<r.w;++x,p+=4) p[0]=p[1]=p[2]=255;
		}
	}
	Finishes(pixels.get(),a,scale);
	AmmoArt(pixels.get(),a);
	ColorMark(pixels.get(),a,ArcTip,art.pointer);
	if (reticle) ColorMark(pixels.get(),a,Reticle,art.sight);
	art.pixels(pixels.get(),a,scale);
	if (ids[large] < 0) ids[large] = factory.create(factory.surface,true);
	a.id = ids[large];
	ready = a.id >= 0 && UploadSheet(a.id,pixels.get(),a.width,a.height);
	return ready ? &a : nullptr;
}
}
