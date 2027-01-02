#include "hud/interaction/skeeto_interaction_draw.h"
#include "hud/interaction/skeeto_progress_atlas.h"
#include "hud/shared/skeeto_hud_text_fit.h"
#include "hud/satellite/skeeto_hud.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "hud/shared/skeeto_hud_layout.h"
#include "shared/skeeto_animation_clock.h"
#include "shared/ui_ids/hud_status.generated.h"

namespace interaction_hud {
namespace {
using namespace hud_suite::progress;
constexpr unsigned white=0xffffff;
COLORREF color(unsigned rgb) { return RGB(rgb>>16,rgb>>8,rgb); }

struct Panel {
	const Sheet& sheet;
	const Strip& row;
	const Layout& layout;
	int x,y;

	bool stamp(Region tile,int dx,int dy,unsigned ink=white,int alpha=255,bool mirror=false) const {
		if(!tile.w || !tile.h || !alpha) return true;
		const float u0=(tile.x-.5f)/(sheet.w-1),u1=(tile.x+tile.w-.5f)/(sheet.w-1);
		const float v0=(tile.y-.5f)/(sheet.h-1),v1=(tile.y+tile.h-.5f)/(sheet.h-1);
		SurfColor(ink>>16,(ink>>8)&255,ink&255,alpha);
		return SurfDrawTexturedUv(x+dx,y+dy,x+dx+tile.w,y+dy+tile.h,sheet.id,
			mirror ? u1:u0,v0,mirror ? u0:u1,v1);
	}

	// The live crop and its destination share rounded pixel edges.
	void window(int left,int top,int right,int bottom) const {
		if(right>left && bottom>top)
			stamp({row.fill.x+left,row.fill.y+top,right-left,bottom-top},left,top);
	}

	void advance(float fraction,bool compact) const {
		const auto& rail=layout.rail;
		const int a=row.px(rail.start), b=row.px(rail.end);
		const int w=row.fill.w,h=row.fill.h;
		const int step=int((b-a)*fraction+.5f);
		const auto& art=*sheet.art;
		const auto elapsed=SkeetoAnimationMs()%art.periodMs;
		Motion m{compact,rail.start+int((rail.end-rail.start)*fraction+.5f),rail.axis,
			fraction,float(elapsed)/art.periodMs};
		switch(rail.path) {
		case Path::Across:
			window(a,0,a+step,h);
			break;
		case Path::Wings: {
			const int mid=(a+b)/2;
			const int right=int((b-mid)*fraction+.5f);
			window(mid-(step-right),0,mid+right,h);
			m.x=rail.end-int((rail.end-rail.start)*.5f*(1-fraction)+.5f);
			break;
		}
		case Path::Up:
			window(0,b-step,w,b);
			m.x=rail.axis;
			m.y=rail.end-int((rail.end-rail.start)*fraction+.5f);
			break;
		case Path::Orbit: {
			// A round dial sweeps clockwise. Each half can be revealed by
			// one vertical crop if the edge follows the cosine of the angle.
			const float angle=fraction*6.2831853f;
			const float radius=(rail.end-rail.start)*.5f;
			const int mid=row.px(rail.axis);
			const float sweep=.5f-.5f*cosf(angle);
			const int cut=a+int((b-a)*sweep+.5f);
			window(0,cut,mid,fraction>.5f ? b:cut);
			window(mid,a,w,fraction>.5f ? b:cut);
			m.x=rail.axis+int(std::round(radius*sinf(angle)));
			m.y=rail.start+int((rail.end-rail.start)*sweep+.5f);
			break;
		}
		}
		const auto lights=art.motion(m);
		for(const auto& light : {lights.first,lights.second}) {
			if(light.alpha<=0) continue;
			stamp(row.marker,row.px(light.x)-row.marker.w/2,row.px(light.y)-row.marker.h/2,
				white,light.alpha,light.mirror);
		}
	}

	void countdown(float seconds) const {
		const int value=int(std::clamp(seconds,0.f,99.9f)*10+.5f);
		const int h=row.digits[0].h,w=row.digits[0].w;
		const int dot=(std::max)(2,(h+3)/6), gap=(std::max)(1,h/12);
		const int line=row.px(layout.timeY)-h/2;
		const int width=(value>=100 ? 3:2)*w+dot+3*gap+row.seconds.w;
		int dest=row.px(layout.timeX)-width/2;
		const unsigned ink=layout.digits;
		auto number=[&](int d) {
			stamp(row.digits[d],dest,line,ink);
			dest+=w;
		};
		if(value>=100) number(value/100);
		number(value/10%10);
		dest+=gap;
		SurfColor(ink>>16,(ink>>8)&255,ink&255,255);
		SurfFill(x+dest,y+line+h-dot,x+dest+dot,y+line+h);
		dest+=dot+gap;
		number(value%10);
		stamp(row.seconds,dest+gap,line+h-row.seconds.h,ink);
	}

