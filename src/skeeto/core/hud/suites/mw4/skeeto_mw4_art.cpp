#include "hud/suites/mw4/skeeto_mw4_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_tactical.h"

namespace hud_suite::mw4_suite {
using namespace Gdiplus;
namespace {
void voice(Graphics& g, int phase) {
	// The chamfered gold insert follows the squad number badge.
	radio::facet(g,0x16130f,{{0,6},{6,0},{19,0},{23,5},{23,17},{19,22},{6,22},{0,16}});
	radio::facet(g,0xffc170,{{2,7},{7,2},{17,2},{20,6},{20,16},{17,20},{7,20},{2,15}});
	radio::mic(g,11,0x211e19);
	Pen wave(radio::ink(0xffecbb),2.2f);
	g.DrawArc(&wave,12,4,12,14,-51,102);
	if (phase) g.DrawArc(&wave,10,0,19,22,-47,94);
}

void casualty(const GlyphPainter& p) {
	// Broken identity tag with a punched suspension hole.
	Path(p,{{9,27},{24,11},{88,11},{95,18},{95,33},{66,45},{72,36},{9,55}});
	p.g.FillEllipse(&p.hole,22,21,14,14);
	Path(p,{{9,67},{46,54},{39,63},{95,44},{95,70},{80,85},{15,85},{9,79}});
	p.g.FillRectangle(&p.hole,51,69,29,6);
}

void headshot(const GlyphPainter& p) {
	Profile(p,false);
	p.g.FillRectangle(&p.ink,11,31,24,5);
	p.g.FillRectangle(&p.ink,4,24,5,19);
	p.g.FillRectangle(&p.ink,62,31,31,5);
	p.g.FillRectangle(&p.ink,55,3,5,19);
}

void sightBox(const GlyphPainter& p) {
	// Leave the weapon silhouette clear between the viewfinder corners.
	for (int x : {4,161}) for (int y : {7,83}) {
		p.g.FillRectangle(&p.ink,x,y,27,5);
		p.g.FillRectangle(&p.ink,x==4 ? x : x+22,y==7 ? y : y-12,5,17);
	}
	p.g.FillRectangle(&p.ink,83,83,26,5);
}

void gaugeTexel(const GaugeTexel& t, float& bed, float& live, float& trim) {
	// Two rails, like the two health strips. Leave a larger cut at half.
	const float d=t.x-t.cursor;
	const float half=fabsf(t.y-42);
	auto inside=[&](float distance) { return coverage(distance*t.scale); };
	bed=inside(6.6f-fabsf(d-8.6f));
	live=inside(3.1f-fabsf(d-7))*inside(half-1.4f);
	const float ticks=inside(1.2f-fabsf(d-13))*inside(3.2f-fabsf(remainderf(t.y-4.2f,8.4f)));
	trim=ticks+inside(.7f-half)*inside(5.f-fabsf(d-10));
}

float pointerX(float v) { return 5.5f+3.f*v; }
unsigned pointer(float x,float y) {
	return KeylineShade((std::max)(-4.f-x,x+1.25f*fabsf(y)-3.4f));
}

unsigned sight(float x, float y) {
	const float u=fabsf(x), v=fabsf(y);
	const float dot=(std::max)(u,v);
	const float longArm=(std::max)((std::min)(u,v)-1.f,fabsf(dot-10.7f)-4.7f);
	const float stop=(std::max)(fabsf(u-15)-.7f,v-2.1f);
	if (dot<=1.5f) return 0xfffadc;
	if (stop<0 || (longArm<0 && y>6)) return 0xffbd62;
	if (longArm<0) return 0xf9f8ee;
	if (dot<2.6f || longArm<1.15f || stop<1.f) return 0x171614;
	return 0;
}

RowArt roster[_countof(rowSizes)]{};
Equipment gear{};

// A soft shadow needs only one copy for all roster scales. Add eight rows
// above the original 192 x 52 mask for the rise across its 114 x 29 box.
void bakeShade(BYTE* data,const Atlas& a) {
	gear.shade=a.marks[RosterShade];
	MaskPixels(data,a,gear.shade,0.f,[](const MaskTexel& p,float& alpha,float&) {
		const float y=p.py-8.f+p.u*114.f*tactical::slope*52.f/29.f;
		const auto softEdge=[](float d) {
			// Approximate the three-pixel blur without a second raster pass.
			const float f=std::clamp(.5f+d/15.5f,0.f,1.f);
			return f*f*f*(f*(6*f-15)+10);
		};
		const float leftRight=softEdge((std::min)(p.px-5.f,185.f-p.px));
		const float topBottom=softEdge((std::min)(y-5.f,47.f-y));
		alpha=leftRight*topBottom*(std::min)(1.f,(192-p.x)/64.f);
	});
}

// The same layers run live only during the short selection transition.
// Blending two complete translucent plates would darken the background.
void cellLayers(const tactical::Plate& p,const Cell& c,float x,float weight) {
	p.quad(x,c.y,c.w,c.h,0x9b201e1d);
	if (weight>0) {
		p.quad(x,c.y,c.w,c.h,tactical::fade(0x75472e1c,weight));
		p.quad(x,c.y,c.w,c.h,tactical::fade(0xb4ffab47,weight),tactical::MwSelectionShade);
		p.quad(x-1,c.y-1.1f,c.w+2,3,tactical::fade(0x94ffbc61,weight),tactical::MwGlow);
	}
	p.quad(x,c.y,c.w,.65f,tactical::mixColor(0x7754524f,0xffebc393,weight));
	p.quad(x,c.y+c.h-.5f,c.w,.5f,0x99524c44);
	if (weight>0) p.quad(x+1,c.y+1.5f,1.8f,1.8f,tactical::fade(0xffffc271,weight));
}

void bakeKit(BYTE* data,const Atlas& a) {
	const float gun=tactical::right()-139;
	auto make=[&](Detail& d,Region slot,float offset,float y,float w,float h) {
		tactical::Plate p(data,a,slot,gun+offset,y,w,h);
		d={p.region(),offset,y,w,h};
		return p;
	};
	// Two equal-sized boxes can round to different pixel widths at their
	// final anchors. Keep both states of each actual slot, including the glow.
	for (const auto& c : cells) {
		auto r=a.marks[CellStart+c.slot];
		const bool across=c.h>16;
		if (across) r.w/=2;
		else r.h/=2;
		for (int active=0;active<2;++active) {
			const auto p=make(gear.beds[c.slot][active],r,c.offset-1,c.y-1.1f,c.w+2,c.h+2.1f);
			cellLayers(p,c,gun+c.offset,float(active));
			if (across) r.x+=r.w;
			else r.y+=r.h;
		}
	}

	// The ammo frame is empty in the middle. Pack just its two narrow
	// bands, then the three keys together, then the conditional details.
	const auto r=a.marks[Details];
	const int band=r.h/6, column=r.w/8;
	const float right=gun-12;
	for (int low=0;low<2;++low) {
		const float y=low ? 457.f : 404.f;
		const Region strip{r.x,r.y+low*band,r.w,band};
		const auto p=make(gear.corners[low],strip,-91,low ? y-1.6f : y,84,3);
		for (int edge=0;edge<2;++edge) {
			const float x=edge ? gun-9 : gun-91;
			p.quad(x-(edge ? 1.6f : 0),y,1.6f,.5f,muted);
			p.quad(x,y-(low ? 1.6f : 0),.5f,1.6f,muted);
		}
	}
	const auto keys=make(gear.keys,{r.x,r.y+2*band,r.w,2*band},26.7f,462.65f,83,6.7f);
	for (const auto& c : cells) {
		if (!c.quantity) continue;
		const char key=char('1'+c.slot);
		const std::string_view digit(&key,1);
		const float x=gun+c.offset+c.w*.5f;
		keys.quad(x-3.3f,462.65f,6.6f,6.7f,0xc522323a);
		keys.text(digit,6.5f,white,x-tactical::textWidth(digit,6.5f)*.5f,466);
	}
	const auto piece=[&](int first,int n=1) {
		return Region{r.x+first*column,r.y+4*band,n*column,2*band};
	};
	for (int multi=0;multi<2;++multi) {
		const auto p=make(gear.fire[multi],piece(multi*2,2),-33,448,17,7);
		p.quad(right-21,448,17,7,0x58403e38);
		for (int i=0;i<(multi ? 3 : 1);++i) p.quad(right-16,449.5f+i*1.65f,7,.65f,white);
	}
	auto tickBox=piece(4);
	tickBox.h=band;
	const auto ticks=make(gear.ticks,tickBox,-16,422,4,3.4f);
	for (int i=0;i<3;++i) ticks.quad(right-4+i*1.2f,422,.6f,3.4f,white);
	// The second half of the tick column fits one mirrored mission corner.
	gear.corner={tickBox.x,tickBox.y+band,tickBox.w,band};
	MaskPixels(data,a,gear.corner,0.f,[](const MaskTexel& t,float& alpha,float&) {
		alpha=t.u<1.f/6 || t.v<.25f ? 1.f : 0.f;
	});
	int next=5;
	for (const auto& c : cells) {
		if (!c.quantity) continue;
		const auto p=make(gear.quantity[c.slot],piece(next++),c.offset+2,c.y+c.h-7,6.5f,7);
		p.text("01",6.2f,white,gun+c.offset+2,c.y+c.h-4.1f);
	}
}

// The rail crosses a pixel column at a fractional Y. Integrate the covered
// part of the pixel, including both edges of the thin amber line at 480p.
float overlap(float center,float lo,float hi) {
	return (std::max)(0.f,(std::min)(center+.5f,hi)-(std::max)(center-.5f,lo));
}

void bakeRow(BYTE* data,const Atlas& a,int index,float pixels) {
	auto& row=roster[index];
	const Region* slot=a.marks+RowStart+3*index;
	const auto px=[pixels](float n) { return int(n*pixels+.5f); };
	row.pixels=pixels;
	const int width=px(86);
	row.lift=int(ceilf(width*tactical::slope));
	auto rail=[&](Region r,float thickness) {
		r.w=width;
		r.h=row.lift+int(ceilf(thickness));
		MaskPixels(data,a,r,0.f,[&](const MaskTexel& p,float& alpha,float&) {
			alpha=overlap(p.py+p.px*tactical::slope-row.lift,0.f,thickness);
		});
		return r;
	};
	row.health=rail(slot[0],4*pixels);
	row.accent=rail(slot[1],1.65f*pixels);

	// Shear the four corner brackets about the same pivot as the live face.
	// A narrow dark keyline covers the snapped outer edge of the portrait.
	const int w=px(47),h=px(41);
	const float rim=(std::max)(.8f,.65f*pixels), gap=(std::max)(1.2f,pixels);
	const float arm=(std::max)(2.4f,2.1f*pixels);
	row.margin=int(ceilf(gap+rim+.5f));
	row.frameLift=int(ceilf(w*tactical::slope));
	row.frame={slot[2].x,slot[2].y,w+2*row.margin,h+2*row.margin+row.frameLift};
	MaskPixels(data,a,row.frame,0.f,[&](const MaskTexel& p,float& alpha,float& luma) {
		const float x=p.px-row.margin;
		const float y=p.py-row.margin-row.frameLift+x*tactical::slope;
		const float dx=(std::min)(x,w-x), dy=(std::min)(y,h-y);
		const float out=-gap-rim, end=arm-gap;
		const float horizontal=overlap(dx,out,end)*overlap(dy,out,-gap);
		const float vertical=overlap(dx,out,-gap)*overlap(dy,-gap,end);
		alpha=(horizontal+vertical)*(223.f/255.f);
		if (dx>0 && dy>=-1.f) {
			luma=15;
			alpha=overlap(dy,-.5f,.65f);
		}
	});
}

void pixels(BYTE* data,const Atlas& a,float scale) {
	// Include the width-limited 4:3 viewport. Cap the bake at the atlas
	// allocation, then let the layout scale the complete shape above it.
	const float unit=(std::min)(tactical::scale(),2.5f*scale);
	for (int i=0;i<_countof(rowSizes);++i) bakeRow(data,a,i,unit*rowSizes[i]);
	bakeShade(data,a);
	bakeKit(data,a);
	// Matched registration marks slide away from the confirmed kill.
	MaskPixels(data,a,a.marks[Shutter],0.f,[scale](const MaskTexel& p,float& alpha,float&) {
		const float x=p.px/scale, y=p.py/scale;
		const float corner=(std::max)(fabsf(fabsf(x-39)-37)-1.1f,fabsf(y-10)-8.f);
		const float top=(std::max)(fabsf(fabsf(x-39)-30)-8.f,fabsf(y-2)-1.f);
		const float hair=(std::max)(fabsf(x-39)-22.f,fabsf(y-2)-.55f);
		const float tick=(std::max)(fabsf(fabsf(x-39)-6)-2.f,fabsf(y-6)-1.f);
		alpha=coverage(-scale*(std::min)({corner,top,hair,tick}));
	});
}

constexpr Size sizes[]={{78,20},
	{216,22},{216,16},{134,124}, {126,14},{126,11},{82,80},
	{216,22},{216,16},{134,124}, {126,14},{126,11},{82,80},
	{192,60}, {320,83},{159,102},{166,78},{159,102},{166,78}, {214,76}};
static_assert(_countof(sizes)==Details-kCommonMarkCount+1);
void marks(MarkList& list) {
	list.add(Shade,Accent);
	list.add(ArcBase,FeedWing);
	list.add(Shutter,Details);
}
}

const RowArt& Row(int index) { return roster[index]; }
const Equipment& Kit() { return gear; }

void Detail::draw(float gun) const { tactical::plate(region,gun+offset,y,w,h); }

void Equipment::background(const Cell& c,float gun,float weight) const {
	if (weight>0 && weight<1) cellLayers(tactical::Plate{},c,gun+c.offset,weight);
	else beds[c.slot][weight>=1].draw(gun);
}

const SuiteArt& Art() {
	static constexpr SuiteArt art{voice,sizes,_countof(sizes),marks,false,RosterShade,{26,84},0,0,
		L"Bahnschrift",false,nullptr,7,7,false,false,casualty,headshot,sightBox,nullptr,nullptr,
		gaugeTexel,pointerX,pointer,sight,pixels};
	return art;
}
}
