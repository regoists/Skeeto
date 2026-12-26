#pragma once
#include <Windows.h>

namespace Gdiplus { class Graphics; }

namespace skmain { struct Motion; }
namespace skmainart {
enum class Part;
using Paint = void (*)(Gdiplus::Graphics&);
struct Style {
    const wchar_t* name;
    Paint panorama,wordmark;
    COLORREF ink,accent,light,shadow,alert;
    int radius,cut;
    // Artists can supply plates, edge artwork and a motion sprite. Return
    // false to retain the common atlas treatment for the current part.
    bool (*finish)(Gdiplus::Graphics&,Part,int,int)=nullptr;
    void (*animate)(const skmain::Motion&)=nullptr;
};

void Alpine(Gdiplus::Graphics&);
void Transmission(Gdiplus::Graphics&);
void Exodus(Gdiplus::Graphics&);

// Transparent 560 x 96 stamps. The atlas owns the graphics state and transform.
void AftermathMark(Gdiplus::Graphics&);
void SignalMark(Gdiplus::Graphics&);
void FrostMark(Gdiplus::Graphics&);

namespace regalia {
void Panorama(Gdiplus::Graphics&);
void Mark(Gdiplus::Graphics&);
bool Finish(Gdiplus::Graphics&,Part,int,int);
void Animate(const skmain::Motion&);
}
namespace rush {
void Panorama(Gdiplus::Graphics&);
void Mark(Gdiplus::Graphics&);
bool Finish(Gdiplus::Graphics&,Part,int,int);
void Animate(const skmain::Motion&);
}
namespace bloom {
void Panorama(Gdiplus::Graphics&);
void Mark(Gdiplus::Graphics&);
bool Finish(Gdiplus::Graphics&,Part,int,int);
void Animate(const skmain::Motion&);
}

// Persisted order, append only. Theme 0 is the localized classic UI without an atlas.
inline constexpr Style looks[]={
    {L"AFTERMATH",Exodus,AftermathMark,RGB(255,244,213),RGB(255,185,66),RGB(255,225,133),RGB(30,23,22),RGB(255,130,103),0,0},
    {L"SIGNAL",Transmission,SignalMark,RGB(244,250,238),RGB(85,251,203),RGB(174,255,223),RGB(6,28,36),RGB(255,134,117),0,8},
    {L"FROST",Alpine,FrostMark,RGB(240,249,255),RGB(132,223,255),RGB(213,246,255),RGB(10,25,50),RGB(255,157,171),8,0},
    {L"REGALIA",regalia::Panorama,regalia::Mark,RGB(255,245,220),RGB(255,211,128),RGB(255,239,188),
        RGB(6,27,30),RGB(255,143,125),3,0,regalia::Finish,regalia::Animate},
    {L"RUSH",rush::Panorama,rush::Mark,RGB(241,248,255),RGB(216,255,43),RGB(239,255,172),
        RGB(7,15,40),RGB(255,142,127),0,11,rush::Finish,rush::Animate},
    {L"BLOOM",bloom::Panorama,bloom::Mark,RGB(255,245,252),RGB(255,181,210),RGB(255,226,237),
        RGB(38,19,49),RGB(255,149,156),10,0,bloom::Finish,bloom::Animate}
};
} // namespace skmainart
