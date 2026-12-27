#include "macro/studio.h"
#include "macro/extra_input.h"
#include "macro/skeeto_macro.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_game_window.h"
#include "shared/skeeto_atlas_pixels.h"
#include "shared/skeeto_inline_edit.h"
#include "hud/ammo/skeeto_overlay_window.h"

namespace skmacro::editor {
namespace {
constexpr int Side=512, TileCols=(Width*2+Side-1)/Side, TileRows=(Height*2+Side-1)/Side;
struct Tile {
    int id=-1;
    std::vector<unsigned char> pixels;
};
struct View {
    int w=0, h=0, x=0, y=0, epoch=-1;
    bool english=false, seed=true, lastLeft=false;
    Pane pane=Pane::Main;
    int ticks[KeyLimit]{};
    unsigned extraPresses[TriggerLimit-F13]{};
    Hit hover{};
    Time since=0;
    wchar_t detail[224]{};
    Tile tiles[TileRows][TileCols];
    std::vector<unsigned char> pixels;
    SurfOwnedHudFont body, entry;
    int X(int unit) const { return x+MulDiv(unit,w,Width); }
    int Y(int unit) const { return y+MulDiv(unit,h,Height); }
    void Fill(int l,int t,int r,int b,COLORREF c,int a) const {
        SurfColor(GetRValue(c),GetGValue(c),GetBValue(c),a);
        SurfFill(X(l),Y(t),X(r),Y(b));
    }
    void Input(Studio& s,Time now);
    void Capture(Studio& s);
    bool Bake(Studio& s);
    bool Display();
    void Overlay(Studio& s,Time now);
};
View v;

bool View::Bake(Studio& s) {
    const int nextEpoch=SurfUiFontEpoch();
    const bool reload=epoch!=nextEpoch;
    pixels.resize(w*h*4);
    XhairGdiplusInit();
    {
        XhairGdiBorrow borrow;
        if (!borrow.live) return false;
        Paint(s,pixels.data(),w,h);
    }
    AtlasBgraToRgba(pixels.data(),w*h);
    const auto factory=SurfFindRgbaTextureFactory();
    if(!factory.create) return false;
    // Fixed-size textures are reused across edits and resolutions. A changing
    // selection only uploads tiles whose contents actually changed.
    for(int j=0;j<h;j+=Side) for(int i=0;i<w;i+=Side) {
        Tile& t=tiles[j/Side][i/Side];
        bool changed=reload || t.pixels.empty();
        if (t.id<0) t.id=factory.create(factory.surface,true);
        if (t.id<0) return false;
        t.pixels.resize(Side*Side*4);
        const int lines=std::min(Side,h-j);
        const size_t bytes=std::min(Side,w-i)*4;
        for(int n=0;n<lines;++n) {
            auto dst=t.pixels.data()+n*Side*4;
            auto src=pixels.data()+((j+n)*w+i)*4;
            if (!changed && !memcmp(dst,src,bytes)) continue;
            changed=true;
            memcpy(dst,src,bytes);
        }
        if(changed) SurfSetTextureRGBA(t.id,t.pixels.data(),Side,Side,0);
    }
    epoch=nextEpoch;
    english=g_uiEnglish.load(std::memory_order_relaxed);
    *detail=0;
    if (!s.Empty()) {
        const Step& step=s.Current();
        const char* cmd=step.key?Binding(step.key):step.command;
        if (cmd && *cmd) {
            wchar_t action[CommandSize+1]{};
            if (MultiByteToWideChar(CP_UTF8,0,cmd,-1,action,_countof(action))>0)
                swprintf_s(detail,L"%s   /   %.76s",step.key?KeyName(step.key):L"CMD",action);
        } else wcscpy_s(detail,UiText(UiId::MacroMissingBind, L"该按键尚未绑定游戏动作"));
    }
    s.repaint=false;
    return true;
}
bool View::Display() {
    SurfColor(255,255,255,255);
    for(int j=0;j<h;j+=Side) for(int i=0;i<w;i+=Side) {
        int tw=std::min(Side,w-i), th=std::min(Side,h-j);
        if(!SurfDrawTexturedUv(x+i,y+j,x+i+tw,y+j+th,tiles[j/Side][i/Side].id,0.f,0.f,tw/(float)Side,th/(float)Side))
            return false;
    }
    SurfClearTexture();
    return true;
}

void View::Capture(Studio& s) {
    const bool capture=s.pane==Pane::Trigger || s.pane==Pane::Key;
    if (capture) {
        auto detected=[&](int key) {
            if (seed || pane!=s.pane) return;
            if (s.pane==Pane::Trigger) {
                s.detected=key;
                if (Extended(key)) s.extraKeys=true;
                s.repaint=true;
                if (s.chord.Has(key)) return;
            }
            s.PushKey(key);
        };
        // The engine can report the modifier and the mouse button in one poll.
        // Take modifiers first, and reserve the pointer's left click for the UI.
        auto read=[&](int key) {
            if (!Bindable(key) || key==Mouse1) return;
            int tick=PressTick(key);
            if (tick!=ticks[key]) detected(key);
            ticks[key]=tick;
        };
        for (int k=79;k<=86;++k) read(k);
        for (int k=1;k<KeyLimit;++k) if(k<79||k>86) read(k);
        if (s.pane==Pane::Trigger) {
            for (int k=F13;k<TriggerLimit;++k) {
                unsigned& previous=extraPresses[k-F13];
                unsigned current=extra::Presses(k);
                if (current!=previous) detected(k);
                previous=current;
            }
        }
    }
    if (!capture && s.pane==Pane::Main) {
        int up=PressTick(WheelUp),down=PressTick(WheelUp+1);
        int scroll=up!=ticks[WheelUp] ? -1 : down!=ticks[WheelUp+1] ? 1 : 0;
        ticks[WheelUp]=up;
        ticks[WheelUp+1]=down;
        if (!seed && pane==s.pane && scroll) {
            if(hover.act==Act::Pick || hover.act==Act::Scroll) s.Activate({{},Act::Scroll,scroll});
            else if(hover.act==Act::Pan) s.Zoom(-scroll,GridX+GridW/2);
            else if(hover.act==Act::Step || hover.act==Act::Bar) s.Activate({{},Act::StepScroll,scroll});
            else if(hover.act==Act::Edit) s.Activate({{},Act::Adjust,-scroll*hover.index});
        }
    }
    pane=s.pane;
}

void View::Input(Studio& s,Time now) {
    POINT point{};
    RECT client{};
    if (!GetCursorPos(&point) || !ScreenToClient(g_gameHwnd,&point) || !GetClientRect(g_gameHwnd,&client)
        || client.right<=0 || client.bottom<=0) return;
    int screenW=2*x+w,screenH=2*y+h;
    int px=MulDiv(MulDiv(point.x,screenW,client.right)-x,Width,w);
    int py=MulDiv(MulDiv(point.y,screenH,client.bottom)-y,Height,h);
    const bool left=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    if (seed) {
        if (s.drag.moved) s.repaint=true;
        lastLeft=left;
        s.drag={};
    }
    if (s.ticket) {
        const auto result=skedit::Read(s.ticket,s.input,_countof(s.input));
        if (result==skedit::Result::Failed || result==skedit::Result::Cancelled || result==skedit::Result::Accepted) {
            s.FinishText(result==skedit::Result::Accepted);
            seed=true;
            return;
        }
    }
    Hit hit=s.layout.Find(px,py);
    if(hit.act!=hover.act || hit.index!=hover.index) since=now;
    hover=hit;
    Capture(s);
    if (left && !lastLeft) {
        s.drag={hit,px,py};
        if (hit.act==Act::Bar) {
            s.FocusRow(hit.index);
            s.preview.origin=0;
            s.drag.resize=px>=hit.box.x+hit.box.w-std::min(11,hit.box.w/2);
            s.drag.original=s.drag.resize?s.Current().duration:s.Current().at;
            s.drag.span=s.Span();
        } else if (hit.act==Act::Pan) {
            s.drag.original=s.offset;
            s.drag.span=s.Span();
        }
    } else if(left && (s.drag.start.act==Act::Bar || s.drag.start.act==Act::Pan)) {
        s.DragTo(px,py);
    } else if (!left && lastLeft) {
        const Drag drag=s.drag;
        s.drag={};
        if (drag.moved) s.repaint=true;
        else if (hit.act!=Act::Nothing && hit.act==drag.start.act && hit.index==drag.start.index) {
            s.Activate(hit);
            hover={};
            if (s.pane!=pane) Capture(s); // seed on entry, before the first physical key
        }
    }
    lastLeft=left;
    seed=false;
}

void View::Overlay(Studio& s,Time now) {
    constexpr COLORREF ink=RGB(238,242,243),accent=RGB(255,167,98);
    if (hover.act!=Act::Nothing && !s.drag.moved) {
        const Box& b=hover.box;
        int a=lastLeft?36:std::min(21,(int)(now-since)/4+6);
        Fill(b.x+2,b.y+2,b.x+b.w-2,b.y+b.h-2,ink,a);
        Fill(b.x+6,b.y+b.h-3,b.x+b.w-6,b.y+b.h-1,accent,160);
    }
    wchar_t playback[128]{};
    const wchar_t* hint=s.message && now<s.expire?s.message:hover.tip;
    if (s.ticket) {
        int size=std::max(13,MulDiv(21,h,Height));
        auto font=SurfAcquireOwnedHudFont(entry,size,500,kFontFlagAntiAlias,"Microsoft YaHei UI");
        if(font) skedit::Paint(s.ticket,X(387),Y(319),X(974)-X(387),Y(367)-Y(319),font,size,ink,accent,L"");
    }
    if (s.drag.moved && s.drag.start.act==Act::Bar) {
        const Step& step=s.Current();
        int sy=StepY+RowH*(s.row-s.top);
        int l=std::clamp(s.X(step.at),GridX,GridEnd-8),r=std::clamp(s.X(step.at+step.duration),l+8,GridEnd);
        Fill(GridX,sy+1,GridEnd,sy+RowH-1,RGB(17,22,27),191);
        Fill(l,sy+8,r,sy+35,accent,236);
        Fill(l,StepY,l+1,559,ink,180);
        swprintf_s(playback,L"%d ms    +%d ms    /    %d ms",step.at,step.duration,step.at+step.duration);
        hint=playback;
    } else if(s.drag.moved && s.drag.start.act==Act::Pan) {
        swprintf_s(playback,L"%d ms   —   %d ms",s.offset,s.offset+s.Span());
        hint=playback;
    }
    if(s.preview.origin && s.pane==Pane::Main) {
        Preview& p=s.preview;
        int t=(int)((now-p.origin)/p.speed);
        if(t>=p.cycle.length) {
            const Macro& m=s.Item();
            ++p.repeat;
            if((m.mode==Mode::Count && p.repeat<m.times) || (m.Repeat() && p.repeat<3)) {
                p.cycle.Plan(m,p.seed);
                p.origin=now;
                t=0;
            } else {
                p.origin=0;
                s.repaint=true;
            }
        }
        int line=s.X(t);
        if(line>=GridX && line<=GridEnd) {
            Fill(line-1,331,line+1,563,ink,251);
            Fill(line-4,328,line+4,334,ink,255);
        }
        for (int i=s.top; i<s.Item().count && i<s.top+Visible; ++i) {
            if (t<p.cycle.notes[i].begin || t>=p.cycle.notes[i].end) continue;
            int y0=StepY+(i-s.top)*RowH;
            Fill(332,y0+1,GridEnd,y0+RowH-1,RGB(102,239,195),32);
            Fill(330,y0+3,335,y0+RowH-3,RGB(102,239,195),255);
        }
        swprintf_s(playback,L"%d / %d ms      × 1/%d",t,p.cycle.length,p.speed);
        hint=playback;
    }
    int size=std::max(12,MulDiv(16,h,Height));
    auto font=SurfAcquireOwnedHudFont(body,size,500,kFontFlagAntiAlias,"Microsoft YaHei UI");
    if (!font) return;
    if (!hint && s.pane==Pane::Main) hint=detail;
    if (hint && *hint) {
        int left=X(251),limit=X(975)-left;
        if (s.pane!=Pane::Main || SurfTextWFont(font,hint)>limit) {
            int width=std::min(w,SurfTextWFont(font,hint)+32);
            left=x+(w-width)/2;
            SurfColor(17,21,25,248);
            SurfFill(left,Y(712),left+width,Y(754));
            left+=16;
        }
        SurfTextAt(font,left,Y(733)-size/2,hint==detail?RGB(172,186,198):accent,hint);
    }
}
}

void ResetView() { v.seed=true; v.hover={}; }
void ReleaseView() {
    ResetView();
    std::vector<unsigned char>().swap(v.pixels);
    for(auto& row:v.tiles) for(auto& tile:row) std::vector<unsigned char>().swap(tile.pixels);
}
void Draw(Studio& s,int width,int height) {
    const float scale=std::min(2.f,std::min((float)width/Width,(float)height/Height)*.956f);
    const int w=((int)(Width*scale))&~3,h=(int)(Height*scale);
    if (w<4 || h<1) return;
    if (v.w!=w || v.h!=h || v.epoch!=SurfUiFontEpoch() || v.english!=g_uiEnglish.load()) {
        v.w=w; v.h=h;
        s.repaint=true;
        ResetView();
    }
    v.x=(width-w)/2;v.y=(height-h)/2;
    const Time now=Now();
    s.inGame=EngInGame();
    if(!v.seed || s.layout.count) v.Input(s,now);
    if(!EditorWanted()) return;
    SurfColor(4,8,13,157); SurfFill(0,0,width,height);
    if((s.repaint && !s.drag.moved && !v.Bake(s)) || !v.Display()) {
        ConEcho("Skeeto macro: editor surface unavailable.");
        CloseEditor();
        return;
    }
    v.Overlay(s,now);
}

void RecordingHud(int steps,Time elapsed) {
    if (!MenuEnsureSurf()) return;
    SurfDrawingLease drawing;
    int sw=0,sh=0;
    if (!drawing.ready || !SurfGetScreenSize(&sw,&sh)) return;
    int size=std::clamp(sh/55,14,34);
    static SurfOwnedHudFont label;
    auto font=SurfAcquireOwnedHudFont(label,size,600,kFontFlagAntiAlias,"Microsoft YaHei UI");
    if (!font) return;
    wchar_t text[160];
    swprintf_s(text,UiText(UiId::MacroRecHint, L"录制中    %02d / 96    %.2f s     Esc 结束"),steps,elapsed*.001);
    const int w=SurfTextWFont(font,text)+size*4,x=(sw-w)/2,y=sh*2/3;
    SurfColor(14,19,23,233); SurfFill(x,y,x+w,y+size*3);
    SurfColor(255,103,86,elapsed%1000<650?255:130);
    SurfFill(x+size,y+size,x+size*2,y+size*2);
    SurfTextAt(font,x+size*5/2,y+size,RGB(252,239,220),text);
}
}
