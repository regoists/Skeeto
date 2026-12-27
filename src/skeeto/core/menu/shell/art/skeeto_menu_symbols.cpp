#include "menu/shell/art/skeeto_menu_art.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include <initializer_list>

namespace skmenuart {

// A single folded strip with opposite bevels. The notches in the two ends
// remain open even when the mark is smaller than the source artwork.
void Monogram(Gdiplus::Graphics& g,const Theme& theme) {
    using namespace Gdiplus;
    auto shade=[](COLORREF c,int white) {
        auto tint=[&](int v) { return BYTE(v+(white>0 ? 255-v : v)*white/100); };
        return Color(tint(GetRValue(c)),tint(GetGValue(c)),tint(GetBValue(c)));
    };
    auto face=[&](Color c,std::initializer_list<Point> points) {
        SolidBrush brush(c);
        g.FillPolygon(&brush,points.begin(),int(points.size()));
    };
    face(shade(theme.accent,-42),{{3,16},{16,3},{25,3},{13,16}});
    face(shade(theme.accent,0),{{9,10},{16,3},{39,3},{32,10}});
    face(shade(theme.accent,70),{{16,3},{39,3},{23,5},{12,7}});
    face(shade(theme.secondary,-30),{{26,24},{37,24},{24,37},{16,37}});
    face(shade(theme.secondary,0),{{1,37},{8,30},{31,30},{24,37}});
    face(shade(theme.secondary,63),{{8,30},{30,30},{17,32},{5,33}});
    face(shade(theme.accent,0),{{3,16},{14,14},{30,17},{37,24},{26,26},{10,23}});
    face(shade(theme.accent,85),{{3,16},{14,14},{30,17},{37,24}});
}

// Bind to destinations, never translated labels or the current page order.
int SymbolIndex(int targetPage) {
    switch (targetPage) {
    case kMenuPagePhilosophy:       return Vision;
    case kMenuPageSponsor:          return SupportHeart;
    case kMenuPageSearch:           return SearchLens;
    case kMenuPageHitFeedback:      return Hit;
    case kMenuPageCrosshairHub:     return Reticle;
    case kMenuPageCustomHudHub:     return Pulse;
    case kMenuPageWorldHud:         return Globe;
    case kMenuPageHudSuites:        return Layers;
    case kMenuPageGameUi:           return Layout;
    case kMenuPageSkeetoScript:     return Script;
    case kMenuPageFastLoad:         return Boost;
    case kMenuPageBackgroundEngine: return Landscape;
    case kMenuPageNavigation:       return Compass;
    case kMenuPageSupplyRadar:      return Sweep;
    case kMenuPageViewModel:        return Sidearm;
    case kMenuPageSoundVolume:      return Mixer;
    case kMenuPageCombatVisual:     return Eye;
    case kMenuPageClientConvenience:return Repair;
    case kMenuPageCrashGuard:       return Shield;
    case kMenuPagePluginPlatform:   return Plugin;
    case kMenuPageMacros:           return KeyMacro;
    case kMenuPageNecolaStartup:    return Chain;
    case kMenuPageLocalListen:      return Server;
    case kMenuPageCareerArchive:    return Trophy;
    case kMenuPageMenuStyle:        return BrushTip;
    case -1:                       return Document;
    case kMenuPageHelpDebug:        return About;
    default:                       return Generic;
    }
}

// The atlas tints these masks at draw time. Keep the silhouettes legible
// without internal color differences at a typical 17-20 px display size.
void Symbol(Gdiplus::Graphics& g,int index) {
    using namespace Gdiplus;
    const Color white(255,255,255);
    SolidBrush ink(white);
    Pen pen(white,2.25f);
    pen.SetLineJoin(LineJoinRound);
    pen.SetLineCap(LineCapRound,LineCapRound,DashCapFlat);
    auto path=[&](std::initializer_list<Point> p){g.DrawLines(&pen,p.begin(),int(p.size()));};
    auto solid=[&](std::initializer_list<Point> p){g.FillPolygon(&ink,p.begin(),int(p.size()));};
    auto ring=[&](int x,int y,int d){g.DrawEllipse(&pen,x,y,d,d);};
    auto dot=[&](int x,int y,int d){g.FillEllipse(&ink,x,y,d,d);};
    auto bar=[&](int x,int y,int w,int h){g.FillRectangle(&ink,x,y,w,h);};
    switch (index) {
    case SupportHeart: {
        GraphicsPath heart;
        heart.AddBezier(12,22,9,19,1,14,1,8);
        heart.AddBezier(1,8,1,2,8,0,12,6);
        heart.AddBezier(12,6,16,0,23,2,23,8);
        heart.AddBezier(23,8,23,14,15,19,12,22);
        heart.CloseFigure();
        g.FillPath(&ink,&heart);
        break;
    }
    case Vision:
        solid({{10,1},{13,10},{21,13},{13,16},{10,23},{7,16},{1,13},{7,10}});
        solid({{19,1},{20,4},{23,5},{20,6},{19,9},{18,6},{15,5},{18,4}});
        break;
    case SearchLens:
        pen.SetWidth(2.8f);
        ring(3,3,13);
        pen.SetWidth(3.8f);
        path({{15,15},{21,21}});
        break;
    case Hit:
        solid({{1,4},{4,1},{10,9},{9,10}});
        solid({{14,9},{20,1},{23,4},{15,10}});
        solid({{1,20},{9,14},{10,15},{4,23}});
        solid({{14,15},{15,14},{23,20},{20,23}});
        solid({{12,9},{15,12},{12,15},{9,12}});
        break;
    case Reticle:
        ring(4,4,16);
        bar(11,1,2,6); bar(11,17,2,6);
        bar(1,11,6,2); bar(17,11,6,2);
        dot(10,10,4);
        break;
    case Pulse:
        path({{2,9},{2,4},{22,4},{22,9}});
        path({{2,16},{2,20},{22,20},{22,16}});
        path({{2,13},{7,13},{10,8},{13,16},{16,12},{22,12}});
        break;
    case Globe:
        ring(2,2,20);
        pen.SetWidth(1.9f);
        g.DrawEllipse(&pen,8,2,8,20);
        bar(2,11,20,2);
        break;
    case Layers:
        solid({{1,7},{12,1},{23,7},{12,13}});
        path({{3,12},{12,17},{21,12}});
        path({{3,17},{12,22},{21,17}});
        break;
    case Layout:
        g.DrawRectangle(&pen,2,3,20,18);
        bar(2,4,20,4); bar(9,8,2,13);
        break;
    case Script:
        pen.SetWidth(2.7f);
        path({{6,7},{2,12},{6,17}});
        path({{18,7},{22,12},{18,17}});
        path({{14,4},{10,20}});
        break;
    case Boost:
        solid({{14,1},{22,1},{15,10},{22,10},{7,23},{11,14},{5,14}});
        bar(2,6,5,2); bar(1,17,6,2);
        break;
    case Landscape:
        g.DrawRectangle(&pen,2,4,20,16);
        dot(5,7,4);
        solid({{2,20},{8,13},{11,16},{17,8},{22,15},{22,20}});
        break;
    case Compass:
        solid({{1,11},{22,2},{14,23},{12,14},{17,7},{10,12}});
        break;
    case Sweep:
        g.DrawArc(&pen,2,2,20,20,0,259);
        g.DrawArc(&pen,7,7,10,10,13,234);
        solid({{12,12},{17,2},{20,5},{23,9}});
        dot(10,10,4);
        break;
    case Sidearm:
        solid({{2,4},{23,4},{22,10},{11,10},{8,21},{2,21},{5,11},{1,10}});
        path({{10,15},{15,15},{17,10}});
        bar(18,2,3,3);
        break;
    case Mixer:
        for (int x : {4,12,20}) {
            bar(x-1,2,2,20);
            int y=x==4?9:x==12?16:6;
            dot(x-3,y-3,6);
        }
        break;
    case Eye:
        g.DrawBezier(&pen,2,12,8,2,16,2,22,12);
        g.DrawBezier(&pen,2,12,8,22,16,22,22,12);
        dot(8,8,8);
        break;
    case Repair:
        solid({{18,2},{14,6},{18,10},{22,6},{22,11},{18,15},{14,15},
               {6,23},{1,18},{9,10},{9,6},{13,2}});
        break;
    case Shield: {
        GraphicsPath mask(FillModeAlternate);
        Point outer[]={{12,1},{22,5},{21,14},{18,19},{12,23},{6,19},{3,14},{2,5}};
        Point check[]={{5,12},{7,10},{10,13},{17,6},{19,8},{10,17}};
        mask.AddPolygon(outer,int(_countof(outer)));
        mask.AddPolygon(check,int(_countof(check)));
        g.FillPath(&ink,&mask);
        break;
    }
    case Chain: {
        auto state=g.Save();
        g.TranslateTransform(12.f,12.f);
        g.RotateTransform(-45.f);
        pen.SetWidth(2.7f);
        for (int side=0;side<2;++side) {
            g.DrawArc(&pen,2,-5,10,10,-90,180);
            path({{7,-5},{1,-5}});
            path({{7,5},{1,5}});
            g.RotateTransform(180.f);
        }
        path({{-5,0},{5,0}});
        g.Restore(state);
        break;
    }
    case Server:
        for (int y : {3,14}) {
            g.DrawRectangle(&pen,2,y,20,7);
            dot(5,y+2,3); bar(12,y+2,7,2);
        }
        break;
    case Trophy:
        solid({{5,2},{19,2},{18,10},{15,15},{9,15},{6,10}});
        path({{6,5},{2,5},{2,9},{6,13},{9,13}});
        path({{18,5},{22,5},{22,9},{18,13},{15,13}});
        bar(10,14,4,6); bar(6,19,12,3);
        break;
    case BrushTip:
        solid({{8,12},{19,1},{23,5},{12,16}});
        solid({{1,21},{4,18},{5,15},{7,14},{11,18},{9,21},{6,22}});
        break;
    case Document:
        path({{4,2},{14,2},{20,8},{20,22},{4,22},{4,2}});
        solid({{13,2},{13,9},{20,9}});
        bar(7,11,10,2); bar(7,16,7,2);
        break;
    case About:
        ring(2,2,20);
        dot(10,5,4); bar(10,11,4,7);
        break;
    case Plugin:
        bar(6,1,3,7); bar(15,1,3,7);
        solid({{3,7},{21,7},{21,10},{19,10},{19,14},{15,18},
               {14,18},{14,23},{10,23},{10,18},{9,18},{5,14},{5,10},{3,10}});
        break;
    case KeyMacro:
        path({{9,18},{2,18},{2,4},{22,4},{22,11}});
        for (int x : {5,10,15}) bar(x,7,3,3);
        bar(5,12,7,2);
        solid({{14,12},{23,17},{14,22}});
        break;
    default:
        for (int x : {3,14}) for (int y : {3,14}) bar(x,y,7,7);
        break;
    }
}
} // namespace skmenuart
