#include "menu/shell/art/skeeto_menu_art.h"
#include "shared/skeeto_animation_clock.h"
#include "platform/skeeto_inline_edit.h"
#include "shared/ui_ids/common.generated.h"
#include "shared/ui_ids/menu.generated.h"
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_layout.h"
#include "menu/shell/skeeto_menu_page.h"
#include "menu/shell/skeeto_menu_route_dispatch.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "skeeto_version.generated.h"

namespace {
using namespace skmenuart;
constexpr COLORREF coral=RGB(255,134,123);
constexpr COLORREF white=RGB(255,255,255);

int Px(int v) { return int(v*g_menuScale+.5f); }
void Fill(int x,int y,int w,int h,COLORREF c,int a) {
    SurfColor(GetRValue(c),GetGValue(c),GetBValue(c),a);
    SurfFill(x,y,x+w,y+h);
}
void Key(const MenuChrome& chrome,int key,int x,int cy,int h,COLORREF ink,bool solid) {
    const int id=chrome.id;
    const int w=h*7/6;
    const bool home=h==Px(26);
    const Tile rim=key==0?footerCap:home?cap:rowCap;
    if (solid && chrome.style->illustrated) Stamp(id,pressed,x,cy-h/2,w,h,ink);
    else if (solid) Fill(x,cy-h/2,w,h,ink,240);
    else Stamp(id,rim,x,cy-h/2,w,h,ink);
    const int dh=h*4/5,dw=(dh*4+2)/5;
    const Tile digit=key==0?footerZero:home?Number(key):RowNumber(key);
    Stamp(id,digit,x+w/2-dw/2,cy-dh/2,dw,dh,solid?RGB(10,29,36):ink);
}
} // namespace

bool MenuChrome::Frame(COLORREF bg,int alpha,int page,int sub) {
    static SurfOwnedHudFont compact;
    const int tall=std::clamp(Px(16),12,32);
    smallFont=SurfAcquireOwnedHudFont(compact,tall,600,kFontFlagAntiAlias|kFontFlagDropShadow);
    if (!smallFont) return false;
    smallPx=tall;
    panelAlpha=alpha;

    // The page retains its measured content height. Only use free vertical
    // space above it, so wrapped text and custom footer math do not change.
    const int spare=g_menuClientCh-2*kMenuMargin-g_menuH;
    inset=std::clamp(spare,0,Px(44));
    g_menuH+=inset;
    MenuPlacePanelXY();
    const int x=g_menuOx,y=g_menuOy,w=g_menuW,h=g_menuH;
    const int header=inset+Px(36);
    const int shadow=std::min(kMenuMargin,Px(8));
    for (int i=shadow;i>0;i-=2)
        Fill(x-i,y-i/2,w+i*2,h+2*i,0,alpha/22);
    Fill(x,y+header,w,h-header,bg,alpha);

    // Leave the skyline at its native proportions on long English pages.
    const int scene=std::min(w,Px(600));
    if (style->illustrated) {
        if (!StampPanel(id,skyline,x,y,w,header,alpha)) return false;
    } else {
        if (w>scene) Fill(x,y,w-scene,header,style->body,alpha);
        if (!Stamp(id,skyline,x+w-scene,y,scene,header,white,alpha)) return false;
    }
    const int dotsH=std::min(Px(84),h-header);
    Stamp(id,grain,x+w-Px(384),y+h-dotsH,Px(384),dotsH,style->accent,alpha/7);

    // A short entry signal tracks page changes. Never move the text or delay input.
    static int priorPage=-1,priorSub=-1,priorChoice=-1;
    static const Theme* priorStyle=nullptr;
    static unsigned entered,selectedAt;
    const auto now=SkeetoAnimationMs();
    if (priorPage!=page || priorSub!=sub || priorStyle!=style) {
        entered=now;
        priorPage=page;
        priorSub=sub;
        priorStyle=style;
        priorChoice=-1;
    }
    elapsed=now-entered;
    if (style->animate) {
        const int choice=MenuChoiceDigit();
        if (choice!=priorChoice) {
            priorChoice=choice;
            selectedAt=now;
        }
        selectionElapsed=now-selectedAt;
        style->animate({Motion::Header,id,x+w-scene,y,scene,header,elapsed,alpha});
    }
    const int hair=std::max(1,Px(1));
    if (!style->illustrated) {
        const float remaining=1-std::min(1.f,elapsed/180.f);
        const int lead=Px(48)+int(Px(112)*(1-remaining*remaining));
        Fill(x,y+header-hair,w,hair,style->accent,74);
        Fill(x,y+header-2*hair,lead,2*hair,style->accent,235);
        Fill(x+lead+Px(5),y+header-2*hair,Px(16),2*hair,style->secondary,245);
    }
    Fill(x,y,w,hair,style->accent,95);
    Fill(x,y,hair,h,style->soft,105);
    Fill(x+w-hair,y,hair,h,style->soft,70);
    Fill(x,y+h-hair,w,hair,style->soft,105);
    return true;
}

