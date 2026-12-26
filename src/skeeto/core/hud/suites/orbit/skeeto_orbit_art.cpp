#include "hud/suites/orbit/skeeto_orbit_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_suite_glyphs.h"

namespace hud_suite::orbit_suite {
using namespace Gdiplus;
namespace {
void deadMark(const GlyphPainter& p) {
	auto& g = p.g;
	Pen cross(Color::White,11);
	cross.SetStartCap(LineCapRound);
	cross.SetEndCap(LineCapRound);
	g.DrawLine(&cross,24,20,80,76);
	g.DrawLine(&cross,80,20,24,76);
}

void feedHead(const GlyphPainter& p) {
	auto& g = p.g;
	auto& ink = p.ink;
	auto& hole = p.hole;
	auto& line = p.line;
	Profile(p,false);
	g.FillEllipse(&ink,53,29,9,9);
	g.DrawArc(&line,28,4,59,59,192,148);
	g.FillRectangle(&hole,25,72,35,7);
}

void feedWing(const GlyphPainter& p) {
	auto& g = p.g;
	auto& ink = p.ink;
	Pen ring(Color::White,5),fine(Color::White,2);
	g.DrawArc(&ring,98,5,86,86,-83,206);
	g.DrawArc(&fine,98,5,86,86,145,108);
	g.DrawArc(&fine,94,1,94,94,-42,89);
	g.DrawLine(&fine,5,48,91,48);
	g.FillEllipse(&ink,94,41,14,14);
}

void gaugeTexel(const GaugeTexel& t, float& bed, float& live, float& trim) {
	const float x=t.x, y=t.y, scale=t.scale;
	auto ink=[scale](float d){ return coverage(d*scale); };
	const float dx=x+38, dy=y-48;
	const float r=sqrtf(dx*dx+dy*dy);
	const float angle=atan2f(dy,dx);
	// Finish both ends with circular caps, not a clipped annulus.
	const float delta=fabsf(dy)>44 ? MarkRadius(dx-sqrtf(66*66-44*44),fabsf(dy)-44) : fabsf(r-66);
	const float ticks=fabsf(angle*12.f-roundf(angle*12.f))*6;
	const float tick=ink(.72f-ticks)*ink(2-fabsf(r-73));
	const float axis=ink(1-fabsf(dy))*ink(4-fabsf(r-74));
	const float end=ink((.665f-fabsf(angle))*r);
	bed=ink(4-delta)+.55f*ink(10-fabsf(r-69))*end;
	live=ink(2.1f-delta)+.45f*expf(-.085f*delta*delta);
	trim=end*((std::max)(axis,tick)+.65f*ink(.6f-fabsf(r-59)));
}

float pointerX(float v) {
	const float dy=std::clamp((v-.5f)*96,-44.f,44.f);
	return sqrtf(66*66-dy*dy)-38;
}

unsigned pointer(float x, float y) {
	const float d=MarkRadius(x,y)-4.3f;
	unsigned c=KeylineShade(d);
	if (d < -1.35f) c=d<-3 ? 0xffffff : 0x101821;
	return c;
}

unsigned sight(float x, float y) {
	constexpr unsigned ink=0x0b141b, bone=0xfff6da, gold=0xffba36;
	const float u=fabsf(x), v=fabsf(y);
	const float r=MarkRadius(x,y);
	// Split orbital track, radial range indices and paired satellites.
	const float node=MarkRadius(u-10.1f,v-5.4f);
	const float ring=(std::max)(fabsf(r-11.5f)-.85f,3.6f-(std::min)(u,v));
	const float axis=(std::max)((std::min)(u,v)-.8f,fabsf((std::max)(u,v)-9.9f)-3.2f);
	if (r<1.42f || axis<0) return 0xf0ffff;
	if (x*y<0 && node<2.75f) return node<1.52f ? gold : ink;
	if (ring<0) return 0x3eebff;
	return r<2.5f || (std::min)(ring,axis)<1 ? ink : 0;
}

// Static optical layers. The live gauges reveal slices of these masks without
// tessellating curves or drawing individual ticks on the game thread.
void pixels(BYTE* data, const Atlas& a, float scale) {
	for (int key=OrbitDial;key<=FeedNode;++key) {
		const auto r=a.marks[key];
		const auto size=MarkSize(*a.art,key);
		for (int j=0;j<r.h;++j) {
			BYTE* p=data+4*((r.y+j)*a.width+r.x);
			for (int i=0;i<r.w;++i,p+=4) {
				const float x=((i+.5f)/r.w-.5f)*size.w, y=((j+.5f)/r.h-.5f)*size.h;
				auto edge=[&](float d) { return coverage(d*scale); };
				auto line=[&](float d,float w) { return edge(w*.5f-fabsf(d)); };
				float v=0;
				if (key==FeedNode) {
					const float radius=sqrtf(x*x+y*y);
					v=(std::max)(edge(3.7f-radius),line(radius-6.8f,1.3f));
				} else if (key==OrbitMeter) {
					const int step=int((x+18)/4);
					v=line(x+16-4*step,2.65f)*line(y,4+step*1.15f);
				} else if (key==OrbitFrame) {
					// Open frame around the portrait. Break the outer rim at its
					// midpoint to leave room for three short registration marks.
					const float t=fabsf(y);
					const float rim=(std::max)({x-34,t-30,.7071f*(x+t-56)});
					v=(std::max)({line(rim,2.2f)*edge(t-11)*edge(x+8),
						line(rim+3.2f,1.f)*edge(x-20)*edge(t-13)*.54f,
						line(x-35,6)*line(t,2.6f),
						line(x-34,4)*line(t-6,2)*.78f,
						line(t-30,1.6f)*edge(-x-18)*edge(x+29)});
				} else if (key==OrbitHeart) {
					const float u=fabsf(x), t=fabsf(y);
					const float cross=edge((std::min)(7-(std::max)(u,t),2.1f-(std::min)(u,t)));
					const float inset=fabsf(u-14)+t;
					v=(std::max)({cross,line(inset-10,1.3f)*edge(u-14)*.82f,
						line(y,1.4f)*edge(u-29)*(58-u)/29});
				} else if (key==OrbitRail) {
					const float u=x+109+.56f*y;
					const float inset=MarkPhase(u,21.8f);
					const float cell=edge(u)*edge(218-u)*edge(inset-1.65f);
					v=cell*line(y,8)*std::clamp(1.f-.085f*(y+1),.62f,1.f);
				} else if (key==OrbitLogo) {
					// A suspended planet with an inclined, partially occulted orbit.
					const float u=.91f*x-.415f*y, t=.415f*x+.91f*y;
					const float planet=sqrtf(x*x+y*y);
					const float orbit=sqrtf(u*u+13*t*t);
					v=(std::max)({line(planet-21,2.6f)*edge(fabsf(t-6)-3),
						edge(15-planet)*edge(fabsf(t-8)-3),
						line(orbit-38,5)*edge((std::max)(t,planet-22)),
						edge(3.6f-MarkRadius(x-18,y+21))});
				} else if (key==OrbitWing || key==OrbitScale) {
					const float u=x/236+.5f;
					const float d=y-9+21*u*u;
					const float width=10-5*u;
					if (key==OrbitWing) {
						const float notch=MarkPhase(x+118+.4f*d+24.f,23.6f);
						v=line(d,width)*edge(notch-1.7f)*edge(227-x-118-d*1.35f)
							*std::clamp(1.f-.6f*d/width,.68f,1.f);
					} else {
						const float tick=MarkPhase(x+118,5.9f);
						v=(std::max)({line(d-width*.5f-4,1.35f)*.88f,
							line(d+width*.5f+4,1.2f)*.45f,
							line(tick-1,1.25f)*line(d+width*.5f+7,4)*.72f});
					}
				} else {
					const float radius=sqrtf(x*x+y*y);
					// The dial and charge masks cover entire squares but only
					// narrow bands need angles. Test the antialiased coverage,
					// so even fractional edge pixels keep their original phase.
					auto degrees=[&] { return atan2f(fabsf(x),-y)*57.29578f; };
					if (key==OrbitSocket) {
						v=line(radius-28,1.5f)*.58f;
						const float rim=line(radius-31,3);
						if (rim>0) v=(std::max)(v,rim*edge(28-fabsf(degrees()-90)));
					} else if (key==OrbitCharge) {
						const float arc=line(radius-85,8);
						if (arc>0) {
							const float deg=degrees();
							v=arc*std::clamp(1.f-.09f*(radius-84),.64f,1.f)
								*edge(147-deg)*edge(4.25f-fabsf(MarkPhase(deg+5,10)-5));
						}
					} else {
						v=(std::max)(line(radius-75,1.3f)*.55f,line(radius-92,1.3f)*.62f);
						const float arc=line(radius-85,2.5f), inner=line(radius-69,2);
						if (arc>0) v=(std::max)(v,arc*edge(degrees()-156));
						if (inner>0) v=(std::max)(v,inner*edge(17-fabsf(degrees()-90)));
						if (line(radius-98,8)>0) { // longest tick spans radii 94..102
							const float deg=degrees();
							const float step=fabsf(MarkPhase(deg+1.5f,3)-1.5f);
							const float len=MarkPhase(deg+1.5f,15)<3 ? 8.f : 3.5f;
							v=(std::max)(v,edge(.48f-step)*line(radius-94-len/2,len)*edge(151-deg));
						}
					}
				}
				// GDI+ can clear transparent pixels to black. Surface multiplies
				// RGB by the draw color, so each tintable mask needs white texels.
				p[0]=p[1]=p[2]=255;
				p[3]=BYTE(255*v+.5f);
			}
		}
	}
}

constexpr Size kSizes[] = {{206,206},{206,206},{236,34},{236,34},{66,66},{76,66},{218,10},{78,62},{116,24},{36,14},{16,16}};
static_assert(_countof(kSizes) == FeedNode-OrbitDial+1);

void marks(MarkList& list) {
	list.add(Shade,Relax);
	list.add(Speed,Accent);
	list.add(ArcBase,FeedWing);
	list.add(OrbitDial,FeedNode);
}
} // namespace

static void voice(Graphics& g, int phase) {
	SolidBrush disc(radio::ink(0x071831));
	g.FillEllipse(&disc,5,1,20,20);
	Pen ring(radio::ink(0x53edff),1.8f);
	for (int angle : {-43,137}) {
		g.DrawArc(&ring,6,2,18,18,angle,86);
		if (phase) g.DrawArc(&ring,2,-2,26,26,angle+13,60);
	}
	radio::mic(g,15,0xf3fcff);
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,kSizes,_countof(kSizes),marks,false,-1,{46,96},0,0,
		L"Bahnschrift",false,nullptr,7,7,false,false,deadMark,feedHead,feedWing,nullptr,nullptr,
		gaugeTexel,pointerX,pointer,sight,pixels};
	return art;
}
}
