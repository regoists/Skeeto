#include "ui_esc/art/skeeto_esc_atlas.h"
#include "ui_esc/skeeto_esc_skin.h"
#include "bus/helpers/skeeto_surf_helpers.h"

namespace skesc::skin {
namespace {
using art::Tile;
using art::Part;
constexpr COLORREF white=RGB(255,255,255);
struct Paint {
    const art::Atlas* atlas;
    float scale, open, reveal, hover, glint;
    bool editing, classified;
    unsigned char children[kMaxItems];
    int originX, originY;
    int px(int v) const { return int(v*scale+.5f); }
};
Paint ui{};
void Tint(COLORREF c,int a) {
    SurfColor(GetRValue(c),GetGValue(c),GetBValue(c),a);
}

void Blit(Tile r,Box b,COLORREF ink=white,int alpha=255,bool mirror=false,bool flip=false) {
    if (!ui.atlas || b.w<=0 || b.h<=0 || alpha<=0 || r.w<=0 || r.h<=0) return;
    const auto& a=*ui.atlas;
    const float u=(r.x-.5f)/(a.width-1), v=(r.y-.5f)/(a.height-1);
    const float end=(r.x+r.w-.5f)/(a.width-1), bottom=(r.y+r.h-.5f)/(a.height-1);
    Tint(ink,alpha);
    if (!SurfDrawTexturedUv(b.x,b.y,b.x+b.w,b.y+b.h,a.id,mirror?end:u,flip?bottom:v,mirror?u:end,flip?v:bottom))
        ui.atlas=nullptr;
}

void Ornament(Part part,int x,int y,int w,int h,int alpha,bool mirror) {
    if (!ui.atlas) return;
    Blit(ui.atlas->part(part),{ui.originX+ui.px(x),ui.originY+ui.px(y),ui.px(w),ui.px(h)},
         white,int(alpha*ui.open),mirror);
}

// Fold the 56px omitted at the top of an illustrated side into the dark
// header. A faint reflected bleed fills letterbox/pillarbox space without
// deforming petals, inlays or the registration of the moving lights.
void IllustratedSides(const art::Atlas& atlas,Box screen,int padX,int padY,int opacity) {
    const Tile tile=atlas.part(Part::Shade);
    const int width=ui.px(art::Scene::sideWidth), roof=ui.px(100+art::Scene::roofCrop)+padY;
    const int left=screen.x+padX, right=screen.x+screen.w-padX;
    // The atlas scale is capped independently of the display and editor.
    // Crop in source texels, keeping the reflected edges at the panel scale.
    auto crop=[](int extent,int span,int texels) { return (extent*texels+span/2)/span; };
    auto strip=[&](Tile t,int y,int h) {
        Blit(t,{left,y,width,h},white,opacity);
        Blit(t,{right-width,y,width,h},white,opacity,true);
        if (!padX) return;
        const int side=std::min(padX,width);
        t.w=crop(side,width,t.w);
        Blit(t,{left-side,y,side,h},white,opacity,true);
        Blit(t,{right,y,side,h},white,opacity);
    };
    const int head=crop(100,art::Scene::sideHeight,tile.h), floor=screen.y+screen.h-padY;
    strip({tile.x,tile.y,tile.w,head},screen.y,roof);
    strip({tile.x,tile.y+head,tile.w,tile.h-head},screen.y+roof,floor-screen.y-roof);
    if (padX) {
        Blit(atlas.edge,{screen.x,screen.y,padX,screen.h},white,opacity);
        Blit(atlas.edge,{right,screen.y,padX,screen.h},white,opacity,true);
    }
    if (padY) {
        const int height=ui.px(art::Scene::sideHeight), foot=std::min(padY,height);
        const int rows=crop(foot,height,tile.h);
        Tile t{tile.x,tile.y+tile.h-rows,tile.w,rows};
        Blit(t,{left,floor,width,foot},white,opacity,false,true);
        Blit(t,{right-width,floor,width,foot},white,opacity,true,true);
        Blit(atlas.ceiling,{left,floor,screen.w,padY},white,opacity,false,true);
    }
}

// Collapse matching axes: an unscaled button uses one draw, a long row three.
void Plate(Part part, Box b, COLORREF ink=white, int alpha=255, bool alert=false) {
    if (!ui.atlas || alpha<=0) return;
    const Tile t=alert?ui.atlas->alert:ui.atlas->part(part);
    const int w=std::min({ui.px(32),b.w/2,t.w/3}), h=std::min({ui.px(12),b.h/2,t.h/3});
    const int dx[]={0,w,b.w-w,b.w},dy[]={0,h,b.h-h,b.h};
    const int sx[]={0,w,t.w-w,t.w},sy[]={0,h,t.h-h,t.h};
    const int nx=t.w==b.w?3:1,ny=t.h==b.h?3:1;
    for(int y=0;y<3;y+=ny) for(int x=0;x<3;x+=nx) {
        Blit({t.x+sx[x],t.y+sy[y],sx[x+nx]-sx[x],sy[y+ny]-sy[y]},
             {b.x+dx[x],b.y+dy[y],dx[x+nx]-dx[x],dy[y+ny]-dy[y]},ink,alpha);
    }
}

// One pass of material-specific light under the lettering, only on focus change.
void Glint(Box b) {
    if (!ui.atlas || ui.glint>=1.f) return;
    const int span=b.w-ui.px(38),w=std::min(span,ui.px(128));
    const int x=b.x+ui.px(19)+int((span-w)*ui.glint);
    const int alpha=int(255*4*ui.glint*(1-ui.glint));
    Blit(ui.atlas->part(Part::Glint),{x,b.y+ui.px(6),w,b.h-ui.px(12)},white,alpha);
}

int Mark(const Layout& l,int index) {
    const auto& b=l.items[index];
    if (b.action==kFlyout) {
        // Infer a group's glyph from its visible contents, regardless of
        // language, renamed labels or reordered rows. Mixed groups keep layers.
        if (!ui.classified) {
            for (int i=0;i<l.count;++i) {
                const auto& row=l.items[i];
                if (row.parent<0||!row.visible) continue;
                auto& kind=ui.children[row.parent];
                kind=kind&&kind!=row.action?kFlyout:row.action;
            }
            ui.classified=true;
        }
        const auto kind=ui.children[index];
        if (kind==kPinnedSlider) return kCommand;
        if (kind==kSlider) return kSlider;
    }
    if (b.action==kServerInfo) {
        if (!strcmp(b.parameter,"ping")) return art::IconPing;
        if (!strcmp(b.parameter,"players")) return art::IconPlayers;
        if (!strcmp(b.parameter,"address")) return art::IconAddress;
    }
    if (IsSlider(b.action)) {
        if (!strncmp(b.parameter,"snd_musicvolume ",16)) return art::IconMusic;
        if (!strncmp(b.parameter,"sensitivity ",12)) return art::IconSensitivity;
        if (!strncmp(b.parameter,"volume ",7)) return art::IconVolume;
    }
    return b.action;
}

void Track(Box b,float fraction,bool selected,bool muted,COLORREF text) {
    const int x=b.x+ui.px(18),w=b.w-2*ui.px(18),y=b.y+b.h-ui.px(16);
    const int filled=int(w*fraction);
    if (!ui.atlas) {
        SurfColor(220,228,238,80); SurfFill(x,y,x+w,y+ui.px(2));
        Tint(text,220); SurfFill(x,y,x+filled,y+ui.px(2));
        SurfFill(x+filled-ui.px(3),y-ui.px(4),x+filled+ui.px(3),y+ui.px(6));
        return;
    }
    const auto& atlas=*ui.atlas;
    int h=ui.px(12);
    Blit(atlas.part(Part::Track),{x,y-h/2,w,h});
    auto fill=atlas.part(Part::Fill);
    fill.w=int(fill.w*fraction+.5f);
    Blit(fill,{x,y-h/2,filled,h},white,muted?90:255);
    const int swell=selected&&!muted?int(ui.px(4)*ui.hover):0;
    int tw=ui.px(18)+swell,th=ui.px(20)+swell;
    Blit(atlas.part(Part::Thumb),{x+filled-tw/2,y-th/2,tw,th},white,muted?100:255);
}

float Ease(DWORD elapsed,int duration) {
    float t=1.f-std::min(1.f,float(elapsed)/duration);
    return 1.f-t*t*t;
}
} // namespace

bool Begin(int theme,float scale,Box canvas,bool editing,bool motion,bool opening,int focus,int page,bool resume) {
    ui={art::Acquire(theme,scale),scale,1,1,1,1,editing};
    if (!ui.atlas) return false;
    ui.originX=canvas.x;
    ui.originY=canvas.y;
    float seconds=0.f;
    if (motion&&!editing) {
        static int lastFocus=-1,lastPage=-1;
        static DWORD entered=0,changed=0,focused=0;
        const DWORD now=GetTickCount();
        if (opening) entered=now;
        if (opening || page!=lastPage) changed=now;
        if (opening || page!=lastPage || lastFocus!=focus) focused=now;
        lastFocus=focus;
        lastPage=page;
        ui.open=Ease(now-entered,155);
        ui.reveal=Ease(now-changed,140);
        ui.hover=Ease(now-focused,105);
        ui.glint=std::min(1.f,(now-focused)/275.f);
        seconds=((now-entered)%60000)*.001f;
    }
    const auto& atlas=*ui.atlas;
    Tile shade=atlas.part(Part::Shade);
    // Expand only the peripheral shading into letterbox/pillarbox space.
    // Keep input, typography and the editable layout on the same 16:9 grid.
    if (!editing) {
        canvas.w+=2*canvas.x;
        canvas.h+=2*canvas.y;
    }
    const int width=ui.px(565)+(editing?0:canvas.x);
    const int ceiling=ui.px(205)+(editing?0:canvas.y);
    if (!editing) canvas.x=canvas.y=0;
    const int opacity=146+int(109*ui.open);
    if (atlas.theme->scene) {
        IllustratedSides(atlas,canvas,editing?0:ui.originX,editing?0:ui.originY,opacity);
    } else {
        Blit(shade,{canvas.x,canvas.y,width,canvas.h},white,opacity);
        shade.h=int(shade.h*atlas.theme->rightExtent+.5f);
        Blit(shade,{canvas.x+canvas.w-width,canvas.y,width,canvas.h},white,opacity,true);
    }
    // Underlay for server names and long campaign titles over bright scenery.
    Blit(atlas.ceiling,{canvas.x,canvas.y,canvas.w,ceiling},white,opacity);
    if (atlas.theme->scene) atlas.theme->scene({Ornament,seconds,ui.open,motion&&!editing,resume});
    return ui.atlas!=nullptr;
}

void PresetPanel(Box box) {
    if (!ui.atlas) return;
    const int border=ui.px(6);
    const auto accent=ui.atlas->theme->accent;
    SurfColor(7,13,20,198);
    SurfFill(box.x,box.y,box.x+box.w,box.y+box.h);
    Plate(Part::Mission,{box.x,box.y,box.w,ui.px(66)});
    Tint(accent,215);
    SurfFill(box.x,box.y,box.x+border,box.y+ui.px(66));
}

bool ResumeFits(const Layout& layout) {
    for (int i=0;i<layout.count;++i) {
        const Item& b=layout.items[i];
        if (b.parent>=0) continue;
        if (b.action==kResume) return false;
        if (b.visible && b.x<resumeBox.x+resumeBox.w && b.x+b.w>resumeBox.x &&
            b.y<resumeBox.y+resumeBox.h && b.y+b.h>resumeBox.y) return false;
    }
    return true;
}

// Return false before drawing anything for localized units, exponent notation
// or a narrow custom box. The caller then uses its regular fitted font.
bool Digits(const wchar_t* text,int x,int y,int width,int height,COLORREF color) {
    if (!text || !*text || !ui.atlas || height<10) return false;
    const auto* row=height==ui.atlas->clock[0].h?ui.atlas->clock:ui.atlas->numbers;
    if (height!=row[0].h) return false;
    const int unit=row[0].w;
    int total=0;
    for (const wchar_t* s=text;*s;s++) {
        if ((*s<L'0'||*s>L'9') && *s!=L':' && *s!=L'.' && *s!=L'-') return false;
        total+=(*s==L':'||*s==L'.')?unit/2:unit;
    }
    if (total>width) return false;
    x+=width-total;
    for (const wchar_t* s=text;*s && ui.atlas;s++) {
        const int i=*s==L':'?10:*s==L'.'?11:*s==L'-'?12:*s-L'0';
        const int advance=i==10||i==11?unit/2:unit;
        Blit(row[i],{x-(unit-advance)/2,y,unit,height},color);
        x+=advance;
    }
    return ui.atlas!=nullptr;
}

Label DrawItem(const Layout& l,int index,Box rect,int fontPx,COLORREF color,COLORREF accent,
               bool selected,bool pressed,bool muted,float fraction,const wchar_t* value,COLORREF fill) {
    const auto& b=l.items[index];
    const auto [x,y,w,h]=rect;
    const bool slider=IsSlider(b.action);
    const bool info=b.action==kServerInfo||(b.action>=kMapInfo&&b.action<=kRoundTimer);
    const int bg=b.background<0?l.background:b.background;
    const int opacity=b.opacity<0?l.opacity:b.opacity;
    const int cy=y+std::max(0,(h-fontPx)/2);
    if (!b.action) return {x,cy,w,color,false};
    if (!ui.atlas) {
        if (bg && opacity) {
            Tint(fill,(opacity*255/100)/(b.visible?1:3));
            SurfFill(x,y,x+w,y+h);
        }
        if (l.transparentBorder||(bg&&opacity)) {
            Tint(selected?accent:color,selected?255:100);
            SurfFill(x,y,x+ui.px(selected?4:2),y+h);
            SurfFill(x,y+h-ui.px(1),x+w,y+h);
        }
        if (info&&!ui.editing) return {x+ui.px(12),cy,w-ui.px(24),color,false};
        if (slider) Track(rect,fraction,selected,muted,color);
        return {x+ui.px(selected?24:18),slider?y+ui.px(6):cy,w-ui.px(slider?116:54),color,false};
    }

    const auto& a=*ui.atlas;
    const auto& style=*a.theme;
    const bool mission=b.action==kMapInfo;
    const bool danger=b.action==kDisconnect || b.action==kQuit;
    const bool quiet=muted||!b.visible;
    const bool active=selected&&!quiet&&!ui.editing;
    const bool bright=active&&!slider&&!info;
    const int alpha=b.visible?255:88;
    const int nudge=pressed?ui.px(2):0;
    const int head=slider?h-ui.px(26):h;
    // The document's default 5% is a color wash. Explicit item opacity
    // overrides the material, including a fully transparent button.
    const bool stock=b.opacity<0 && l.opacity==5;
    const Part base=mission?Part::Mission:info?Part::Info:slider?Part::Slider:danger?Part::Danger:Part::Row;
    if (bg && opacity) {
        int strength=stock?alpha:alpha*opacity/100;
        if (b.parent>=0) strength=int(strength*(.55f+.45f*ui.reveal));
        Plate(base,rect,white,strength);
        if (bg>1) {
            Tint(fill,alpha*opacity/100);
            SurfFill(x,y,x+w,y+h);
        }
    }
    if (bright) {
        const auto tone=pressed?RGB(218,221,226):white;
        Plate(Part::Hover,rect,tone,255,danger);
        if (!pressed) Glint(rect);
    }
    if (active && (!bright||l.accent!=6)) {
        Tint(l.accent==6?style.accent:accent,225);
        SurfFill(x+ui.px(7),y+ui.px(9),x+ui.px(10),y+h-ui.px(9));
    } else if (l.transparentBorder && (!bg||!opacity) && !bright) {
        Tint(color,100);
        SurfFill(x,y,x+ui.px(2),y+h);
    }
    auto text=quiet?style.shade:bright?style.activeInk:b.textRgb>=0?color:danger?style.danger:style.ink;
    // Carry the player's group colors in the glyphs without overpowering the theme.
    auto icon=quiet||bright||danger?text:style.accent;
    if (!quiet&&!bright&&!danger && b.color>0 && b.color<6)
        icon=RGB((GetRValue(icon)*2+GetRValue(color))/3,(GetGValue(icon)*2+GetGValue(color))/3,
                 (GetBValue(icon)*2+GetBValue(color))/3);
    const bool showIcon=w>=ui.px(slider?264:148) && head>=ui.px(24);
    const int size=std::min(head-ui.px(4),ui.px(mission?44:24));
    int left=ui.px(16);
    if (showIcon) {
        int margin=ui.px(mission?13:b.action==kClock?15:21);
        Blit(mission?a.part(Part::Emblem):a.icons[Mark(l,index)],
             {x+margin,y+(head-size)/2+nudge,size,size},mission?white:icon,alpha);
        left=margin+size+ui.px(12);
    }
    if (IsMenu(b.action) && w>=ui.px(84)) {
        const int d=ui.px(20);
        Blit(a.icons[art::IconNext],{x+w-ui.px(44)+int(active*ui.hover*ui.px(4)),y+(h-d)/2,d,d},icon,alpha);
    }
    const int right=ui.px(slider?96:IsMenu(b.action)&&w>=ui.px(84)?52:mission&&showIcon?42:b.action==kClock?14:20);
    if (!showIcon&&!slider) left=std::min(left,w/6);
    const int shift=bright?int(ui.hover*ui.px(4)):0;
    Label label{x+left+shift,y+std::max(0,(head-fontPx)/2)+nudge,std::max(0,w-left-right-ui.px(4)),text,false};
    if (slider) {
        Track(rect,fraction,active,muted,text);
        const int digits=std::min(head,ui.px(24));
        label.valueDrawn=Digits(value,x+w-ui.px(94),y+(head-digits)/2,ui.px(74),digits,
                               muted?style.shade:style.numeral);
    }
    return label;
}

// Editor chrome uses full-resolution controls even while the canvas is zoomed out.
Label ThemeTab(Box box,int theme,bool selected,bool hover,int fontPx) {
    const auto [x,y,w,h]=box;
    const auto* style=art::Style(theme);
    const COLORREF accent=style?style->accent:RGB(217,224,234);
    const COLORREF ink=style?style->activeInk:RGB(18,27,39);
    const int edge=std::max(1,h/15), pad=h/3;
    Tint(selected?accent:RGB(14,22,32),selected?250:220);
    SurfFill(x,y,x+w,y+h);
    if (hover&&!selected) {
        Tint(accent,52);
        SurfFill(x,y,x+w,y+h);
    }
    Tint(selected?ink:accent,255);
    SurfFill(x+pad,y+h/4,x+pad+edge*2,y+h-h/4);
    Tint(accent,selected||hover?255:110);
    SurfFill(x,y+h-edge,x+w,y+h);
    return {x+2*pad+edge,y+(h-fontPx)/2,w-3*pad-edge,selected?ink:white,false};
}

Label Button(Box box,int id,bool selected,bool pressed,int fontPx,COLORREF color,float scale) {
    auto [x,y,w,h]=box;
    if (!ui.atlas || ui.editing) {
        const auto u=[scale](int n){ return int(n*scale+.5f); };
        Tint(color,selected?65:24); SurfFill(x,y,x+w,y+h);
        Tint(color,selected?230:90); SurfFill(x,y+h-u(1),x+w,y+h);
        return {x+u(12),y+u(7),w-u(24),color,false};
    }
    const auto& a=*ui.atlas;
    const auto& style=*a.theme;
    const bool resume=id==901;
    const int key=id==900?art::IconEdit:resume?kResume:id==903?art::IconHome:
        id==902||id==904?art::IconBack:id==905?art::IconNext:0;
    const bool bright=selected||resume;
    Plate(bright?Part::Hover:Part::Row,box,pressed?RGB(217,220,226):white);
    if (selected&&!pressed) Glint(box);
    auto ink=bright?style.activeInk:id>=2100&&color==RGB(255,199,86)?style.numeral:style.ink;
    const int left=ui.px(key?resume?133:50:20),d=ui.px(22);
    if (resume&&selected) {
        const int size=ui.px(19);
        Blit(a.icons[kResume],{x+ui.px(32)+int(ui.hover*ui.px(6)),y+(h-size)/2,size,size},ink);
    }
    if (resume) Blit(a.key,{x+left-ui.px(62),y-ui.px(13)+h/2,ui.px(48),ui.px(26)},ink);
    else if (key) Blit(a.icons[key],{x+left-ui.px(32),y+(h-d)/2,d,d},bright?ink:style.accent);
    return {x+left,y+(h-fontPx)/2+(pressed?ui.px(2):0),w-left-ui.px(16),ink,false};
}
} // namespace skesc::skin
