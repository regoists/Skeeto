#include "hud/suites/common/skeeto_tactical_sheet.h"
#include "hud/suites/common/skeeto_suite_glyphs.h"
#include <shlwapi.h>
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
constexpr int sizes[] = {6,7,8,9,10,11,12,13,14,15,16,17,18,19,20,21,22,25,28,32,36,40};
Region digits[_countof(sizes)][3][_countof(LabelGlyphs)], shortTitles[_countof(MwNames)];
// Original white masks and their downsampled copies. The equipment baker reads
// this same plane so it never needs a second set of hand-copied slot masks.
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

// Surface point-samples procedural textures. Average the covered source area
// once, using empty space below the original artwork for the small print.
struct Shelf {
    int x=1, y=644, row=0;
    Region reduce(Region r,float scale) {
        const int w=int(r.w*scale+.5f), h=int(r.h*scale+.5f);
        if (x+w>=side) { y+=row+1; x=1; row=0; }
        if (y+h>=side) return r;
        Region dst{x,y,w,h};
        x+=w+1;
        row=(std::max)(row,h);
        const float dx=float(r.w)/w, dy=float(r.h)/h;
        const auto* src=coverage(r);
        for (int j=0;j<h;++j) for (int i=0;i<w;++i) {
            const float l=i*dx, t=j*dy, b=(std::min)(float(r.h),(j+1)*dy);
            const float right=(std::min)(float(r.w),(i+1)*dx);
            float sum=0;
            for (int v=int(t);v<b;++v) {
                const float weight=(std::min)(b,v+1.f)-(std::max)(t,float(v));
                for (int u=int(l);u<right;++u)
                    sum+=src[v*side+u]*weight*((std::min)(right,u+1.f)-(std::max)(l,float(u)));
            }
            alpha[(dst.y+j)*side+dst.x+i]=BYTE(sum/(dx*dy)+.5f);
        }
        return dst;
    }
};

bool bake() {
    HMODULE self=nullptr;
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
            reinterpret_cast<LPCWSTR>(&bake),&self)) return false;
    const auto resource=FindResourceW(self,L"SKEETO_TACTICAL",MAKEINTRESOURCEW(10));
    const auto* bytes=resource ? static_cast<const BYTE*>(LockResource(LoadResource(self,resource))) : nullptr;
    if (!bytes) return false;
    XhairGdiplusInit();
    XhairGdiBorrow borrow;
    if (!borrow.live) return false;
    IStream* stream=SHCreateMemStream(bytes,SizeofResource(self,resource));
    if (!stream) return false;
    const bool ok=decode(stream);
    stream->Release();
    if (!ok) return false;
    Shelf shelf;
    for (int i=0;i<_countof(sizes);++i) {
        int f=0;
        for (const auto* face : {LabelGlyphs,AmmoGlyphs,LightGlyphs}) {
            for (int c=0;c<_countof(LabelGlyphs);++c)
                digits[i][f][c]=shelf.reduce(face[c].region,sizes[i]/47.f);
            ++f;
        }
    }
    for (int i=0;i<_countof(MwNames);++i)
        shortTitles[i]=shelf.reduce(MwNames[i].region,12.f/MwNames[i].region.h);
    return true;
}

template<size_t N>
const Sprite* lookup(const Sprite (&table)[N],std::string_view id) {
    const auto* found=std::lower_bound(table,table+N,id,[](const Sprite& a,std::string_view key){return a.id<key;});
    return found!=table+N && found->id==id ? found : nullptr;
}
}

int acquire() {
    static void* surface=nullptr;
    static int epoch=-1, id=-1;
    static bool baked=false, ready=false;
    const int current=SurfUiFontEpoch();
    if (surface==g_surf && epoch==current) return ready ? id : -1;
    if (surface!=g_surf) id=-1;
    surface=g_surf;
    epoch=current;
    ready=false;
    if (!baked) baked=bake();
    if (!baked) return -1;
    if (id<0) {
        const auto factory=SurfFindRgbaTextureFactory();
        if (!factory.create) return -1;
        id=factory.create(factory.surface,true);
        if (id<0) return -1;
    }
    std::unique_ptr<DWORD[]> rgba(new (std::nothrow) DWORD[side*side]);
    if (!rgba) return -1;
    for (int i=0;i<side*side;++i) rgba[i]=0x00ffffffu | (DWORD(alpha[i])<<24);
    ready=UploadSheet(id,reinterpret_cast<const BYTE*>(rgba.get()),side,side);
    return ready ? id : -1;
}

const Glyph& glyph(char ch,DigitFace face) {
    return font(face)[glyphIndex(ch)];
}
Region digit(const Glyph& g,DigitFace face,int height) {
    if (face==DigitFace::MwHalo || height>=44) return g.region;
    const auto* end=sizes+_countof(sizes);
    auto* p=std::lower_bound(sizes,end,height);
    if (p!=sizes && (p==end || height-p[-1]<=*p-height)) --p;
    const int f=face==DigitFace::LightAmmo ? 2 : face==DigitFace::Ammo ? 1 : 0;
    return digits[p-sizes][f][glyphIndex(g.ch)];
}
Region mask(Mask key) { return masks[key]; }
const BYTE* coverage(Region r) { return alpha+r.y*side+r.x; }
const Region* sprite(std::string_view id) {
    const auto* entry=lookup(Sprites,id);
    return entry ? &entry->region : nullptr;
}
const Region* title(std::string_view id,int height) {
    const auto* entry=lookup(MwNames,id);
    if (!entry) return nullptr;
    return height<=16 ? &shortTitles[entry-MwNames] : &entry->region;
}
}