void MenuChrome::Heading(const wchar_t* label,bool brand,COLORREF ink) const {
    const int h=inset+Px(36),top=g_menuOy-inset,cy=top+h/2;
    const int mark=std::min(Px(42),h-Px(8));
    const int x=MenuSx(18),left=x+mark+Px(9),end=g_menuOx+g_menuW-Px(14);
    if (brand) {
        constexpr auto version=L"v" SKEETO_VERSION_W;
        const int vx=left+Px(122);
        const int vw=SurfTextWFont(smallFont,version);
        const int dash=vx+vw+Px(7);
        const int tagline=dash+Px(23);
        const int right=tagline+SurfTextWFont(smallFont,L"Make L4D2 yours.");
        if (right<=end) {
            Stamp(id,logo,x,cy-mark/2,mark,mark);
            const int brandH=std::min(Px(25),h-Px(8));
            Stamp(id,wordmark,left,cy-brandH/2,Px(112),brandH,style->ink);
            if (right>end-Px(175)) Fill(vx-Px(4),cy-smallPx/2-2,right-vx+Px(8),smallPx+4,style->body,215);
            SurfTextAt(smallFont,vx,cy-smallPx/2,title,version);
            Fill(dash,cy,Px(16),std::max(1,Px(1)),title,200);
            SurfTextAt(smallFont,tagline,cy-smallPx/2,title,L"Make L4D2 yours.");
            return;
        }
    }
    const int width=SurfTextW(label);
    const int start=left+width<=end?left:MenuSx(14);
    if (start==left) Stamp(id,logo,x,cy-mark/2,mark,mark);
    if (start+width>end-Px(222))
        Fill(start-Px(5),cy-g_surfDefaultText.tall/2-2,width+Px(10),g_surfDefaultText.tall+4,style->body,215);
    SurfText(start,cy-g_surfDefaultText.tall/2,ink,label);
}

void MenuChrome::SearchField(unsigned ticket,int y,int lineHeight,int length) const {
    if (g_menuLayoutDry) return;
    const int x=MenuSx(14), right=MenuSx(MenuFrameDesignW()-14);
    const int top=MenuSy(y), h=MenuSy(y+lineHeight+12)-top;
    const int lead=style && smallFont ? h : 0;
    if (lead) {
        Fill(x,top,lead,h,title,235);
        const int side=std::min(Px(23),h-4);
        Stamp(id,Icon(SymbolIndex(kMenuPageSearch)),x+(lead-side)/2,top+(h-side)/2,side,side,style->body);
    }
    skedit::Paint(ticket,x+lead,top,right-x-lead,h,g_surfDefaultText.font,g_surfDefaultText.tall,text,title,
        UiText(UiId::FindPlaceholder,L"输入功能名或关键词，留空查看全部"));

    const unsigned long font=smallFont?smallFont:g_surfDefaultText.font;
    const int tall=smallFont?smallPx:g_surfDefaultText.tall;
    const int cy=MenuSy(y+lineHeight+18)+Px(lineHeight)/2;
    const int pad=std::max(3,Px(6));
    int at=x;
    auto hint=[&](const wchar_t* key,const wchar_t* label) {
        const int kw=SurfTextWFont(font,key), lw=SurfTextWFont(font,label);
        Fill(at,cy-tall/2-1,kw+pad*2,tall+2,title,45);
        SurfTextAt(font,at+pad,cy-tall/2,title,key);
        at+=kw+3*pad;
        SurfTextAt(font,at,cy-tall/2,text,label);
        at+=lw+pad*4;
    };
    hint(L"Enter",UiText(UiId::FindConfirm,L"查看结果"));
    hint(L"Esc",UiText(UiId::MainUiCancel,L"取消"));
    wchar_t count[24]{};
    swprintf_s(count,L"%d / 64",length);
    const int cx=right-SurfTextWFont(font,count);
    if (cx>=at) SurfTextAt(font,cx,cy-tall/2,length==64?adjust:title,count);
}