	bool draw(float fraction,float seconds,bool compact) const {
		if(!stamp(row.ground,0,0)) return false;
		advance(fraction,compact);
		countdown(seconds);
		return true;
	}
};
}

bool DrawPersonal(HudSuite style,bool attached,int sw,int sh,float fraction,float seconds,
	const wchar_t* title,const MapPrompt* prompt) {
	if(style==HudSuite::Off || SurfUiFontsHeld()) return false;
	const float scale=attached ? std::clamp((std::min)(sw/1500.f,sh/1024.f),.65f,2.25f)
		: (std::max)(.5f,HudScalePx(100,g_interactHudScale)*.01f);
	const auto* sheet=ProgressSheet(style,false,scale);
	if(!sheet) return false;
	const Strip& row=sheet->strips[0];
	const Layout& layout=sheet->art->local;
	const int w=row.ground.w,h=row.ground.h;
	if(w>sw || h>sh) return false;
	int x=0,y=0;
	if(attached) {
		x=(sw-w)/2;
		y=(std::min)(sh-h,sh/2+row.px(117));
	} else {
		HudFinalizePos(&g_optInteractHudAbs,&g_interactHudOffX,&g_interactHudOffY,
			g_optInteractHudAlign,sw,sh,w,h,&x,&y);
	}
	const Panel panel{*sheet,row,layout,x,y};
	if(!panel.draw(fraction,seconds,false)) return false;
	static SurfOwnedHudFont caption;
	const int tall=(std::max)(kSurfOwnedFontMinPx,row.px(attached ? 16 : g_interactHudFont));
	if(SurfAcquireOwnedHudFont(caption,tall,800,kFontFlagAntiAlias|kFontFlagDropShadow)) {
		int width=SurfTextWFont(caption.handle,title);
		if(width>row.px(76)) {
			title=UiText(UiId::InteractionActive,L"互动中");
			width=SurfTextWFont(caption.handle,title);
		}
		if(width<=row.px(80))
			SurfTextAt(caption.handle,x+row.px(layout.titleX)-width/2,
				y+row.px(layout.titleY)-caption.linePx/2,color(layout.title),title);
		// Map authors can supply two full lines. Keep the fixed title slot
		// and timer intact and put the instructions above the plate.
		if(prompt) {
			int top=y-row.px(4);
			for(int i=1;i>=0;--i) {
				if(!prompt->lines[i][0]) continue;
				wchar_t line[64];
				wcscpy_s(line,prompt->lines[i]);
				auto measure=[](const wchar_t* str){return SurfTextWFont(caption.handle,str);};
				hud_text::FitText(line,(std::min)(sw-16,row.px(520)),measure);
				top-=caption.linePx+row.px(2);
				SurfTextAt(caption.handle,(sw-measure(line))/2,top,
					i ? color(layout.title) : RGB(255,255,255),line);
			}
		}
	}
	return true;
}

bool OverheadBatch::draw(int cx,int cy,WorldHudScale scale,float fraction,float seconds,int noticeLift) {
	if(style==HudSuite::Off || SurfUiFontsHeld()) return false;
	const auto* sheet=ProgressSheet(style,true,1.f);
	if(!sheet) return false;
	const Strip& row=sheet->strips[10-scale.Badge().Px(8)];
	const int w=row.ground.w,h=row.ground.h;
	if(!clearance) clearance=(std::max)(24,survivor_mark_art::StackClearance()+5);
	const int bottom=cy-(std::max)(scale.Px(clearance),scale.Badge().Px(noticeLift));
	const int left=std::clamp(cx-w/2,2,(std::max)(2,sw-w-2));
	const int top=survivor_mark_art::StackTop(placed,count,left,bottom-h,w,h,sh);
	const Panel panel{*sheet,row,sheet->art->overhead,left,top};
	if(!panel.draw(fraction,seconds,true)) return false;
	placed[count++]={left,top,left+w,top+h};
	return true;
}
}
