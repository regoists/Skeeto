#pragma once
#include <Windows.h>

namespace Gdiplus { class Graphics; }

namespace skmainart {
using Paint = void (*)(Gdiplus::Graphics&);
struct Style {
    const wchar_t* name;
    Paint panorama,wordmark;
    COLORREF ink,accent,light,shadow,alert;
    int radius,cut;
};

void Alpine(Gdiplus::Graphics&);
void Transmission(Gdiplus::Graphics&);
void Exodus(Gdiplus::Graphics&);

// Transparent 560 x 96 stamps. The atlas owns the graphics state and transform.
void AftermathMark(Gdiplus::Graphics&);
void SignalMark(Gdiplus::Graphics&);
void FrostMark(Gdiplus::Graphics&);

// Persisted order, append only. Theme 0 is the localized classic UI without an atlas.
inline constexpr Style looks[]={
    {L"AFTERMATH",Exodus,AftermathMark,RGB(255,244,213),RGB(255,185,66),RGB(255,225,133),RGB(30,23,22),RGB(255,130,103),0,0},
    {L"SIGNAL",Transmission,SignalMark,RGB(244,250,238),RGB(85,251,203),RGB(174,255,223),RGB(6,28,36),RGB(255,134,117),0,8},
    {L"FROST",Alpine,FrostMark,RGB(240,249,255),RGB(132,223,255),RGB(213,246,255),RGB(10,25,50),RGB(255,157,171),8,0}
};
} // namespace skmainart
