#include "ui_esc/skeeto_escui_controls.h"
#include "ui_esc/skeeto_escui_geometry.h"
#include "ui_esc/skeeto_esc_skin.h"
#include <cmath>

EscUiFrame::EscUiFrame(skesc::Layout& layout,bool editor,int style,int width,int height)
    : l(layout),editing(editor),theme(style),
      scale(std::fmin(width/1920.f,height/1080.f)),canvas(editing?scale*.64f:scale),
      ox((width-U(1920))/2),oy((height-U(1080))/2),cx(ox),cy(oy+(U(1080)-C(1080))/2) {}

void EscUiFrame::Cursor(int px,int py) {
    mx=int((px-cx)/canvas); my=int((py-cy)/canvas);
    ux=int((px-ox)/scale); uy=int((py-oy)/scale);
}

void EscUiFrame::Collect(int parent,int page) {
    count=skesc::View(l,parent,page,editing,view);
    if(parent<0)return;
    pages=std::max(1,(skesc::Children(l,parent,editing)+skesc::kPageItems-1)/skesc::kPageItems);
    if(editing)return;
    // Keep the opposite rail usable, without hiding or intercepting child rows.
    const int childCount=count;
    for(int i=0;i<l.count;++i){
        const auto& b=l.items[i];
        if(b.parent>=0||!b.visible)continue;
        bool overlap=b.x+b.w>1408&&b.x<1888&&b.y+b.h>88&&b.y<1012;
        for(int n=0;n<childCount&&!overlap;++n){
            const auto& child=l.items[view[n]];
            overlap=b.x<child.x+child.w&&b.x+b.w>child.x&&b.y<child.y+child.h&&b.y+b.h>child.y;
        }
        if(!overlap)view[count++]=i;
    }
}

EscUiFrame::Hit EscUiFrame::Property(int index) {
    return {1300,118+index*32,600,30,kEscPropertyFirst+index};
}

EscUiFrame::Hit EscUiFrame::OpacityBar(Hit row) {
    return {row.x+236,row.y,row.w-236-124,row.h,row.id};
}

EscUiFrame::Hit EscUiFrame::Inherit(Hit row) {
    return {row.x+row.w-110,row.y,110,row.h,kEscInherit};
}

int EscUiFrame::OpacityAt(int drag) const {
    for(int n=0;n<controlCount;++n){
        const auto& c=controls[n];
        if(c.id==drag)return 100-std::clamp((ux-c.x)*100/c.w,0,100);
    }
    return 0;
}

void EscUiFrame::Panel(bool flyout,bool resume,bool presets) {
    if(editing){
        Add({32,32,340,40,920}); Add({388,32,320,40,921});
        // Keep long titles readable in the space above the preview.
        constexpr int first=(kEscUiThemeCount+1)/2;
        for(int i=0;i<kEscUiThemeCount;++i) {
            const bool top=i<first;
            const int pitch=1056/(top?first:kEscUiThemeCount-first);
            Add({184+(top?i:i-first)*pitch,top?84:134,pitch-12,42,kEscThemeFirst+i});
        }
        for(int i=0;i<int(_countof(kEscUiEditItems));++i){
            auto row=Property(i);
            if(kEscUiEditItems[i].action==EscUiEditAction::Opacity){
                row.id=kEscOpacity;
                Add(OpacityBar(row));
                Add(Inherit(row));
            }else Add(row);
        }
    }else{
        Add({1548,32,340,40,900});
        if(resume){
            hasResume=true;
            const auto& r=skesc::skin::resumeBox;
            Add({r.x,r.y,r.w,r.h,901});
        }
    }
    if(flyout){
        auto nav=[&](int x,int y,int w,int id){
            const float ratio=canvas/scale;
            Add({int(x*ratio),int((cy-oy)/scale+y*ratio),int(w*ratio),int(44*ratio),id});
        };
        nav(1416,96,224,902); nav(1664,96,224,903);
        if(pages>1){nav(1416,960,176,904);nav(1712,960,176,905);}
    }
    if(presets){
        for(int i=0;i<8;++i)Add({460+(i%2)*500,230+(i/2)*112,480,88,2100+i});
        Add({460,730,480,58,2108});Add({960,730,480,58,2109});
        Add({460,808,480,58,2110});Add({960,808,480,58,2111});
    }
}

