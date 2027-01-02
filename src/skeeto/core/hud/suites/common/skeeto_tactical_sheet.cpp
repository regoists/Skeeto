#include "hud/suites/common/skeeto_tactical_sheet.h"
#include "hud/suites/common/skeeto_suite_atlas.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "platform/skeeto_gdiplus_session.h"
#include <gdiplus.h>
#include <shlwapi.h>
#include <algorithm>
#include <cmath>
#include <memory>
#pragma comment(lib, "shlwapi.lib")

namespace hud_suite::tactical::sheet {
namespace {
struct Sprite { std::string_view id; Region region; };
#include "hud/suites/common/skeeto_tactical_regions.inl"

const Glyph* font(DigitFace face) {
    switch (face) {
    case DigitFace::Ammo: return AmmoGlyphs;
    case DigitFace::MwHalo: return MwHaloGlyphs;
    case DigitFace::LightAmmo: return LightGlyphs;
    default: return LabelGlyphs;
    }
}
int glyphIndex(char ch) { return ch>='0' && ch<='9' ? ch-'0' : ch=='/' ? 10 : 11; }
// Design sizes used by MW4 and BF6, plus smaller runs for long ammo counts.
// A change in the number of digits must never cause an upload during play.
PrintRow labels[]={{3.6f},{4},{5.2f},{5.7f},{6.2f},{6.5f},{7.4f},{8},{9}};
BadgeArt badges[]={{5.2f},{5.7f},{9.1f},{10.f}};
PrintRow magazines[]={{6},{8},{10.5f},{11},{14},{17},{20},{23}};
PrintRow light[]={{6},{9},{12},{14},{16},{18},{20},{22},{25}};
PrintRow halos[_countof(light)]{};
Region titles[_countof(MwNames)];
int sheetHeight=side;
// Original coverage stays immutable. Slot plates and resized type share it.
BYTE alpha[side*side];

bool decode(IStream* stream) {
    using namespace Gdiplus;
    Bitmap image(stream);
    if (image.GetLastStatus()!=Ok || image.GetWidth()!=side || image.GetHeight()!=side) return false;
    BitmapData bits{};
    const Rect rect(0,0,side,side);
    if (image.LockBits(&rect,ImageLockModeRead,PixelFormat32bppARGB,&bits)!=Ok) return false;
    for (int y=0;y<side;++y) {
        const auto* row=static_cast<const BYTE*>(bits.Scan0)+y*bits.Stride;
        for (int x=0;x<side;++x) alpha[y*side+x]=row[4*x+3];
    }
    image.UnlockBits(&bits);
    return true;
}

// Each cell is drawn at exactly its stored texel size. Pack the current
// viewport's type below the masks, leaving a gutter between neighbours.
struct Shelf {
    int x=1, y=644, row=0;
    Region place(Region src,float scale) {
        const int w=(std::max)(1,int(src.w*scale+.5f)), h=(std::max)(1,int(src.h*scale+.5f));
        if (x+w>=side) { y+=row+1; x=1; row=0; }
        Region dst{x,y,w,h};
        x+=w+1;
        row=(std::max)(row,h);
        return dst;
    }
};

template<size_t N>
void typeRows(Shelf& shelf,PrintRow (&rows)[N],DigitFace face,float unit) {
    for (auto& line : rows) {
        const int count=face==DigitFace::Label ? 12 : 10;
        for (int i=0;i<count;++i)
            line.cells[i]=shelf.place(font(face)[i].region,line.size*unit/64);
    }
}

int pack(float unit) {
    Shelf shelf;
    for (int i=0;i<_countof(light);++i) halos[i].size=light[i].size;
    typeRows(shelf,labels,DigitFace::Label,unit);
    typeRows(shelf,magazines,DigitFace::Ammo,unit);
    typeRows(shelf,light,DigitFace::LightAmmo,unit);
    typeRows(shelf,halos,DigitFace::MwHalo,unit);
    for (auto& badge : badges) {
        // Leave enough pixels for an open counter even on a short screen.
        const auto disc=masks[MwBadge];
        const float d=(std::max)(10.f,badge.size*unit);
        badge.disc=shelf.place(disc,d/disc.w);
        for (int i=1;i<=9;++i)
            badge.digits[i]=shelf.place(LabelGlyphs[i].region,d*.65f/46.f);
    }
    for (int i=0;i<_countof(MwNames);++i) {
        const auto r=MwNames[i].region;
        titles[i]=shelf.place(r,unit*(std::min)(8.f/r.h,78.f/r.w));
    }
    return shelf.y+shelf.row+1;
}

void raster(DWORD* pixels,Region r,Region dst) {
    const BYTE* src=coverage(r);
    for (int j=0;j<dst.h;++j) {
        auto* out=pixels+(dst.y+j)*side+dst.x;
        for (int i=0;i<dst.w;++i)
            out[i]=0xffffffu | (DWORD(sample(src,r,i,j,dst.w,dst.h))<<24);
    }
}

template<size_t N>
void drawRows(DWORD* pixels,const PrintRow (&rows)[N],DigitFace face) {
    for (const auto& line : rows)
        for (int i=0;i<_countof(line.cells);++i)
            if (line.cells[i].w) raster(pixels,font(face)[i].region,line.cells[i]);
}

bool bake() {
    HMODULE self=nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&bake),&self)) return false;
    const auto resource=FindResourceW(self,L"SKEETO_TACTICAL",MAKEINTRESOURCEW(10));
    const auto* bytes=resource ? static_cast<const BYTE*>(LockResource(LoadResource(self,resource))) : nullptr;
    if (!bytes) return false;
    GdiPlusInit();
    GdiPlusBorrow borrow;
    if (!borrow.live) return false;
    IStream* stream=SHCreateMemStream(bytes,SizeofResource(self,resource));
    if (!stream) return false;
    const bool ok=decode(stream);
    stream->Release();
    return ok;
}

