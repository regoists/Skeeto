#include "panels/art/skeeto_panel_illustration.h"
#include "panels/skeeto_panel_atlas.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/ammo/skeeto_overlay_window.h"

#include <memory>

namespace panel_ui::atlas {
namespace {
using namespace Gdiplus;
using panel_art::Motif;
using hud_art::Ink;
constexpr unsigned white = 0xffffff;

// Draw the end caps only once. A long bar can stretch its centre without
// turning a small chamfer into a huge diagonal.
void Buoy(Ink p) {
	p.poly(white, {{0,22},{22,0},{182,0},{192,10},{192,74},{170,96},{10,96},{0,86}});
}
void Cut(Ink p) {
	p.poly(white, {{34,0},{192,0},{158,96},{0,96}});
}
void Petal(Ink p) {
	GraphicsPath path;
	path.AddBezier(0,96, 0,21, 18,0, 68,0);
	path.AddLine(68,0,192,0);
	path.AddBezier(192,0, 192,75, 174,96, 124,96);
	path.CloseFigure();
	SolidBrush b(hud_art::pigment(white));
	p.g.FillPath(&b,&path);
}

struct InkSet {
	void (*paint)(Graphics&,Motif);
	void (*shape)(Ink);
};
constexpr InkSet sets[] = {
	{panel_art::Tide, Buoy}, {panel_art::Beat, Cut}, {panel_art::Tsuki, Petal}
};
static_assert(_countof(sets) == int(PanelTheme::Count)-1);

BYTE* Pixel(BYTE* data, Tile r, int x, int y) {
	return data + 4*((r.y+y)*Width+r.x+x);
}

float Smooth(float v) { return v*v*(3.f-2.f*v); }

// Alpha-weighted box filter. The Surface sampler can pick a single texel at
// small sizes. Integrate fine linework in the atlas instead of aliasing it.
void Reduce(BYTE* data, Tile source, Tile dst) {
	const int n = source.w / dst.w;
	for (int y=0; y<dst.h; ++y) for (int x=0; x<dst.w; ++x) {
		int a=0, rgb[3]{};
		for (int j=0; j<n; ++j) {
			const auto* src=Pixel(data,source,x*n,y*n+j);
			for (int i=0; i<n; ++i,src+=4) {
				a+=src[3];
				for (int c=0; c<3; ++c) rgb[c]+=src[c]*src[3];
			}
		}
		if (!a) continue;
		auto* out=Pixel(data,dst,x,y);
		for (int c=0; c<3; ++c) out[c]=BYTE((rgb[c]+a/2)/a);
		out[3]=BYTE((a+n*n/2)/(n*n));
	}
}

void Finish(BYTE* data) {
	for (int x=0; x<245; ++x) {
		const float alpha=Smooth(x/245.f);
		for (int y=0; y<Banner.h; ++y) {
			auto* p=Pixel(data,Banner,x,y);
			p[3]=BYTE(alpha*p[3]+.5f);
		}
	}
	Reduce(data,Banner,SmallBanner);
	Reduce(data,Crest,SmallCrest);
	Reduce(data,Fleck,SmallFleck);
	for (auto tile : {Cap48,Cap32,Cap24,Cap12}) Reduce(data,Slab,tile);
	auto mask=[&](Tile tile, auto opacity) {
		for (int y=0; y<tile.h; ++y) {
			const float v=y/float(tile.h-1);
			auto* p=Pixel(data,tile,0,y);
			for (int x=0; x<tile.w; ++x,p+=4) {
				p[0]=p[1]=p[2]=255;
				p[3]=BYTE(opacity(x/float(tile.w-1),v)*255.f+.5f);
			}
		}
	};
	mask(Fade,[](float u,float) { return 1.f-Smooth(u); });
	mask(Field,[](float u,float v) { return (1.f-v)*(1.f-v)*(1.f-Smooth(u)); });
	mask(Flare,[](float u,float v) {
		const float r=(2*u-1)*(2*u-1)+(2*v-1)*(2*v-1);
		const float f=(std::max)(0.f,1.f-r);
		return f*f*f;
	});
}

bool Rasterize(const InkSet& ink, BYTE* data) {
	XhairGdiplusInit();
	XhairGdiBorrow borrow;
	if (!borrow.live) return false;
	Bitmap bitmap(Width,Height,Width*4,PixelFormat32bppARGB,data);
	if (bitmap.GetLastStatus()!=Ok) return false;
	Graphics g(&bitmap);
	if (g.GetLastStatus()!=Ok || g.Clear(Color(0,255,255,255))!=Ok) return false;
	g.SetSmoothingMode(SmoothingModeAntiAlias);
	g.SetPixelOffsetMode(PixelOffsetModeHalf);
	auto draw=[&](Tile tile, auto paint) {
		const auto state=g.Save();
		g.TranslateTransform(float(tile.x),float(tile.y));
		g.SetClip(Rect(0,0,tile.w,tile.h));
		paint();
		g.Restore(state);
	};
	draw(Banner,[&]{ ink.paint(g,Motif::Banner); });
	draw(Crest,[&]{ ink.paint(g,Motif::Crest); });
	draw(Fleck,[&]{ ink.paint(g,Motif::Fleck); });
	draw(Slab,[&]{ ink.shape({g}); });
	draw(Spark,[&]{ Ink{g}.star(12,12,12,white); });
	g.Flush(FlushIntentionSync);
	return g.GetLastStatus()==Ok;
}

bool Upload(int id, const BYTE* data) {
	__try {
		SurfSetTextureRGBA(id,data,Width,Height,1);
	} __except(EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	int w=0,h=0;
	return SurfTryTextureSize(id,&w,&h) && w==Width && h==Height;
}

struct Entry {
	void* surface = nullptr;
	int epoch = -1;
	int id = -1;
	bool ready = false;
};
} // namespace

int Texture(PanelTheme theme, bool quiet) {
	if (theme==PanelTheme::Classic || !g_surf) return -1;
	static Entry cache[_countof(sets)];
	const int index=int(theme)-1;
	auto& entry=cache[index];
	const int epoch=SurfUiFontEpoch();
	if (entry.surface==g_surf && entry.epoch==epoch) return entry.ready ? entry.id : -1;
	// Chapter transition Paint may only use already prepared assets.
	if (quiet) return -1;
	if (entry.surface!=g_surf) entry={};
	entry.surface=g_surf;
	entry.epoch=epoch;
	entry.ready=false;
	const auto factory=SurfFindRgbaTextureFactory();
	if (!factory.create) return -1;
	std::unique_ptr<BYTE[]> pixels(new(std::nothrow) BYTE[Width*Height*4]);
	if (!pixels || !Rasterize(sets[index],pixels.get())) return -1;
	Finish(pixels.get());
	if (entry.id<0) entry.id=factory.create(factory.surface,true);
	entry.ready=entry.id>=0 && Upload(entry.id,pixels.get());
	return entry.ready ? entry.id : -1;
}
}

void panel_ui::Warm(PanelTheme theme) {
	atlas::Texture(theme,false);
}