void EscUiFrame::Picker(int kind,int page,int choices) {
    Add({1030,156,170,44,2000});
    if(kind==11)Add(OpacityBar(UniformOpacity()));
    for(int i=0;i<kEscPickerSize&&page*kEscPickerSize+i<choices;++i)
        Add({160+(i/8)*520,234+(i%8)*76,500,62,1000+i});
    if(choices>kEscPickerSize){Add({160,880,240,48,2001});Add({420,880,240,48,2002});}
}

int EscUiFrame::HitTest(bool modal,bool busy) const {
    for(int i=controlCount-1;i>=0;--i){
        if(!controls[i].Contains(ux,uy))continue;
        const int id=controls[i].id;
        // Never arm a blocked control on press: profile IO may finish before release.
        if(editing && busy){
            const auto* property=EscUiProperty(id);
            if((property && property->action!=EscUiEditAction::Cancel) || id==kEscOpacity ||
                id==kEscInherit || id==920 || (modal && id!=2000))return -1;
        }
        return id;
    }
    if(modal||(editing&&ux>=1280))return -1;
    for(int n=count-1;n>=0;--n){
        int i=view[n];
        const auto& b=l.items[i];
        if((editing||b.action)&&Hit{b.x,b.y,b.w,b.h,i}.Contains(mx,my))return i;
    }
    return -1;
}

int EscUiFrame::Focus(int previous) const {
    int first=-1;
    for(int n=0;n<count;++n){
        const int i=view[n];
        if(!l.items[i].action)continue;
        if(previous==i)return i;
        if(first<0)first=i;
    }
    return first;
}

int EscUiFrame::StepFocus(int current,int direction) const {
    int at=0;
    for(int n=0;n<count;++n)if(view[n]==current){at=n;break;}
    for(int n=0;n<count;++n){
        at=(at+direction+count)%count;
        if(l.items[view[at]].action)return view[at];
    }
    return current;
}

void EscUiDrag::Start(const EscUiFrame& frame,int index) {
    const auto& b=frame.l.items[index];
    resize=frame.mx>=b.x+b.w-16&&frame.my>=b.y+b.h-16;
    dx=resize?b.w-frame.mx+b.x:frame.mx-b.x;
    dy=resize?b.h-frame.my+b.y:frame.my-b.y;
}

void EscUiDrag::Move(EscUiFrame& frame,int index,bool* selected,bool snapEnabled) {
    auto& l=frame.l;
    auto& b=l.items[index];
    const int oldX=b.x,oldY=b.y,oldW=b.w,oldH=b.h;
    if(resize){b.w=frame.mx-b.x+dx;b.h=frame.my-b.y+dy;}
    else{b.x=frame.mx-dx;b.y=frame.my-dy;}
    skesc::ClampItem(l,index);
    skescgeo::Snap snap{};
    if(snapEnabled&&(b.x!=oldX||b.y!=oldY||b.w!=oldW||b.h!=oldH)){
        snap=skescgeo::Align(l,index,selected,frame.view,frame.count,resize);
        if(resize){b.w+=snap.dx;b.h+=snap.dy;}else{b.x+=snap.dx;b.y+=snap.dy;}
    }
    if(resize)skesc::ClampItem(l,index);
    else{
        const int moveX=b.x-oldX,moveY=b.y-oldY;
        b.x=oldX;b.y=oldY;
        skescgeo::Move(l,selected,moveX,moveY);
    }
    if(snap.x>=0&&(b.x==snap.x||b.x+b.w/2==snap.x||b.x+b.w==snap.x))guideX=snap.x;
    if(snap.y>=0&&(b.y==snap.y||b.y+b.h/2==snap.y||b.y+b.h==snap.y))guideY=snap.y;
}
