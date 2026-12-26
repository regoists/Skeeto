#include "ui_main/art/skeeto_mainui_atlas.h"
#include "ui_main/art/skeeto_mainui_symbols.h"
#include "ui_main/skeeto_mainui_skin.h"
#include "ui_main/skeeto_mainui_layout_types.h"
#include "bus/helpers/skeeto_surf_helpers.h"

namespace skmain {
namespace {
using skmainart::Part;
using skmainart::Tile;
constexpr COLORREF white=RGB(255,255,255);
struct Frame {
    const skmainart::Atlas* atlas;
    float scale,focus,shine,fade;
    int flyout;
    int px(int n) const {return int(n*scale+.5f);}
};
Frame ui{};

void Draw(Tile t,Box b,int a=255,COLORREF c=white,bool mirror=false) {
    if(!ui.atlas||a<=0||b.w<=0||b.h<=0)return;
    const float u=(t.x-.5f)/(skmainart::width-1),v=(t.y-.5f)/(skmainart::height-1);
    const float r=(t.x+t.w-.5f)/(skmainart::width-1),bottom=(t.y+t.h-.5f)/(skmainart::height-1);
    SurfColor(GetRValue(c),GetGValue(c),GetBValue(c),a);
    if(!SurfDrawTexturedUv(b.x,b.y,b.x+b.w,b.y+b.h,ui.atlas->id,mirror?r:u,v,mirror?u:r,bottom))
        ui.atlas=nullptr;
}

// Preserve the ends on extended flyouts and the frame corners on full panels.
// Standard rows use one quad, including at non-integer display scales.
void Plate(Part part,Box b,int a=255,COLORREF tint=white) {
    if(!ui.atlas||a<=0)return;
    Tile t=ui.atlas->get(part);
    if(part!=Part::Panel&&b.w<=ui.px(360)&&b.w>=ui.px(160)&&b.h<ui.px(50)) {
        Draw(t,b,a,tint);
        return;
    }
    const int dx=std::min(ui.px(14),b.w/2),dy=std::min(ui.px(10),b.h/2);
    int tx[]={0,28,t.w-28,t.w},ty[]={0,20,t.h-20,t.h};
    int x[]={0,dx,b.w-dx,b.w},y[]={0,dy,b.h-dy,b.h};
    const int step=part==Part::Panel||b.h>ui.px(52)?1:3;
    for(int j=0;j<3;j+=step)for(int i=0;i<3;i++)
        Draw({t.x+tx[i],t.y+ty[j],tx[i+1]-tx[i],ty[j+step]-ty[j]},
             {b.x+x[i],b.y+y[j],x[i+1]-x[i],y[j+step]-y[j]},a,tint);
}

float Ease(DWORD elapsed,int duration) {
    float t=1-std::min(1.f,elapsed/float(duration));
    return 1-t*t*t;
}
} // namespace

// The editor draws a scaled canvas. It must not paint a full-screen backdrop
// or advance the live menu's focus and entrance animations.
bool BeginPreview(int theme,float scale) {
    ui={skmainart::Acquire(theme,scale),scale,1,1,1,-1};
    return ui.atlas!=nullptr;
}

bool Begin(int theme,float scale,int w,int h,bool motion,int focus,int panel,int flyout) {
    if(!BeginPreview(theme,scale))return false;
    ui.flyout=flyout;
    if(motion) {
        static DWORD changed=0,entered=0,last=0;
        static int previous=-1,oldPage=-1,oldFlyout=-1,oldTheme=-1;
        const DWORD now=GetTickCount();
        bool page=panel!=oldPage||flyout!=oldFlyout||oldTheme!=theme||now-last>300;
        if(page)entered=now;
        if(page||focus!=previous)changed=now;
        oldPage=panel;
        oldFlyout=flyout;
        oldTheme=theme;
        previous=focus;
        last=now;
        ui.focus=Ease(now-changed,115);
        ui.shine=std::min(1.f,(now-changed)/310.f);
        ui.fade=Ease(now-entered,195);
    }
    auto& a=*ui.atlas;
    const int edge=(w-ui.px(1040))/2;
    const int opacity=167+int(ui.fade*88);
    const int left=edge+ui.px(365);
    Draw(a.get(Part::Rail),{0,0,left,h},opacity);
    int right=edge+ui.px(550);
    Draw(a.get(Part::Rail),{w-right,0,right,h},opacity/2,white,true);
    if(panel==0&&flyout<0) {
        int d=ui.px(410);
        Draw(a.get(Part::Glow),{edge-d/2,(h-ui.px(600))/2-d/2,d,d},opacity/2);
    }
    return ui.atlas!=nullptr;
}

bool Active(){return ui.atlas!=nullptr;}
COLORREF Accent(){return ui.atlas?ui.atlas->style->accent:white;}

bool Masthead(Box b,int alpha) {
    if(!ui.atlas)return false;
    const int h=std::min(b.h,b.w*96/560);
    if(h<10)return false;
    Draw(ui.atlas->get(Part::Wordmark),{b.x,b.y+(b.h-h)/2,h*560/96,h},alpha);
    return ui.atlas!=nullptr;
}
void Banner(Box b) {
    if(!ui.atlas)return;
    Tile scene=ui.atlas->get(Part::Horizon);
    // The narrow settings card uses the illustrated end of the same panorama.
    if(b.w<4*b.h&&b.h>0) {
        const int crop=b.w*scene.h/b.h;
        scene.x+=(scene.w-crop)*9/10;
        scene.w=crop;
    }
    Draw(scene,b,190+int(ui.fade*65));
    if(ui.atlas&&b.w>=4*b.h&&b.w<6*b.h)
        Draw(ui.atlas->get(Part::Rail),{b.x,b.y,b.w*3/4,b.h},160);
}
void Panel(Box b) {
    Plate(Part::Panel,b,206+int(ui.fade*49));
}
void Swatch(Box b,COLORREF c) {
    if(ui.atlas)Draw(ui.atlas->get(Part::Swatch),b,255,c);
    else {
        SurfColor(GetRValue(c),GetGValue(c),GetBValue(c),255);
        SurfFill(b.x,b.y,b.x+b.w,b.y+b.h);
    }
}
void Cursor(int x,int y) {
    if(ui.atlas)Draw(ui.atlas->get(Part::Cursor),{x-1,y-1,ui.px(15),ui.px(19)});
}

void Slider(int x,int y,int w,int filled,bool active) {
    if(!ui.atlas)return;
    const auto& a=*ui.atlas;
    int h=std::max(4,ui.px(7));
    Draw(a.get(Part::Rule),{x,y-h/2,w,h},78,RGB(184,191,200));
    Draw(a.get(Part::Rule),{x,y-h/2,filled,h});
    const int d=ui.px(active?13:10);
    Draw(a.get(Part::Knob),{x+filled-d/2,y-d/2,d,d});
}

Label Button(const MainUiLayoutSlot& b,Box box,COLORREF color,bool hot,bool pressed,bool enabled,bool arrow,bool plain) {
    const auto [x,y,w,h]=box;
    if(!ui.atlas)return {x,w,color};
    const auto& a=*ui.atlas;
    const auto& style=*a.style;
    const int action=b.action;
    const bool dangerous=action==5;
    const bool mode=action>=100&&action<=107;
    const Tile* feature=nullptr;
    for(int i=0;i<int(_countof(skmainart::featureActions));++i)
        if(action==skmainart::featureActions[i])feature=&a.featured[i];
    const bool tools=action==4||action==8||action==208;
    const bool selected=hot&&enabled;
    const int alpha=b.opacity<0?255:255*b.opacity/100;
    const bool solid=selected&&alpha>145&&!plain;
    Part plate=solid?Part::Focus:dangerous?Part::Danger:feature?Part::Feature:
               tools?Part::Utility:mode?Part::Mode:Part::Row;
    const auto tint=solid&&dangerous?RGB(255,133,120):pressed?RGB(195,204,215):white;
    Plate(plate,box,enabled?alpha:alpha/2,tint);
    if(selected&&!solid){
        int d=std::max(1,ui.px(2));
        SurfColor(GetRValue(style.accent),GetGValue(style.accent),GetBValue(style.accent),240);
        SurfFill(x,y+d,x+d,y+h-d);
    }
    if(solid&&!pressed&&ui.shine<1){
        const int n=ui.px(8),span=std::min(w-2*n,ui.px(96));
        Draw(a.get(Part::Beam),{x+n+int((w-2*n-span)*ui.shine),y+ui.px(3),span,h-ui.px(6)},
             int(255*4*ui.shine*(1-ui.shine)));
    }
    const bool custom=b.color>=0x1000000;
    const auto ink=!enabled?RGB(156,168,181):solid?style.shadow:dangerous?style.alert:
        custom||plain?color:selected||feature?style.light:style.ink;
    auto glyph=solid||!enabled||dangerous?ink:style.accent;
    if(enabled&&!solid&&!dangerous&&b.color>=0&&b.color!=5) {
        glyph=custom?color:RGB((GetRValue(color)+GetRValue(glyph))/2,
            (GetGValue(color)+GetGValue(glyph))/2,(GetBValue(color)+GetBValue(glyph))/2);
    }
    int icon=plain?0:skmainart::Symbol(action,action>=300&&action<314?ui.flyout:b.id);
    int left=std::min(w/6,ui.px(10)),right=left;
    const int shift=selected?int(ui.focus*ui.px(3)):0;
    if(icon&&w>=ui.px(116)&&h>=ui.px(19)){
        const int d=std::min(ui.px(feature?23:20),h-ui.px(6));
        Draw(feature?*feature:a.marks[icon],{x+left+shift,y+(h-d)/2,d,d},255,glyph);
        left+=d+ui.px(9);
    }
    if((arrow||action==220)&&w>=ui.px(85)){
        const int d=std::min(ui.px(13),h);
        Draw(a.chevron,{x+w-right-d+shift,y+(h-d)/2,d,d},selected?255:182,glyph);
        right+=d+ui.px(2);
    }
    return {x+left+shift,std::max(0,w-left-right-ui.px(3)),ink};
}
} // namespace skmain