void MenuChrome::Home(int y,int key,int target,const wchar_t* label,COLORREF ink,int height) const {
    const int cy=y+g_surfDefaultText.tall/2;
    const bool find=target==kMenuPageSearch;
    const COLORREF color=find?style->secondary:style->accent;
    const int x=MenuSx(12),top=cy-height/2,w=g_menuW-Px(24);
    if (style->illustrated)
        StampPanel(id,find?searchBand:band,x,top,w,height,panelAlpha);
    else Stamp(id,band,x,top,w,height,color,find?255:160);
    if (style->animate) {
        // The row itself is already fully visible. Only its ornament enters in sequence.
        const unsigned delay=(key-1)*32;
        const int strip=std::min(w,Px(600)-Px(24));
        const int at=x+w-strip;
        if (elapsed>=delay && elapsed-delay<Motion::entranceMs)
            style->animate({Motion::Entrance,id,at,top,strip,height,elapsed-delay,panelAlpha});
        if (find) style->animate({Motion::Search,id,at,top,strip,height,elapsed,panelAlpha});
    }
    Key(*this,key,MenuSx(22),cy,Px(26),find?style->secondary:style->soft,false);
    const int side=Px(24);
    Stamp(id,Icon(SymbolIndex(target)),MenuSx(72),cy-side/2,side,side,target==kMenuPageSponsor?coral:color);
    SurfText(MenuSx(style->labelStart),y,find&&ink==text?style->secondary:ink,label);
    Stamp(id,next,g_menuOx+g_menuW-Px(44),cy-Px(10),Px(20),Px(20),find?style->secondary:style->soft);
}

bool MenuChrome::Row(int& x,int y,int key,const wchar_t* label,MenuRowStyle row,bool inlineValue,COLORREF swatch) const {
    const int cy=y+g_surfDefaultText.tall/2;
    const int end=g_menuOx+g_menuW-Px(18);
    const bool selected=row.active && (row.kind==MenuRowStyle::Adjust ||
        row.kind==MenuRowStyle::Shortcut || row.kind==MenuRowStyle::Preview);
    if (selected) {
        const int left=MenuSx(6),w=g_menuW-Px(12),height=g_surfDefaultText.tall+2;
        Stamp(id,focus,left,y-1,w,height,style->illustrated?white:adjust);
        if (style->animate)
            style->animate({Motion::Selection,id,left,y-1,w,height,selectionElapsed});
    }
    const int h=std::min(Px(24),std::max(Px(17),g_surfDefaultText.tall));
    Key(*this,key,x,cy,h,selected?adjust:(row.kind==MenuRowStyle::Plain&&row.ink==muted)?muted:style->accent,selected);
    x+=h*7/6+Px(9);
    if (inlineValue || row.kind==MenuRowStyle::Plain || row.kind==MenuRowStyle::Preview) return false;

    const bool toggle=row.kind==MenuRowStyle::Toggle;
    const bool on=row.active;
    const wchar_t* token=toggle?MenuOnOff(on):nullptr;
    int cut=int(wcslen(label))-row.suffix;
    // Pages can embed a toggle or shortcut in longer instructions. Only move
    // the value to its own column when doing so preserves the entire caption.
    if (row.kind!=MenuRowStyle::Adjust) {
        if (!toggle) token=UiText(UiId::TextXhairAdjustMark,L"  - / + 调节");
        const int n=int(wcslen(token));
        cut-=n;
        if (cut<0 || wcsncmp(label+cut,token,n)) return false;
    }
    if (cut<0 || cut>191) return false;
    wchar_t body[192]{};
    wcsncpy_s(body,label,cut);
    const int bodyRight=x+SurfTextW(body)+Px(8);
    if (toggle) {
        const COLORREF accent=on?RGB(103,237,184):coral;
        const int railH=std::min(Px(18),g_surfDefaultText.tall);
        const int railW=railH*32/18,d=railH*10/18;
        const int tx=end-railW-Px(9)-SurfTextW(token);
        if (tx<bodyRight) return false;
        SurfText(x,y,text,body);
        SurfText(tx,y,accent,token);
        Stamp(id,switchRail,end-railW,cy-railH/2,railW,railH,accent);
        const int cx=on?end-railH/2:end-railW+railH/2;
        Stamp(id,dot,cx-d/2,cy-d/2,d,d,accent);
    } else {
        const int tx=end-SurfTextW(label+cut)-(selected?0:SurfTextW(L"  <"));
        if (tx<bodyRight) return false;
        SurfText(x,y,text,body);
        const int chip=std::min(Px(14),g_surfDefaultText.tall-2);
        if (swatch!=CLR_INVALID && tx>=bodyRight+chip*2+Px(6))
            SurfColorSwatch(bodyRight,cy-chip/2,chip*2,chip,swatch);
        SurfText(tx,y,adjust,label+cut);
    }
    return true;
}

