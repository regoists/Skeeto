#include "hud/suites/dead_print/skeeto_dead_print_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_glyphs.h"

namespace hud_suite::dead_print_suite {
using namespace Gdiplus;
namespace {
void deadMark(const GlyphPainter& p) {
	auto& g = p.g;
	auto& hole = p.hole;
	Pen stampPen(Color::White,16);
	stampPen.SetStartCap(LineCapSquare);
	stampPen.SetEndCap(LineCapSquare);
	g.DrawLine(&stampPen,20,16,84,80);
	g.DrawLine(&stampPen,84,16,20,80);
	g.FillRectangle(&hole,44,40,16,16);
}

void feedHead(const GlyphPainter& p) {
	auto& g = p.g;
	auto& ink = p.ink;
	auto& hole = p.hole;
	auto path = [&](std::initializer_list<Point> points, bool cut = false) { Path(p,points,cut); };
	// A woodcut skull, the bullet hole opening into a fractured crown.
	path({{14,52},{11,29},{23,15},{42,10},{39,25},{55,12},{73,18},{82,33},
		{79,58},{68,65},{66,83},{54,88},{33,86},{25,65},{14,61}});
	path({{18,41},{42,47},{37,60},{22,57}},true);
	path({{74,41},{51,47},{55,60},{70,56}},true);
	path({{46,56},{39,69},{53,69}},true);
	g.FillEllipse(&hole,37,21,19,18);
	for(int x:{36,47,58})g.FillRectangle(&hole,x,76,5,14);
	path({{6,5},{21,11},{13,18}});
	path({{71,11},{92,2},{81,16}});
	g.FillEllipse(&ink,55,2,8,7);
}

void feedWing(const GlyphPainter& p) {
	auto& g = p.g;
	auto& hole = p.hole;
	auto path = [&](std::initializer_list<Point> points, bool cut = false) { Path(p,points,cut); };
	path({{4,6},{10,2},{24,4},{35,2},{49,5},{64,3},{188,3},{188,93},
		{63,93},{45,90},{30,95},{8,92},{4,85}});
	g.SetClip(Rect(0,0,192,96));
	g.FillEllipse(&hole,-11,34,28,28);
	g.ResetClip();
	for(int y=9;y<90;y+=16)g.FillRectangle(&hole,52,y,4,9);
	for (int x:{23,33,43})g.FillRectangle(&hole,x,15,x==33 ? 6 : 3,66);
}

// Keep all fills registered, even for a single point of health.
void finish(int key, int x, int y, float u, float v, int height, float& alpha, float& luma) {
	if (key == Dots) alpha = BrushCoverage(x,y,u,v);
	if (key == Bar || key == Life || key == Track || key == Rail ||
		key == Stripes || key == Buffer) {
		const float bristle = .035f + .12f*((unsigned(x)*2654435761u)>>24)/255.f;
		const float nick = (key>=Life && fabsf(fmodf(u*4+.5f,1.f)-.5f)<.014f) ? .34f : 1.f;
		const float ink = BrushCoverage(x,y,.5f,v)*nick*
			coverage(((std::min)(v,1-v)-bristle)*height);
		if (key == Stripes || key == Buffer) alpha *= ink;
		else alpha = ink * (key == Track || key == Rail ? .28f : 1.f);
		luma = 255;
	}
}

// One engraved wing; the renderer mirrors it about the center.
void gaugeTexel(const GaugeTexel& t, float& bed, float& live, float& trim) {
	const int i=t.i, j=t.j;
	const float u=t.u, x=t.x, y=t.y, scale=t.scale;
	auto ink=[scale](float d){ return coverage(d*scale); };
	// Engraved forewing and scalloped hindwing, with a torn outer edge.
	const float top=9-7*u-3*sinf(3.14f*u);
	const float span=1-u;
	const float rib=y-top;
	const float bite=fabsf(fmodf(x+.9f*y,12.f)-6);
	const float feather=(std::min)(rib,span*10+2-.65f*bite-rib);
	const float lower=(std::min)(18+2*u-y, y-13+5*u);
	const float tail=(std::min)(lower,29-x-.8f*(y-13)-3*fabsf(sinf(x*.38f)));
	const float wing=(std::max)(feather,tail);
	const float grain=BrushCoverage(i,j,.5f,.5f);
	bed=ink(wing+1.4f);
	live=ink(wing-.6f)*grain*(1-ink(.65f-bite)*ink(rib-1.8f));
	trim=(ink(.55f-fabsf(rib-.6f))+ink(.8f-fabsf(rib-4))*ink(17-x))*grain;
}

float pointerX(float v) {
	return 3+(std::max)(0.f,13-fabsf(v*84-42))*.38f;
}

unsigned pointer(float x, float y) {
	const float d=fabsf(x)+.65f*fabsf(y)-6;
	unsigned c=KeylineShade(d);
	if (d < -1.65f) c=d<-4.35f ? 0xffffff : 0x101821;
	return c;
}

unsigned sight(float x, float y) {
	constexpr unsigned ink=0x0b141b, bone=0xfff6da, gold=0xffba36;
	const float u=fabsf(x), v=fabsf(y);
	// Engraved spearheads around a small amber lozenge.
	const float d=u+v;
	const float along=(std::max)(u,v), across=(std::min)(u,v);
	const float lance=across+.52f*fabsf(along-10.4f);
	const float notch=across+fabsf(along-15.9f)*.65f;
	if (d<1.85f || notch<1.2f) return gold;
	if (lance<2.75f) return along>10 && across<.64f ? ink : bone;
	return d<3.1f || lance<3.9f || notch<2.35f ? 0x27161a : 0;
}

// Draw the wing engraving at the same resolution as the live type. Resolve
// the mask once at bake time; no pixel loop or file access during play.
void pixels(BYTE* data, const Atlas& a, float scale) {
	static constexpr unsigned wings[] = {
#include "hud/suites/dead_print/dead_print_moth.inc"
	};
	static_assert(_countof(wings)==512*256/32);
	for (int key=Moth;key<=CardFanEdge;++key) {
		const auto r = a.marks[key];
		const float angle = key<Card ? 0.f : ((key-Card)/2)*.10472f;
		const float co=cosf(angle), si=sinf(angle);
		for (int y=0;y<r.h;++y) for (int x=0;x<r.w;++x) {
			const float dx=x+.5f-r.w*.5f, dy=y+.5f-r.h*.5f;
			const unsigned grain = (x*7919u+y*51347u)*2246822519u;
			float alpha=0;
			if (key==Moth) {
				int hits=0;
				for (int j=0;j<4;++j) {
					const int sy=(y*4+j)*256/(4*r.h);
					for (int i=0;i<4;++i) {
						const int sx=(x*4+i)*512/(4*r.w);
						hits+=(wings[16*sy+sx/32]>>(sx%32))&1u;
					}
				}
				alpha=hits/16.f;
			} else if (key==Sun || key==Rays) {
				const float radius=sqrtf(dx*dx+dy*dy)/scale;
				if (key==Sun) {
					alpha=coverage((47-radius)*scale)+coverage((1.f-fabsf(radius-50))*scale);
				} else {
					const float phase=atan2f(dy,dx)*24.f/3.14159265f;
					const float ray=roundf(phase);
					const float length=int(ray)%3 ? 61.f : 71.f;
					const float side=(length-radius)*.125f-7.f*fabsf(phase-ray);
					alpha=coverage((std::min)(side,radius-53)*scale);
				}
			} else {
				const float u=fabsf(dx*co+dy*si)/scale, v=fabsf(dy*co-dx*si)/scale;
				const float edge=(std::min)((std::min)(31-u,46-v),72-u-v);
				const float pip=fabsf(u-23)+fabsf(v-38);
				alpha=(key-Card)%2 ? coverage((1.f-fabsf(edge-2))*scale)
					+coverage((3.f-pip)*scale) : coverage(edge*scale);
			}
			if ((grain>>24)<9) alpha*=.65f;
			BYTE* pixel=data+4*((r.y+y)*a.width+r.x+x);
			pixel[0]=pixel[1]=pixel[2]=255;
			pixel[3]=BYTE((std::min)(1.f,alpha)*255+.5f);
		}
	}
}

constexpr Size kSizes[] = {{168,84},{104,104},{144,144},{84,108},{84,108},{84,108},{84,108},{84,108},{84,108}};
static_assert(_countof(kSizes) == CardFanEdge-Moth+1);

void marks(MarkList& list) {
	list.add(Shade,Relax);
	list.add(Speed,FeedWing);
	list.add(Moth,CardFanEdge);
}
} // namespace

static void voice(Graphics& g, int phase) {
	// A ragged paper ticket with a stamped grille and red registration marks.
	radio::facet(g,0x1f1611,{{1,3},{23,0},{21,20},{0,22}});
	radio::facet(g,0xffedc8,{{2,4},{11,2},{12,3},{22,1},{20,18},{14,20},{13,19},{1,21},{3,15},{1,14}});
	radio::mic(g,11,0x211912);
	SolidBrush paper(radio::ink(0xffedc8));
	for (int y : {6,9}) g.FillRectangle(&paper,8,y,4,1);
	radio::facet(g,0xff5032,{{18,7},{27,2},{28,6},{18,9}});
	radio::facet(g,0xff5032,{{18,11},{29,phase ? 9 : 11},{29,15},{18,13}});
	if (phase) radio::facet(g,0xff5032,{{18,15},{26,17},{24,20},{18,16}});
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,kSizes,_countof(kSizes),marks,false,-1,{56,22},174,246,
		L"Impact",false,nullptr,7,7,true,false,deadMark,feedHead,feedWing,nullptr,finish,
		gaugeTexel,pointerX,pointer,sight,pixels};
	return art;
}
}
