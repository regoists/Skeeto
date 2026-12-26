#include "hud/suites/bf6/skeeto_bf6_suite.h"
#include "hud/suites/common/skeeto_suite_voice_art.h"
#include "hud/suites/common/skeeto_tactical.h"

namespace hud_suite::bf6_suite {
namespace {
namespace kit = tactical;
constexpr int firstPanel = HealthCross+1, panelCount = 2*2+3*3;
Region panels[panelCount]{};
Region crossMask{};
constexpr float crossY=selfTop+5.25f;

void marks(MarkList& list) {
	list.add(Shade,Accent);
	list.add(ArcBase,firstPanel+panelCount-1);
}

// Each gun has a resting and selected panel. The last three slots also
// need an empty panel with a dim key and a dash in place of the item.
constexpr int panelIndex(int i) { return i<2 ? i*2 : 4+(i-2)*3; }
SlotBounds bounds(int i) {
	constexpr float lowerY=480-21-16, upperY=lowerY-3.5f-31;
	const float right=kit::right()-14;
	if (i==0) return {right-120,upperY,120,31};
	if (i==1) return {right-113,lowerY,113,16};
	return {right-120-8-85+30*(i-2),upperY+15.5f-12,25,24};
}

void key(const kit::Plate& p,int slot,DWORD color,float x,float y) {
	const char digit=char('1'+slot);
	const std::string_view value(&digit,1);
	p.quad(x-3.3f,y-3.35f,6.6f,6.7f,0xc522323a);
	p.text(value,6.5f,color,x-kit::textWidth(value,6.5f)/2,y);
}

void bracket(const kit::Plate& p,float edge,float top,float height,bool left,DWORD color) {
	const float x=edge+(left ? .4f : -.4f), y=top+.4f;
	const float extent=height-.8f, vertical=extent/2-1.6f;
	constexpr float thick=.65f;
	p.quad(x-(left ? 0.f : 4.2f),y,4.2f,thick,color);
	p.quad(x-(left ? 0.f : 4.2f),y+extent-thick,4.2f,thick,color);
	p.quad(x-thick/2,y,thick,vertical,color);
	p.quad(x-thick/2,y+extent-vertical,thick,vertical,color);
}

void decorate(const kit::Plate& p,const SlotBounds& box,int i,bool occupied,float weight) {
	constexpr DWORD pane=0x90101920, activePane=0xb7101920, slotText=0xffedf8fc, secondaryText=0xffbacdd5;
	const auto [left,top,width,height]=box;
	const float cy=top+height/2;
	p.quad(left,top,width,height,kit::mixColor(occupied ? pane : 0x4e10191e,activePane,weight));
	if (i<2) {
		key(p,i,kit::mixColor(secondaryText,slotText,weight),left+5.5f,cy);
		if (weight>0) {
			const DWORD edge=kit::fade(0xffadc0cd,weight);
			bracket(p,left,top,height,true,edge);
			bracket(p,left+width,top,height,false,edge);
			p.quad(left+.1f,cy-1.25f,.9f,2.5f,kit::fade(0xffb2c9d4,weight));
		}
		return;
	}
	const float center=left+width/2;
	if (occupied) {
		const float x=left+22.7f-kit::textWidth("1",7.4f),y=top+4.5f;
		p.text("1",7.4f,0xb30a1116,x+.35f,y+.55f);
		p.text("1",7.4f,slotText,x,y);
	} else p.quad(center-1.65f,cy-.24f,3.3f,.48f,0x8ab1c3ca);
	if (weight>0) p.quad(left+1,top+23.25f,23,.75f,kit::fade(0xffb2c9d4,weight));
	key(p,i,occupied ? secondaryText : 0x8ab1c3ca,center,top+28);
}

// The weapon bracket may round out by one pixel at the smallest scales.
// Item keys hang below their slot; keep both inside the sampled region.
constexpr float padding=1.5f;
float panelHeight(const SlotBounds& box,int i) {
	return (i<2 ? box.height : 28.f+3.35f)+padding;
}

void bakePanels(BYTE* data,const Atlas& a) {
	kit::Plate cross(data,a,a.marks[HealthCross],15,crossY-2.7f,5.4f,5.4f);
	cross.quad(15,crossY-.74f,5.4f,1.48f,0xffffffff);
	cross.quad(16.96f,crossY-2.7f,1.48f,5.4f,0xffffffff);
	crossMask=cross.region();
	for (int i=0;i<5;++i) {
		const auto box=bounds(i);
		for (int state=0;state<(i<2 ? 2 : 3);++state) {
			const int n=panelIndex(i)+state;
			kit::Plate p(data,a,a.marks[firstPanel+n],box.left,box.top,box.width+padding,panelHeight(box,i));
			decorate(p,box,i,state!=2,state==1 ? 1.f : 0.f);
			panels[n]=p.region();
		}
	}
}

// The squad's green radio has a fixed push-to-talk icon. Only the two
// transmission bars change between frames.
void voice(Gdiplus::Graphics& g,int phase) {
	radio::facet(g,0x16252c,{{1,1},{24,1},{29,6},{29,21},{6,21},{1,16}});
	Gdiplus::SolidBrush led(radio::ink(0xb0fc90));
	radio::mic(g,10,0xe7ffd9);
	g.FillRectangle(&led,18,phase ? 5 : 8,3,phase ? 12 : 6);
	g.FillRectangle(&led,23,phase ? 7 : 4,3,phase ? 8 : 14);
}

void skull(const GlyphPainter& p) {
	Path(p,{{10,20},{30,5},{66,5},{86,20},{86,56},{68,69},{68,85},{28,85},
		{28,69},{10,56}});
	Path(p,{{20,31},{43,39},{41,53},{24,50}},true);
	Path(p,{{76,31},{53,39},{55,53},{72,50}},true);
	Path(p,{{48,49},{56,63},{40,63}},true);
	for (int x : {36,46,56}) p.g.FillRectangle(&p.hole,x,74,4,12);
}

void headshot(const GlyphPainter& p) {
	p.g.SetCompositingMode(Gdiplus::CompositingModeSourceCopy);
	Profile(p,false);
	p.g.FillEllipse(&p.hole,32,8,51,51);
	p.g.DrawEllipse(&p.line,39,15,37,37);
	p.g.FillRectangle(&p.ink,55,2,5,21);
	p.g.FillRectangle(&p.ink,69,31,22,5);
	p.g.FillEllipse(&p.ink,53,29,9,9);
	p.g.SetCompositingMode(Gdiplus::CompositingModeSourceOver);
}

// A split bracket echoes the selected weapon slot. Mirror across the
// announcement so the tips point inwards on both sides.
void wing(const GlyphPainter& p) {
	Path(p,{{187,4},{187,11},{159,11},{159,39},{153,39},{153,4}});
	Path(p,{{187,92},{187,85},{159,85},{159,57},{153,57},{153,92}});
	p.g.FillRectangle(&p.ink,7,46,143,4);
	p.g.FillRectangle(&p.ink,154,43,14,10);
}

float cursorX(float v) {
	const float t=2*v-1;
	return 14.f-9*t*t;
}
void graduations(const GaugeTexel& t,float& bed,float& live,float& trim) {
	const float offset=t.x-t.cursor;
	const float edge=fabsf(remainderf(t.y-3.5f,7.f));
	bed=coverage((4.f-fabsf(offset))*t.scale);
	live=coverage((2.6f-fabsf(offset))*t.scale)*coverage((2.9f-edge)*t.scale);
	trim=coverage((.85f-fabsf(offset-6.f))*t.scale);
}

unsigned pointer(float x,float y) {
	return KeylineShade((std::max)(fabsf(y)-1.4f,fabsf(x)-5.f));
}
unsigned sight(float x,float y) {
	// A fine center dot and keyline stay legible even on a white wall.
	const float u=fabsf(x), v=fabsf(y);
	const float along=(std::max)(u,v), across=(std::min)(u,v);
	if (along<=1.5f) return 0xf6fbff;
	if (along<=2.5f) return 0x101920;
	if (across<=1.4f && along>=7 && along<=18) return 0xf6fbff;
	if (across<=2.6f && along>=5.8f && along<=19.2f) return 0x101920;
	return 0;
}
void pixels(BYTE* data,const Atlas& a,float) {
	const auto r=a.marks[Objective];
	MaskPixels(data,a,r,0.f,[&](const MaskTexel& t,float& alpha,float&) {
		const float distance=fabsf(t.px-r.w*.5f)+fabsf(t.py-r.h*.5f);
		alpha=coverage((std::max)(r.w*.11f-distance,r.w*.0625f-fabsf(distance-r.w*.39f)));
	});
	bakePanels(data,a);
}
}

void healthCross(DWORD color) {
	kit::plate(crossMask,15,crossY-2.7f,5.4f,5.4f,color);
}

SlotBounds equipmentPanel(int i,bool occupied) {
	const auto box=bounds(i);
	const float weight=kit::weight(i);
	if (weight==0 || (occupied && weight==1)) {
		const int state=!occupied ? 2 : weight==1 ? 1 : 0;
		kit::plate(panels[panelIndex(i)+state],box.left,box.top,box.width+padding,panelHeight(box,i));
	} else {
		// Retain the original colour interpolation throughout the 125 ms
		// transition, including a disappearing item still fading out.
		decorate(kit::Plate{},box,i,occupied,weight);
	}
	return box;
}

const SuiteArt& Art() {
	// Reserve up to 2.5 tactical units per suite unit, plus pixel rounding.
	static constexpr Size primary{310,87},secondary{292,49},item{71,86};
	static constexpr Size sizes[]={{26,26},{17,17},primary,primary,secondary,secondary,
		item,item,item, item,item,item, item,item,item};
	static_assert(_countof(sizes)==2+panelCount && firstPanel+panelCount<=kMaxMarks);
	static constexpr SuiteArt art{voice,sizes,_countof(sizes),marks,false,-1,{24,84},0,0,
		L"Bahnschrift",true,nullptr,7,7,false,false,skull,headshot,wing,nullptr,nullptr,
		graduations,cursorX,pointer,sight,pixels};
	return art;
}
}