template<size_t N>
const Sprite* lookup(const Sprite (&table)[N],std::string_view id) {
    const auto* found=std::lower_bound(table,table+N,id,[](const Sprite& a,std::string_view key){return a.id<key;});
    return found!=table+N && found->id==id ? found : nullptr;
}
}

// Share the same filter for the live glyph sheet and the precomposed
// inventory. A single bilinear tap misses thin strokes when reducing type.
int sample(const BYTE* alpha,Region src,int x,int y,int w,int h) {
    if (w<src.w || h<src.h) {
        const float dx=float(src.w)/w, dy=float(src.h)/h;
        const float l=x*dx, t=y*dy, b=(std::min)(float(src.h),(y+1)*dy);
        const float right=(std::min)(float(src.w),(x+1)*dx);
        float sum=0;
        for (int v=int(t);v<b;++v) {
            const float weight=(std::min)(b,v+1.f)-(std::max)(t,float(v));
            for (int u=int(l);u<right;++u)
                sum+=alpha[v*side+u]*weight*((std::min)(right,u+1.f)-(std::max)(l,float(u)));
        }
        return int(sum/(dx*dy)+.5f);
    }
    const float u=std::clamp((x+.5f)*src.w/w-.5f,0.f,float(src.w-1));
    const float v=std::clamp((y+.5f)*src.h/h-.5f,0.f,float(src.h-1));
    const int l=int(u), r=(std::min)(l+1,src.w-1);
    auto row=[&](int i) {
        const BYTE* p=alpha+i*side;
        return p[l]+(p[r]-p[l])*(u-l);
    };
    const float top=row(int(v)), bottom=row((std::min)(int(v)+1,src.h-1));
    return int(top+(bottom-top)*(v-int(v))+.5f);
}

int height() { return sheetHeight; }