void MenuChrome::Footer(int page,int sub,int pages) const {
    const int h=Px(MenuFooterReserve()),y=g_menuOy+Px(g_menuFrameDesignH)-h;
    const int cy=y+h/2;
    const int kh=std::max(14,Px(23));
    const bool close=page==kMenuPageRoot && !sub;
    const auto closeLabel=UiText(UiId::MenuLegendClose,L"关闭");
    const auto backLabel=MenuPositionEditing()?UiText(UiId::MenuLegendDone,L"完成"):UiText(UiId::MenuLegendBack,L"返回");
    const auto pageLabel=UiText(UiId::MenuLegendPage,L"翻页");
    // At tiny scales the 12px minimum legend font can span the centre artwork.
    const int alpha=smallPx>Px(18)?panelAlpha/3:panelAlpha;
    Stamp(id,deck,g_menuOx,y,g_menuW,h,style->illustrated?white:style->accent,style->illustrated?alpha:255);
    Key(*this,0,MenuSx(18),cy,kh,style->ink,false);
    const int ty=cy-smallPx/2;
    const int bx=MenuSx(18)+kh*7/6+Px(8);
    SurfTextAt(smallFont,bx,ty,style->ink,close?closeLabel:backLabel);
    const int esc=bx+SurfTextWFont(smallFont,close?closeLabel:backLabel)+Px(19);
    const int ew=SurfTextWFont(smallFont,L"[ / Esc")+Px(14);
    Stamp(id,keyWide,esc,cy-kh/2,ew,kh,style->soft);
    SurfTextAt(smallFont,esc+Px(7),ty,style->soft,L"[ / Esc");
    const int side=std::max(Px(21),14);
    const int right=g_menuOx+g_menuW-Px(16);
    const int left=right-2*side-Px(6);
    const int tip=left-Px(9)-SurfTextWFont(smallFont,pageLabel);
    const int closeEnd=esc+ew+Px(7)+SurfTextWFont(smallFont,closeLabel);
    if (pages<=1 || closeEnd+Px(8)<tip)
        SurfTextAt(smallFont,esc+ew+Px(7),ty,style->soft,closeLabel);
    if (pages<=1) {
        if (page==kMenuPageMenuStyle && MenuPositionEditing()) {
            wchar_t xy[40]{};
            swprintf_s(xy,L"X  %d     Y  %d",g_menuOx,g_menuOy-inset);
            const int x=right-SurfTextWFont(smallFont,xy);
            if (x>closeEnd+Px(8)) SurfTextAt(smallFont,x,ty,style->accent,xy);
        }
        return;
    }
    // MenuSubTurn wraps in both directions, including the first and last page.
    for (int i=0;i<2;i++) {
        const int x=i?right-side:left;
        Stamp(id,pagerCap,x,cy-side/2,side,side,coral);
        Stamp(id,arrow,x,cy-side/2,side,side,coral,255,!i);
    }
    if (tip>esc+ew+Px(8)) SurfTextAt(smallFont,tip,ty,coral,pageLabel);
    wchar_t position[32]{};
    swprintf_s(position,L"%02d / %02d",sub+1,pages);
    const int num=tip-Px(18)-SurfTextWFont(smallFont,position);
    if (num>closeEnd+Px(8))
        SurfTextAt(smallFont,num,ty,style->ink,position);
    if (page!=kMenuPageRoot) return;

    // A quiet shortcut in the remaining gap. Never displace navigation.
    const int start=closeEnd+Px(12);
    const int end=(num>closeEnd+Px(8)?num:tip)-Px(12);
    const int heart=std::max(13,Px(18)), key=kh*7/6, pad=Px(6);
    const int marks=key+pad+heart;
    if (end-start<marks) return;
    // Page one already names the action next to the matching heart.
    const auto label=sub?UiText(UiId::SupportAuthor,L"支持作者"):nullptr;
    const int full=label?marks+pad+SurfTextWFont(smallFont,label):marks;
    const int width=full<=end-start?full:marks;
    const int x=std::clamp(g_menuOx+(g_menuW-width)/2,start,end-width);
    constexpr COLORREF peach=RGB(255,203,176);
    Stamp(id,footerCap,x,cy-kh/2,key,kh,peach);
    const int d=std::max(3,Px(5)), t=std::max(1,Px(2));
    Fill(x+key/2-d,cy-t/2,d*2+1,t,peach,255);
    Fill(x+key/2-t/2,cy-d,t,d*2+1,peach,255);
    Stamp(id,Icon(SupportHeart),x+key+pad,cy-heart/2,heart,heart,coral);
    if (label && width==full) SurfTextAt(smallFont,x+marks+pad,ty,peach,label);
}
