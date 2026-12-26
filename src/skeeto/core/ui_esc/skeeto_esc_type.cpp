#include "ui_esc/skeeto_esc_type.h"
#include "settings/skeeto_escmenu_settings.h"
#include "shared/skeeto_ui_text.h"
#include "ui_esc/skeeto_escui_layout.h"
#include "bus/helpers/skeeto_surf_helpers.h"

namespace skesc {
const wchar_t* ThemeLabel(int theme) {
    const wchar_t* names[] = {UiText(UiId::EscUiClassic, L"经典"), L"AFTERMATH", L"SIGNAL", L"FROST"};
    static_assert(_countof(names) == kEscUiThemeCount);
    return names[theme];
}


bool Typography::Ensure(const Layout& layout,float canvas,float scale,bool& dirty) {
    if (SurfUiFontsHeld()) return false;
    const int requested[]={layout.bodyPx,layout.titlePx,22};
    const int current=SurfUiFontEpoch();
    bool ready=true;
    for (int i=0;i<3;++i) {
        const int height=int(requested[i]*(i==2?scale:canvas)+.5f);
        const int px=(std::clamp(height,12,192)+1)&~1;
        if (epoch!=current || sizes[i]!=px) {
            const int weight=i==1 ? 700:500;
            if (!tried[i]) {
                tried[i]=true;
                fonts[i]=SurfCreateEscMenuFont(px,weight);
                valid[i]=fonts[i]!=0;
            } else {
                valid[i]=SurfResizeEscMenuFont(fonts[i],px,weight);
            }
            sizes[i]=px;
            dirty=true;
        }
        ready=ready&&valid[i];
    }
    epoch=current;
    return ready;
}

// Keep the map identifier right-aligned. On long titles, prefer the body
// face before truncating, and leave the full label width to narrow layouts.
void Typography::Mission(int item,int x,int y,int w,int h,COLORREF ink,const wchar_t* title,const wchar_t* code) const {
    struct Metrics {
        wchar_t title[192],code[80];
        int titleWidth,codeWidth,titlePx,codePx,epoch;
    };
    static Metrics cache[kMaxItems]{};
    auto& c=cache[item];
    if (c.titlePx!=sizes[1]||c.codePx!=sizes[2]||c.epoch!=epoch||wcscmp(c.title,title)||wcscmp(c.code,code)) {
        wcscpy_s(c.title,title);
        wcscpy_s(c.code,code);
        c.titleWidth=SurfTextWFont(fonts[1],title);
        c.codeWidth=*code?SurfTextWFont(fonts[2],code):0;
        c.titlePx=sizes[1];
        c.codePx=sizes[2];
        c.epoch=epoch;
    }
    if (c.codeWidth && c.codeWidth<=w*2/5 && sizes[2]<=h) {
        SurfTextAt(fonts[2],x+w-c.codeWidth,y+(h-sizes[2])/2,ink,code);
        w-=c.codeWidth+sizes[2];
    }
    const int face=sizes[1]<=h && sizes[1]>sizes[0] && c.titleWidth<=w ? 1:0;
    Caption(112+item,x,y+std::max(0,(h-sizes[face])/2),w,ink,title,face);
}

// Fit dynamic components and editor captions only when text or geometry changes.
void Typography::Caption(int slot,int x,int y,int width,COLORREF ink,const wchar_t* text,int index) const {
    struct Fit {
        wchar_t source[192],fitted[192];
        int width,px,epoch;
        unsigned long font;
    };
    static Fit cache[112+kMaxItems]{};
    auto& c=cache[slot];
    const unsigned long font=fonts[index];
    if (c.width!=width || c.font!=font || c.px!=sizes[index] || c.epoch!=epoch || wcscmp(c.source,text)) {
        wcsncpy_s(c.source,text,_TRUNCATE);
        wcscpy_s(c.fitted,c.source);
        if (SurfTextWFont(font,c.fitted)>width) {
            auto cut=[&](int n) {
                wmemcpy(c.fitted,c.source,n);
                wcscpy_s(c.fitted+n,192-n,L"...");
                return SurfTextWFont(font,c.fitted)<=width;
            };
            int lo=0,hi=std::min(188,int(wcslen(c.source)));
            while (lo<hi) {
                int mid=(lo+hi+1)/2;
                if (cut(mid)) lo=mid;
                else hi=mid-1;
            }
            if (lo && IS_HIGH_SURROGATE(c.source[lo-1])) --lo;
            if (!cut(lo)) c.fitted[0]=0;
        }
        c.width=width;
        c.font=font;
        c.px=sizes[index];
        c.epoch=epoch;
    }
    SurfTextAt(font,x,y,ink,c.fitted);
}
} // namespace skesc