int acquire(int screenHeight) {
    static void* surface=nullptr;
    static int epoch=-1, viewport=0, ids[]={-1,-1,-1};
    static bool baked=false;
    static int ready=-1;
    const int current=SurfUiFontEpoch();
    if (surface==g_surf && epoch==current && screenHeight==viewport) return ready;
    if (surface!=g_surf) for (auto& id : ids) id=-1;
    surface=g_surf;
    epoch=current;
    viewport=screenHeight;
    ready=-1;
    if (!baked) baked=bake();
    if (!baked) return -1;
    const int rows=pack(screenHeight/480.f);
    const int index=rows<=side ? 0 : rows<=side*2 ? 1 : 2;
    sheetHeight=side<<index;
    if (rows>sheetHeight) return -1;
    // Source procedural IDs keep the dimensions of the first upload.
    int& id=ids[index];
    if (id<0) {
        const auto factory=SurfFindRgbaTextureFactory();
        if (!factory.create) return -1;
        id=factory.create(factory.surface,true);
        if (id<0) return -1;
    }
    std::unique_ptr<DWORD[]> rgba(new (std::nothrow) DWORD[side*sheetHeight]);
    if (!rgba) return -1;
    for (int i=0;i<644*side;++i) rgba[i]=0x00ffffffu | (DWORD(alpha[i])<<24);
    std::fill(rgba.get()+644*side,rgba.get()+sheetHeight*side,0x00ffffffu);
    drawRows(rgba.get(),labels,DigitFace::Label);
    drawRows(rgba.get(),magazines,DigitFace::Ammo);
    drawRows(rgba.get(),light,DigitFace::LightAmmo);
    drawRows(rgba.get(),halos,DigitFace::MwHalo);
    for (const auto& badge : badges) {
        // Integrate the circular rim at the final diameter. The source
        // disc has a hard 32px contour, unlike the original type masks.
        const auto d=badge.disc;
        const float radius=d.w*.5f;
        for (int y=0;y<d.h;++y) for (int x=0;x<d.w;++x) {
            const float dx=x+.5f-radius, dy=y+.5f-radius;
            const float a=std::clamp(radius+.5f-sqrtf(dx*dx+dy*dy),0.f,1.f);
            rgba[(d.y+y)*side+d.x+x]=0xffffffu | (DWORD(255*a+.5f)<<24);
        }
        for (int i=1;i<=9;++i) raster(rgba.get(),LabelGlyphs[i].region,badge.digits[i]);
    }
    for (int i=0;i<_countof(titles);++i) raster(rgba.get(),MwNames[i].region,titles[i]);
    if (UploadSheet(id,reinterpret_cast<const BYTE*>(rgba.get()),side,sheetHeight)) ready=id;
    return ready;
}

const Glyph& glyph(char ch,DigitFace face) {
    return font(face)[glyphIndex(ch)];
}
template<class Row,size_t N>
static const Row& fit(const Row (&rows)[N],float size) {
    // Keep continuous layout metrics for the baseline and advances. Never
    // enlarge a narrow fitted run far enough for adjacent glyphs to collide.
    for (int i=int(N)-1;i>0;--i) if (rows[i].size<=size+.1f) return rows[i];
    return rows[0];
}
const PrintRow& row(DigitFace face,float size) {
    switch (face) {
    case DigitFace::Ammo: return fit(magazines,size);
    case DigitFace::LightAmmo: return fit(light,size);
    case DigitFace::MwHalo: return fit(halos,size);
    default: return fit(labels,size);
    }
}
Region digit(const PrintRow& line,char ch) { return line.cells[glyphIndex(ch)]; }
const BadgeArt& badgeArt(float diameter) { return fit(badges,diameter); }
Region mask(Mask key) { return masks[key]; }
const BYTE* coverage(Region r) { return alpha+r.y*side+r.x; }
const Region* sprite(std::string_view id) {
    const auto* entry=lookup(Sprites,id);
    return entry ? &entry->region : nullptr;
}
const Region* title(std::string_view id) {
    const auto* entry=lookup(MwNames,id);
    return entry ? &titles[entry-MwNames] : nullptr;
}
}
