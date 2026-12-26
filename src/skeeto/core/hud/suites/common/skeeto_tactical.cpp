#include "hud/suites/common/skeeto_tactical.h"
#include "hud/suites/common/skeeto_loadout_icons.h"
#include "hud/suites/common/skeeto_suite_canvas.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include <cmath>

namespace hud_suite::tactical {
namespace {
struct Glyph { char ch; Region region; float advance, left; int top; };
struct Sprite { std::string_view id; Region region; };
#include "hud/suites/common/skeeto_tactical_regions.inl"
#include "hud/suites/common/skeeto_tactical_alpha.inl"

struct Selection {
    int slot = -1;
    DWORD started = 0;
    float from[5]{}, current[5]{};
};
struct Owner {
    int id = 0;
    unsigned number = 0;
};
struct Session {
    Selection selection;
    const void* pawn = nullptr;
    Owner team[kTeamHudCardMax]{};
    int owners = 0;
    DWORD checked = 0;
    int down = 300, hanging = 300;
};
Session session;
float unit, edge;
int texture;
SurfOwnedHudFont names[2];

int identity(const TeamHudSlot& s) {
    return s.idleOwnerUid>0 ? s.idleOwnerUid : s.userid>0 ? s.userid : -s.ent;
}

// Keep the number of a returning player even if their display row moved.
// The owner set is small and is rebuilt only when the visible roster changes.
void updateBadges() {
    const TeamHudSlot* rows[kTeamHudCardMax]{};
    const int n = teammates(rows);
    auto& team = session.team;
    bool changed = n!=session.owners;
    for (int i=0; i<n && !changed; ++i) changed = team[i].id!=identity(*rows[i]);
    if (!changed) return;
    Owner next[kTeamHudCardMax]{};
    bool used[kTeamHudCardMax+2]{};
    for (int i=0; i<n; ++i) {
        next[i].id = identity(*rows[i]);
        for (int j=0; j<session.owners; ++j)
            if (team[j].id==next[i].id && !used[team[j].number]) {
                next[i].number=team[j].number;
                used[team[j].number]=true;
                break;
            }
    }
    unsigned free=2;
    for (int i=n-1; i>=0; --i) {
        if (!next[i].number) {
            while (used[free]) ++free;
            next[i].number=free++;
        }
        team[i]=next[i];
    }
    session.owners=n;
}

int px(float x) { return int(x*unit+.5f); }
Region bounds(float x,float y,float w,float h) {
    const int l=px(x), t=px(y);
    return {l,t,(std::max)(1,px(x+w)-l),(std::max)(1,px(y+h)-t)};
}
COLORREF rgb(DWORD argb) { return RGB((argb>>16)&255,(argb>>8)&255,argb&255); }

// Each strip ends exactly where the original y shear crosses a pixel boundary.
// The loop scales with the rise, not with every horizontal pixel.
void paint(int id, float u, float v, float s, float t, float x, float y, float w, float h,
           DWORD color, float pivot) {
    if (!(color>>24) || w<=0 || h<=0) return;
    const int left=px(x), rightX=(std::max)(left+1,px(x+w));
    const int top=px(y), bottom=(std::max)(top+1,px(y+h));
    tint(rgb(color),color>>24);
    for (int a=left,b; a<rightX; a=b) {
        const int rise=pivot<0 ? 0 : int((a-unit*pivot)*slope+.5f);
        b=pivot<0 ? rightX : std::clamp(int(unit*pivot+(rise+.5f)/slope+.5f),a+1,rightX);
        const int endY=top-rise;
        if (id<0) {
            SurfFill(a,endY,b,bottom-rise);
        } else {
            const float perPixel=(s-u)/(rightX-left);
            if (!SurfDrawTexturedUv(a,endY,b,bottom-rise,id,u+(a-left)*perPixel,v,u+(b-left)*perPixel,t)) {
                if (id==texture) ui.atlas=nullptr;
                return;
            }
        }
    }
}
void region(Region r, float x, float y, float w, float h, DWORD color, float tilt=-1) {
    paint(texture,(r.x-.5f)/1023,(r.y-.5f)/1023,(r.x+r.w-.5f)/1023,(r.y+r.h-.5f)/1023,
          x,y,w,h,color,tilt);
}
const Glyph& glyph(char ch,DigitFace face) {
    const auto* font=face==DigitFace::LightAmmo ? LightGlyphs : face==DigitFace::MwHalo ? MwHaloGlyphs :
                     face==DigitFace::Ammo ? AmmoGlyphs : LabelGlyphs;
    return font[ch>='0' && ch<='9' ? ch-'0' : ch=='/' ? 10 : 11];
}
template<size_t N>
const Region* lookup(const Sprite (&table)[N], std::string_view id) {
    const auto* end=table+N;
    const auto* found=std::lower_bound(table,end,id,[](const Sprite& a,std::string_view key){return a.id<key;});
    return found!=end && found->id==id ? &found->region : nullptr;
}
}

void prepare(bool continuing) {
    texture=SurfHudMat("skeeto/hud/tactical");
    int w,h;
    if (texture>=0 && (!SurfHudMatSize(texture,&w,&h) || w!=1024 || h!=1024)) texture=-1;
    if (!continuing) session={};
    unit=ui.h*ui.scale/480.f;
    edge=ui.w*ui.scale/unit;
    const void* pawn=ui.self ? ui.self->sampledPawn : nullptr;
    if (session.pawn!=pawn) {
        session.pawn=pawn;
        session.selection={};
    }
    if (ui.suite->id==HudSuite::Mw4) updateBadges();
}
float scale() { return unit; }
float right() { return edge; }
unsigned badge(const TeamHudSlot& s) {
    if (&s==ui.self) return 1;
    const int id=identity(s);
    for (int i=0; i<session.owners; ++i)
        if (session.team[i].id==id) return session.team[i].number;
    return 2;
}
int maxHealth(const TeamHudSlot& s) {
    if (!s.incap && !s.hanging) return s.maxHp>0 ? s.maxHp : 100;
    if (!session.checked || ui.now-session.checked>=1000u) {
        session.checked=ui.now;
        session.down=CvarGetIntRange("survivor_incap_health",1,99999,300);
        session.hanging=CvarGetIntRange("survivor_ledge_grab_health",1,99999,300);
    }
    return s.hanging ? session.hanging : session.down;
}
void select(int slot) {
    auto& a=session.selection;
    if (a.slot!=slot) {
        std::copy_n(a.current,5,a.from);
        a.started=a.slot>=0 && slot>=0 ? ui.now : 0;
        a.slot=slot;
    }
    const float left=a.started ? 1.f-(std::min)(1.f,(ui.now-a.started)/125.f) : 0.f;
    for (int i=0;i<5;++i) {
        const float goal=slot==i ? 1.f : 0.f;
        a.current[i]=goal+(a.from[i]-goal)*left*left;
    }
}
float weight(int slot) { return session.selection.current[slot]; }
DWORD mixColor(DWORD from, DWORD to, float t) {
    DWORD result=0;
    for (int shift=0;shift<32;shift+=8) {
        const float a=float((from>>shift)&255), b=float((to>>shift)&255);
        result|=DWORD(a+(b-a)*t+.5f)<<shift;
    }
    return result;
}
DWORD fade(DWORD argb, float t) { return (argb&0xffffff) | (DWORD((argb>>24)*t+.5f)<<24); }

void quad(float x,float y,float w,float h,DWORD color,Mask mask,float pivot) {
    if (texture<0) {
        if (mask==MwAmmoLight || mask==MwGlow) return;
        if (mask==TemporaryHealthStrip || mask==MwSelectionShade) color=fade(color,.52f);
        mask=WhitePixel;
    }
    if (mask==WhitePixel) paint(-1,0,0,1,1,x,y,w,h,color,pivot);
    else region(masks[mask],x,y,w,h,color,pivot);
}
float textWidth(std::string_view value,float size,DigitFace face) {
    float w=0;
    for (char ch : value) w+=glyph(ch,face).advance;
    return w*size/64;
}
template<class Draw>
static void glyphs(std::string_view value,float size,float x,float middle,DigitFace face,Draw draw) {
    const float factor=size/64;
    for (char ch : value) {
        const auto& g=glyph(ch,face);
        draw(g,x+g.left*factor,middle+size*.36f+g.top*factor,g.region.w*factor,g.region.h*factor);
        x+=g.advance*factor;
    }
}
void text(std::string_view value,float size,DWORD color,float x,float middle,DigitFace face,float pivot) {
    if (texture<0) {
        if (!ui.atlas || face==DigitFace::MwHalo || value.empty()) return;
        // Draw the nearest baked size at 1:1. A centered run also keeps narrow
        // digits such as 11 from overlapping when the external face is absent.
        const int height=px(size*.74f);
        int tier=13;
        for (int candidate : heights) {
            if (ui.atlas->numbers[candidate][0].h<=height) { tier=candidate; break; }
        }
        const auto& zero=ui.atlas->numbers[tier][0];
        int left=px(x)+(px(textWidth(value,size,face))-int(value.size())*zero.w)/2;
        const int cy=px(middle-(pivot<0 ? 0.f : (x-pivot)*slope));
        for (char ch : value) {
            if (!ui.atlas) break;
            if (ch>='0' && ch<='9') {
                const auto r=ui.atlas->numbers[tier][ch-'0'];
                blit(r,left,cy-r.h/2,r.w,r.h,rgb(color),color>>24);
            } else {
                const int cx=left+zero.w/2, half=(std::max)(1,zero.h/3);
                tint(rgb(color),color>>24);
                if (ch=='/') SurfFill(cx,cy-half,cx+1,cy+half);
                else SurfFill(cx-half,cy,cx+half,cy+1);
            }
            left+=zero.w;
        }
        return;
    }
    glyphs(value,size,x,middle,face,[=](const Glyph& g,float l,float t,float w,float h) {
        region(g.region,l,t,w,h,color,pivot);
    });
}

Plate::Plate(BYTE* data,const Atlas& atlas,Region slot,float x,float y,float w,float h)
    : pixels(data),stride(atlas.width),tile(slot),screen(bounds(x,y,w,h)) {
    tile.w=(std::min)(tile.w,screen.w);
    tile.h=(std::min)(tile.h,screen.h);
}

// Sample the original white VMT masks at the centres of the destination pixels.
static int opacity(const BYTE* alpha,Region src,int x,int y,int w,int h) {
    const float u=std::clamp((x+.5f)*src.w/w-.5f,0.f,float(src.w-1));
    const float v=std::clamp((y+.5f)*src.h/h-.5f,0.f,float(src.h-1));
    const int l=int(u), r=(std::min)(l+1,src.w-1);
    auto row=[&](int i) {
        const BYTE* p=alpha+i*src.w;
        return p[l]+(p[r]-p[l])*(u-l);
    };
    const float top=row(int(v)), bottom=row((std::min)(int(v)+1,src.h-1));
    return int(top+(bottom-top)*(v-int(v))+.5f);
}

// Match the live HUD's linear blending. Mixing the encoded bytes directly
// darkens the amber highlight as the last animated frame becomes a plate.
struct PlateColors {
    static constexpr int steps=4096;
    float linear[256];
    BYTE srgb[steps+1];
    PlateColors() {
        for (int i=0;i<256;++i) {
            const float v=i/255.f;
            linear[i]=steps*(v<=.04045f ? v/12.92f : powf((v+.055f)/1.055f,2.4f));
        }
        for (int i=0;i<=steps;++i) {
            const float v=float(i)/steps;
            srgb[i]=BYTE(255*(v<=.0031308f ? 12.92f*v : 1.055f*powf(v,1.f/2.4f)-.055f)+.5f);
        }
    }
};

void Plate::layer(float x,float y,float w,float h,DWORD color,const BYTE* alpha,Region mask) const {
    static const PlateColors table;
    // Snap the two absolute edges just as paint() does. A capped atlas may
    // need to scale down the resulting rectangle on very tall canvases.
    const auto b=bounds(x,y,w,h);
    auto tx=[&](int i){ return ((i-screen.x)*tile.w+screen.w/2)/screen.w; };
    auto ty=[&](int i){ return ((i-screen.y)*tile.h+screen.h/2)/screen.h; };
    const int l=tx(b.x), t=ty(b.y);
    const int r=(std::max)(l+1,tx(b.x+b.w)), end=(std::max)(t+1,ty(b.y+b.h));
    const BYTE ink[]={BYTE(color>>16),BYTE(color>>8),BYTE(color)};
    for (int j=(std::max)(0,t); j<(std::min)(end,tile.h); ++j) {
        BYTE* row=pixels+4*((tile.y+j)*stride+tile.x);
        for (int i=(std::max)(0,l); i<(std::min)(r,tile.w); ++i) {
            BYTE* dst=row+4*i;
            int a=color>>24;
            if (alpha) a=(a*opacity(alpha,mask,i-l,j-t,r-l,end-t)+127)/255;
            if (!a) continue;
            // SurfSetTextureRGBA takes straight RGBA, including at overlaps.
            const int under=(dst[3]*(255-a)+127)/255, out=a+under;
            for (int c=0;c<3;++c) {
                if (!under) dst[c]=ink[c];
                else {
                    const float sum=table.linear[ink[c]]*a+table.linear[dst[c]]*under;
                    dst[c]=table.srgb[int(sum/out+.5f)];
                }
            }
            dst[3]=BYTE(out);
        }
    }
}
void Plate::quad(float x,float y,float w,float h,DWORD color,Mask mask) const {
    if (!pixels) return tactical::quad(x,y,w,h,color,mask);
    const BYTE* alpha=mask==MwSelectionShade ? alphaMwSelectionShade : mask==MwGlow ? alphaMwGlow : nullptr;
    layer(x,y,w,h,color,alpha,masks[mask]);
}
void Plate::text(std::string_view digits,float size,DWORD color,float x,float middle) const {
    if (!pixels) return tactical::text(digits,size,color,x,middle);
    glyphs(digits,size,x,middle,DigitFace::Label,[&](const Glyph& g,float l,float t,float w,float h) {
        layer(l,t,w,h,color,slotDigits[g.ch-'0'],g.region);
    });
}
void plate(Region r,float x,float y,float w,float h,DWORD color) {
    const auto b=bounds(x,y,w,h);
    blit(r,b.x,b.y,b.w,b.h,rgb(color),color>>24);
}
bool dual(const TeamHudSlot& me) { return loadoutDual(me); }
void item(int kind,const char* melee,bool pair,float x,float y,float w,float h,bool center) {
    if (drawLoadoutIcon(px(x),px(y),px(w),px(h),kind,melee,pair,center)) return;
    if (texture<0) {
        const float k=unit/ui.scale;
        if (!label(ui.micro,int(x*k),int((y+h/2)*k),int(w*k),TeamHudWepLabel(kind),Paper))
            text("?",8,0xffbacdd5,x+w/2-2,y+h/2);
        return;
    }
    const auto* r=lookup(Sprites,loadoutId(kind,melee,pair));
    if (!r) { text("?",8,0xffbacdd5,x,y+h/2); return; }
    const float k=(std::min)(w/r->w,h/r->h);
    region(*r,x+(center?(w-r->w*k)*.5f:0),y+(h-r->h*k)*.5f,r->w*k,r->h*k,0xffe5f1f7);
}
void title(int kind,const char* melee,bool pair,float rightX,float y) {
    if (kind==TW_None) return;
    const auto* r=lookup(MwNames,loadoutId(kind,melee,pair));
    if (texture>=0 && r && !g_uiEnglish.load(std::memory_order_relaxed)) {
        const float k=(std::min)(8.f/r->h,78.f/r->w);
        region(*r,rightX-r->w*k,y,r->w*k,r->h*k,0xffedf8fc);
    } else {
        const float k=unit/ui.scale;
        label(ui.caption,int((rightX-78)*k),int((y+4)*k),int(78*k),TeamHudWepLabel(kind),Paper,true);
    }
}

void portrait(const TeamHudSlot& s,float x,float y,float w,float h,float pivot) {
    const int id=TeamHudBindPlayerFace(s.steamAccount,s.character,s.incap);
    if (id>=0) paint(id,0,0,1,1,x,y,w,h,s.dead ? 0x99aaaaaa : 0xffddddda,pivot);
    else quad(x,y,w,h,0x6020262a,WhitePixel,pivot);
}

void name(const TeamHudSlot& member,float x,float cy,float w,float h,DWORD color,float pivot) {
    const bool tilted=pivot>=0;
    const bool large=tilted && &member==ui.self;
    auto& font=names[large];
    if (!SurfAcquireOwnedHudFont(font,(std::max)(10,px(h*.78f)),500,
            kFontFlagAntiAlias|kFontFlagDropShadow)) return;
    wchar_t buf[48]{};
    const auto* base=member.name[0] ? member.name : TeamHudCharName(member.character);
    // Keep a pin or rescue visible even when the end of a long name is clipped.
    if (const auto* state=status(member)) {
        swprintf_s(buf,L"%s  %s",state,base);
        base=buf;
    }
    // Non-tilted labels go straight through the suite's width and voice logic.
    const float factor=unit/ui.scale;
    if (!tilted) {
        survivorLabel(member,font,int(x*factor+.5f),int(cy*factor+.5f),int(w*factor),base,rgb(color));
        return;
    }
    // Cache measured character boundaries. Step the baseline by one pixel per
    // strip, keeping surrogate pairs intact and avoiding a new texture per name.
    struct Caption {
        unsigned long font;
        int epoch, width, count;
        wchar_t source[48];
        struct Run { int x; wchar_t text[48]; } runs[24];
    };
    static Caption labels[kTeamHudCardMax+1]{};
    const bool mic=speaking(member) && ui.atlas;
    const int extent=px(h*1.3f), limit=px(w)-(mic ? extent+3 : 0);
    auto& saved=labels[badge(member)-1];
    if (saved.font!=font.handle || saved.width!=limit || saved.epoch!=font.epoch || wcscmp(saved.source,base)) {
        saved.font=font.handle; saved.epoch=font.epoch; saved.width=limit; saved.count=0;
        wcscpy_s(saved.source,base);
        int cursor=0;
        for (auto p=base; *p && saved.count<int(_countof(saved.runs)); ) {
            const int len=IS_HIGH_SURROGATE(p[0]) && IS_LOW_SURROGATE(p[1]) ? 2 : 1;
            wchar_t cluster[3]={p[0],len==2?p[1]:wchar_t(0),0};
            const int advance=SurfTextWFont(font.handle,cluster);
            if (cursor+advance>limit) break;
            if (!saved.count || (cursor-saved.runs[saved.count-1].x)*slope>=1.f) {
                auto& row=saved.runs[saved.count++];
                row.x=cursor;
                row.text[0]=0;
            }
            wcscat_s(saved.runs[saved.count-1].text,cluster);
            cursor+=advance;
            p+=len;
        }
    }
    for (int i=0;i<saved.count;++i) {
        const auto& run=saved.runs[i];
        SurfTextAt(font.handle,px(x)+run.x,px(cy-(x-pivot)*slope)-int(run.x*slope+.5f)-font.linePx/2,rgb(color),run.text);
    }
    if (mic) {
        const auto r=ui.atlas->voice[(ui.now/220u)%2];
        blit(r,px(x)+limit+2,px(cy-(x+w-pivot)*slope)-px(h)/2,extent,px(h),RGB(255,255,255),255);
    }
}
}
