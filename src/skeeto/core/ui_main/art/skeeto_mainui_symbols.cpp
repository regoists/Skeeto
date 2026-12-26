#include "ui_main/art/skeeto_mainui_symbols.h"

#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include <algorithm>
#include <initializer_list>
namespace Gdiplus { using std::min; using std::max; }
#include <gdiplus.h>

namespace skmainart {
namespace {
enum Glyph {
    Campaign = 1, Realism, Versus, RealismVersus, Survival, SurvivalVersus, Scavenge, Mutation,
    Solo, Lobby, Map, Power, Gear, Package, Network, Server, Trophy, Podium, Target, Favorite,
    Recent, Report, Medal, Landscape, Mixer, Rebuild, Skeeto, Profiles, Import, Export, Console,
    Workshop, Globe, Edit, Monitor, Controls, Folder, Developer, Repository, Notes, Bolt, Friends,
    Playback, Refresh, Audio, Keyboard, Back, Next
};
static_assert(Next == 48);

int FlyoutSymbol(int page, int row) {
    if (page >= 0 && page < 7) {
        const int matches[] = {Bolt, Globe, Friends, Network};
        if (row < 4) return matches[row];
        if (row == 4) return page == 0 || page == 1 || page == 4 ? Solo : Friends;
        return page == 4 && row == 5 ? Podium : 0;
    }
    if (page == 7) return Mutation;
    if (page == 8) {
        const int options[] = {Monitor, Audio, Keyboard, Friends, Controls, Network};
        return row < 6 ? options[row] : 0;
    }
    if (page == 9) return row == 0 ? Audio : Friends;
    if (page == 10) return row == 10 ? Landscape : Target;
    if (page == 11) return row == 6 ? Back : Landscape;
    return page == 14 ? Map : 0;
}
} // namespace

int Symbol(int action, int id) {
    if (action >= 100 && action <= 107) return Campaign + action - 100;
    if (action >= 300 && action < 314) return FlyoutSymbol(id, action - 300);
    // Blank slots also carry hub buttons. Keep their separate text rows clear.
    if (action == 0 && id != 0) {
        if (id >= 209 && id <= 214) return Symbol(id, id);
        switch (id) {
        case 318: return Back;
        case 319: case 549: return Next;
        case 320: case 541: return Network;
        case 321: case 553: return Server;
        case 540: case 542: return Recent;
        case 543: return Report;
        case 544: return Globe;
        case 545: case 546: return Profiles;
        case 547: return Export;
        case 548: return Import;
        default: return 0;
        }
    }
    switch (action) {
    case 0: case 916: return Lobby;
    case 1: case 900: return Server;
    case 2: case 200: case 917: return Gear;
    case 3: case 15: case 27: return Landscape;
    case 4: case 925: return Monitor;
    case 5: return Power;
    case 8: case 26: case 910: return Controls;
    case 11: return Mixer;
    case 12: return Medal;
    case 13: case 318: return Back;
    case 16: return Monitor;
    case 24: case 539: return Refresh;
    case 108: case 915: return Solo;
    case 201: return Package;
    case 202: return Trophy;
    case 203: return Podium;
    case 204: case 211: case 907: return Profiles;
    case 205: case 914: return Network;
    case 206: return Target;
    case 207: return Rebuild;
    case 208: return Edit;
    case 209: return Recent;
    case 210: return Report;
    case 212: return Notes;
    case 213: return Workshop;
    case 214: return Folder;
    case 216: return Skeeto;
    case 217: return Favorite;
    case 218: return Export;
    case 219: return Import;
    case 220: case 901: case 918: return Map;
    case 319: return Next;
    case 902: case 919: case 920: case 921: return Console;
    case 903:
        if (id == 217) return Favorite;
        if (id == 620) return Skeeto;
        return id == 621 ? Globe : Profiles;
    case 904:
        if (id == 644) return Developer;
        if (id == 645) return Repository;
        return id == 641 ? Map : Globe;
    case 905: return id == 636 ? Console : Folder;
    case 906: return id == 632 ? Package : Workshop;
    case 911: return Bolt;
    case 912: return Globe;
    case 913: case 924: case 937: return Friends;
    case 922: case 928: return Playback;
    default: return 0;
    }
}

// Draw only while baking a transparent 32-unit tile. Broad counters remain
// open at small scales. Alpha carries the detail, the menu supplies all tint.
void DrawSymbol(Gdiplus::Graphics& g, int index) {
    using namespace Gdiplus;
    SolidBrush ink(Color::White);
    Pen pen(Color::White, 2.75f);
    pen.SetLineJoin(LineJoinRound);
    pen.SetLineCap(LineCapRound, LineCapRound, DashCapRound);
    auto line = [&](std::initializer_list<Point> p) { g.DrawLines(&pen, p.begin(), int(p.size())); };
    auto face = [&](std::initializer_list<Point> p) { g.FillPolygon(&ink, p.begin(), int(p.size())); };
    auto bar = [&](int x, int y, int w, int h) { g.FillRectangle(&ink, x, y, w, h); };
    auto dot = [&](int x, int y, int r) { g.FillEllipse(&ink, x-r, y-r, 2*r, 2*r); };
    auto ring = [&](int x, int y, int r) { g.DrawEllipse(&pen, x-r, y-r, 2*r, 2*r); };
    auto arc = [&](int x, int y, int r, float a, float b) {
        g.DrawArc(&pen, x-r, y-r, 2*r, 2*r, a, b);
    };
    auto portrait = [&](int x, int y, int r) {
        dot(x,y,r);
        g.FillPie(&ink,x-2*r,y+r+3,4*r,3*r,180,180);
    };

    switch (index) {
    case Campaign: // Torn pennant, anchored in a ridgeline.
        bar(6,3,3,24);
        face({{11,4},{17,3},{23,6},{30,5},{25,11},{29,17},{21,18},{15,15},{11,16}});
        face({{2,29},{3,25},{9,23},{14,25},{19,24},{24,29}});
        break;
    case Realism: { // Split eye, hollow iris.
        GraphicsPath eye;
        eye.AddBezier(1,16,10,2,22,2,31,16);
        eye.AddBezier(31,16,22,30,10,30,1,16);
        eye.CloseFigure();
        eye.AddEllipse(9,9,14,14);
        g.FillPath(&ink,&eye);
        dot(16,16,4);
        break;
    }
    case Versus: // Crossed blades with separate guards and grips.
        face({{3,2},{10,5},{25,20},{21,24},{5,9}});
        face({{29,2},{27,9},{11,24},{7,20},{22,5}});
        line({{4,18},{14,28}}); line({{18,28},{28,18}});
        line({{4,28},{9,23}}); line({{23,23},{28,28}});
        break;
    case RealismVersus: {
        GraphicsPath skull;
        const Point shape[]={{5,10},{10,4},{22,4},{27,10},{27,20},{22,22},{21,28},
                             {18,28},{18,24},{14,24},{14,28},{11,28},{10,22},{5,20}};
        const Point left[]={{8,12},{14,14},{14,18},{9,18}};
        const Point right[]={{24,12},{18,14},{18,18},{23,18}};
        skull.AddPolygon(shape,_countof(shape));
        skull.AddPolygon(left,4); skull.AddPolygon(right,4);
        g.FillPath(&ink,&skull);
        break;
    }
    case Survival:
        ring(16,18,11);
        bar(11,1,10,3); bar(14,3,4,4);
        line({{24,10},{27,7}});
        face({{16,18},{16,10},{21,12},{24,17}});
        dot(16,18,2);
        break;
    case SurvivalVersus:
        bar(6,3,20,3); bar(6,26,20,3);
        line({{9,6},{9,10},{23,22},{23,26}});
        line({{23,6},{23,10},{9,22},{9,26}});
        face({{9,9},{23,9},{16,16}});
        face({{9,26},{16,21},{23,26}});
        break;
    case Scavenge:
        line({{11,10},{15,4},{25,4},{25,10}});
        face({{3,6},{6,3},{10,7},{7,10}});
        line({{5,13},{9,10},{26,10},{26,28},{5,28},{5,13}});
        line({{11,15},{20,23}}); line({{20,15},{11,23}});
        break;
    case Mutation:
        g.DrawBezier(&pen,6,3,6,15,26,17,26,29);
        g.DrawBezier(&pen,26,3,26,15,6,17,6,29);
        for (int y : {4,10,22,28}) bar(7,y-1,18,2);
        break;
    case Solo:
        portrait(16,10,6);
        break;
    case Lobby:
        portrait(11,11,5);
        bar(20,12,11,3); bar(24,8,3,11);
        break;
    case Map:
        face({{3,8},{10,4},{10,24},{3,28}});
        face({{13,4},{19,8},{19,28},{13,24}});
        face({{22,8},{29,4},{29,24},{22,28}});
        break;
    case Power:
        arc(16,17,11,-56,292);
        line({{16,3},{16,15}});
        break;
    case Gear:
        ring(16,16,10); dot(16,16,5);
        bar(13,2,6,5); bar(13,25,6,5);
        bar(2,13,5,6); bar(25,13,5,6);
        for (int x : {7,25}) for (int y : {7,25}) dot(x,y,3);
        break;
    case Package:
        face({{3,9},{16,2},{29,9},{16,16}});
        face({{3,12},{14,18},{14,30},{3,23}});
        face({{29,12},{18,18},{18,30},{29,23}});
        break;
    case Network:
        line({{9,10},{21,16},{9,23}});
        ring(24,16,5); dot(7,9,5); dot(7,24,5);
        break;
    case Server:
        for (int y : {5,18}) {
            g.DrawRectangle(&pen,4,y,24,9);
            dot(10,y+5,2); bar(16,y+4,8,2);
        }
        break;
    case Trophy:
        line({{9,6},{3,6},{4,12},{10,16}});
        line({{23,6},{29,6},{28,12},{22,16}});
        face({{8,3},{24,3},{23,14},{18,20},{14,20},{9,14}});
        bar(14,18,4,9); bar(8,26,16,3);
        break;
    case Podium:
        bar(3,12,7,15); bar(13,4,7,23); bar(23,17,6,10);
        break;
    case Target:
        ring(16,16,10); dot(16,16,3);
        bar(15,1,2,9); bar(15,22,2,9); bar(1,15,9,2); bar(22,15,9,2);
        break;
    case Favorite:
        face({{16,2},{20,11},{30,12},{23,19},{25,29},{16,24},{7,29},{9,19},{2,12},{12,11}});
        break;
    case Recent:
        arc(16,16,12,-165,290);
        face({{2,6},{11,15},{2,15}});
        line({{16,9},{16,17},{21,20}});
        break;
    case Report:
        line({{8,6},{5,6},{5,28},{27,28},{27,6},{24,6}});
        bar(11,2,10,6);
        bar(9,17,3,6); bar(15,12,3,11); bar(21,15,3,8);
        break;
    case Medal:
        ring(16,12,9); dot(16,12,4);
        face({{9,19},{5,30},{11,27},{14,30},{16,22}});
        face({{23,19},{27,30},{21,27},{18,30},{16,22}});
        break;
    case Landscape:
        g.DrawRectangle(&pen,3,6,26,20);
        dot(10,12,3);
        face({{4,24},{11,17},{14,20},{21,12},{28,22},{28,25},{4,25}});
        break;
    case Mixer:
        for (int i=0;i<3;++i) {
            bar(6+i*9,4,3,24);
            bar(4+i*9,i==1?8:17,7,6);
        }
        break;
    case Rebuild:
        arc(16,16,12,-155,133); arc(16,16,12,25,133);
        face({{29,5},{29,13},{21,11}}); face({{3,27},{3,19},{11,21}});
        for (int i=-2;i<=2;++i) {
            const int h=i==0 ? 6 : i%2 ? 4 : 2;
            bar(15+4*i,16-h,2,2*h);
        }
        break;
    case Skeeto:
        face({{9,4},{30,4},{26,10},{11,10},{9,13},{27,13},{22,23},{18,28},
              {2,28},{5,22},{18,22},{20,19},{3,19},{5,10}});
        break;
    case Profiles:
        face({{2,10},{16,3},{30,10},{16,17}});
        line({{4,16},{16,22},{28,16}}); line({{4,22},{16,28},{28,22}});
        break;
    case Import: case Export:
        line({{5,20},{5,27},{27,27},{27,20}});
        bar(14,5,4,16);
        if (index==Import) line({{9,14},{16,21},{23,14}});
        else line({{9,11},{16,4},{23,11}});
        break;
    case Console:
        line({{5,8},{13,16},{5,24}}); bar(15,22,13,3);
        break;
    case Workshop:
        face({{29,8},{29,15},{24,20},{18,20},{9,29},{3,29},{3,23},{13,13},
              {13,8},{18,3},{25,3},{19,9},{23,14}});
        break;
    case Globe:
        ring(16,16,12); bar(4,15,24,2);
        g.DrawEllipse(&pen,11,4,10,24);
        break;
    case Edit:
        face({{4,28},{6,20},{19,7},{25,13},{12,26}});
        face({{21,5},{24,2},{30,8},{27,11}});
        bar(18,25,11,3);
        break;
    case Monitor:
        g.DrawRectangle(&pen,3,5,26,18);
        bar(14,23,4,4); bar(9,26,14,3);
        break;
    case Controls:
        for (int i=0;i<3;++i) {
            const int y=7+9*i;
            bar(3,y-1,26,2); dot(i==1?21:10,y,4);
        }
        break;
    case Folder:
        face({{3,5},{12,5},{16,9},{28,9},{28,12},{7,12},{3,24}});
        face({{9,15},{31,15},{27,27},{5,27}});
        break;
    case Developer:
        line({{9,9},{3,16},{9,23}}); line({{23,9},{29,16},{23,23}});
        line({{19,5},{13,27}});
        break;
    case Repository:
        ring(8,7,4); ring(24,7,4); ring(8,25,4);
        line({{8,11},{8,21}}); line({{24,11},{24,15},{8,19}});
        break;
    case Notes:
        line({{6,4},{20,4},{26,10},{26,28},{6,28},{6,4}});
        bar(10,11,7,2); bar(10,16,12,2); bar(10,21,12,2);
        break;
    case Bolt:
        face({{17,2},{27,2},{19,13},{28,13},{9,30},{13,19},{4,19}});
        break;
    case Friends:
        portrait(11,11,5);
        dot(23,12,4);
        face({{20,18},{25,18},{30,22},{30,26},{23,26},{22,21}});
        break;
    case Playback:
        face({{3,5},{18,16},{3,27}});
        bar(20,6,3,20); bar(26,6,3,20);
        break;
    case Refresh:
        arc(16,16,11,-41,291);
        face({{18,12},{28,3},{28,12}});
        break;
    case Audio:
        face({{3,11},{9,11},{16,4},{16,28},{9,21},{3,21}});
        arc(14,16,8,-43,86); arc(14,16,14,-45,90);
        break;
    case Keyboard:
        g.DrawRectangle(&pen,3,7,26,18);
        for (int x=7;x<=23;x+=5) {
            bar(x,11,3,2); bar(x,15,3,2);
        }
        bar(10,19,12,3);
        break;
    case Back:
        line({{13,6},{3,16},{13,26}});
        bar(4,14,25,4);
        break;
    case Next:
        face({{9,5},{15,5},{26,16},{15,27},{9,27},{20,16}});
        break;
    }
}
} // namespace skmainart
