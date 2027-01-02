#include "macro/ink.h"
#include "shared/ui_ids/macro.generated.h"

namespace skmacro::editor {
using namespace Gdiplus;

void Ink::Header() {
    Fade({0,0,Width,82},0xff242b31,0xff191e24);
    // The waveform tapers into the tick strip, behind the document controls.
    for (int i=0; i<54; ++i) {
        float a=(float)i/53, x=455+8.f*i;
        int h=(int)(3+std::sin(a*3.14159f)*std::sin(a*3.14159f)*(
            9+13*std::abs(std::cos(21*a))+36*std::exp(-180*(a-.48f)*(a-.48f))));
        if (i%6==0) h/=2;
        Line(x+7,40.f-h*.5f,x-7,40.f+h*.5f,Opacity(Fire,(unsigned)(12+86*std::sin(a*3.14159f))),3);
    }
    Mark(27,19,44);
    auto state=g.Save();
    Gdiplus::Matrix tilt(1.f,0.f,-.18f,1.f,7.f,0.f);
    g.MultiplyTransform(&tilt);
    Label({81,11,160,60},L"SKEETO",30,White,Face::Brand);
    g.Restore(state);
    Line(245,23,245,59,Edge,2);
    Label({266,12,200,58},UiText(UiId::MacroTitle, L"智能按键宏"),23,White,Face::Bold);
    Switch({877,18,169,46},Act::Master,ui.book.enabled,UiText(UiId::MacroGlobal, L"宏总开关"),UiText(UiId::MacroGlobalHint, L"控制整套宏，保存后生效"));
    Button({1077,18,186,46},Act::Save,0,UiText(UiId::MacroSave, L"保存并应用"),Icon::Save,Fire,Night);
    IconButton({1284,18,50,46},Act::Exit,0,Icon::Times,UiText(UiId::MacroExit, L"关闭编辑器"),White);
    Line(0,81,Width,81,Edge);
    Fade({0,0,875,3},Fire,Opacity(Fire,0));
}

void Ink::Shelf() {
    Fade({0,82,302,625},0xff1d242a,0xff171c22,true);
    Line(301,82,301,707,Edge);
    Label({24,88,110,38},UiText(UiId::MacroLibrary, L"我的宏"),19,White,Face::Bold);
    wchar_t buf[160];
    swprintf_s(buf,L"%d/%d",(int)ui.book.list.size(),MaxMacros);
    Label({134,88,48,38},buf,14,Dim,Face::Code,Align::Right);
    if (ui.book.list.size()>4) {
        IconButton({190,90,30,34},Act::Scroll,-1,Icon::Up,nullptr);
        IconButton({222,90,30,34},Act::Scroll,1,Icon::Down,nullptr);
    }
    IconButton({256,90,32,34},Act::Paste,0,Icon::Paste,UiText(UiId::MacroImport, L"从剪贴板导入一条 Skeeto 宏"));
    Button({23,131,255,37},Act::New,0,UiText(UiId::MacroNew, L"新建宏"),Icon::Plus,0xff303b44);
    if (ui.Empty()) {
        for (int i=0; i<22; ++i) {
            const float x=75+7.f*i;
            const float ht=4+std::abs(std::sin(.78f*i)*std::sin(.156f*i))*39;
            Line(x,239-ht*.5f,x,239+ht*.5f,Opacity(Fog,82),3);
        }
        Label({17,275,267,32},UiText(UiId::MacroNoMacros, L"宏库还是空的"),17,White,Face::Bold,Align::Center);
        Label({15,307,271,28},UiText(UiId::MacroEmptyHint, L"新建或从下方选取预设"),15,Fog,Face::Regular,Align::Center);
    }
    for (int i=ui.first; i<(int)ui.book.list.size() && i<ui.first+4; ++i) {
        const auto& m=ui.book.list[i];
        const int y=176+50*(i-ui.first);
        const bool here=ui.selected==i;
        ui.layout.Add({14,y,270,47},Act::Pick,i);
        if (here) {
            Fade({14,y,270,47},0xff503527,0xff332b28,false,7);
            Rect({14,y+6,4,35},Fire,2);
        }
        Dot(33,y+23.f,4,m.enabled?Mint:0xff596570);
        Label({49,y+1,185,24},m.name,17,here?Sun:White,Face::Bold);
        ChordText(m.chord,buf);
        Label({49,y+23,198,22},buf,14,Fog);
        swprintf_s(buf,L"#%02d",m.id);
        Label({206,y,65,48},buf,15,here?Fire:Dim,Face::Code,Align::Right);
    }
    Line(22,381,279,381,Edge);
    Label({25,386,135,40},UiText(UiId::MacroPresets, L"快速预设"),19,White,Face::Bold);
    Rect({162,391,116,30},Inset,6);
    for (int i=0; i<2; ++i)
        ui.layout.Add({162+58*i,389,58,34},Act::Original,i,UiText(UiId::MacroOriginalHint, L"按游戏动作或原始键位添加预设"));
    Rect({164+(ui.original?58:0),393,54,26},0xff39444e,5);
    Label({162,391,58,30},UiText(UiId::MacroByAct, L"动作"),14,ui.original?Dim:White,Face::Bold,Align::Center);
    Label({220,391,58,30},UiText(UiId::MacroByKey, L"键位"),14,ui.original?White:Dim,Face::Bold,Align::Center);
    static constexpr struct { Icon glyph; Tint color; } badges[]={
        {Icon::Reload,Blue}, {Icon::Skeet,Fire}, {Icon::Sword,Lilac}, {Icon::Shove,Sun},
        {Icon::Hop,Mint}, {Icon::Mouse,Red},
        {Icon::Capsule,0xffb5e98b}, {Icon::Axe,0xffff95c6}
    };
    static_assert(_countof(badges)==PresetCount);
    constexpr int top=430, stride=34;
    static_assert(top+stride*PresetCount<=707);
    for (int i=0; i<PresetCount; ++i) {
        const int y=top+stride*i;
        const auto& badge=badges[i];
        ui.layout.Add({17,y,267,stride},Act::Preset,i,UiText(UiId::MacroAddPreset, L"添加预设并选择触发键"));
        Rect({25,y+6,22,22},Opacity(badge.color,31),5);
        Glyph(badge.glyph,36,y+17.f,badge.color,17,2.1f);
        Label({59,y,189,stride},PresetName(i),16,White);
        Glyph(Icon::Plus,263,y+17.f,Fog,16);
    }
}

void Ink::Settings() {
    const auto& m=ui.Item();
    wchar_t text[160];
    if (ui.Empty()) {
        Label({330,96,210,52},m.name,25,White,Face::Bold);
        Label({533,96,304,52},UiText(UiId::MacroExample, L"预设预览"),16,Dim);
        Button({1099,102,231,43},Act::Preset,1,UiText(UiId::MacroUsePreset, L"使用此预设"),Icon::Plus,Fire,Night);
    } else {
        swprintf_s(text,L"#%02d",m.id);
        Rect({331,107,63,32},0xff382d26,6);
        Label({331,107,63,32},text,18,Sun,Face::Code,Align::Center);
        Label({409,92,384,58},m.name,25,White,Face::Bold);
        IconButton({797,101,40,40},Act::Rename,0,Icon::Edit,FieldName(Field::Name));
        ui.layout.Add({409,95,381,54},Act::Rename);
        Switch({880,100,212,42},Act::Enable,m.enabled,UiText(UiId::MacroOneSwitch, L"启用此宏"),nullptr);
        IconButton({1184,101,40,40},Act::Clone,0,Icon::Clone,UiText(UiId::MacroDupMacro, L"复制一份宏"),Fog,Surface);
        IconButton({1237,101,40,40},Act::Copy,0,Icon::Copy,UiText(UiId::MacroExport, L"将此宏的 JSON 复制到剪贴板"),Fog,Surface);
        IconButton({1290,101,40,40},Act::Remove,0,Icon::Bin,UiText(UiId::MacroDeleteMacro, L"删除此宏"),Red,Surface);
    }
    auto field=[&](int x,int w,Act act,Icon glyph,const wchar_t* title,const wchar_t* value,Tint color){
        if(!ui.Empty()) ui.layout.Add({x,157,w,67},act);
        Rect({x,157,w,67},Deck,8,Edge);
        Glyph(glyph,x+25.f,191,color,23);
        Label({x+46,162,w-68,22},title,14,Fog);
        Label({x+46,184,w-76,33},value,17,color,Face::Bold);
        Glyph(Icon::Right,x+w-20.f,191,Dim,16);
    };
    ChordText(m.chord,text);
    field(330,304,Act::Trigger,Icon::Key,UiText(UiId::MacroTrigger, L"触发键"),text,m.chord.size?White:Fire);
    field(648,260,Act::Timing,Icon::Loop,UiText(UiId::MacroRepeat, L"执行方式与间隔"),ModeName(m.mode),White);
    int filters=(m.team!=Team::Any)+(m.actor!=0)+(m.state!=State::Any)+(m.weapon!=Weapon::Any)+(m.server!=Server::Any);
    if (SmartWeapon(m.weapon)) wcscpy_s(text,FilterName(Act::Weapon,(int)m.weapon,m.team));
    else if(filters) swprintf_s(text,UiText(UiId::MacroFiltersOn, L"%d 项已选"),filters);
    else wcscpy_s(text,UiText(UiId::MacroFree, L"不限"));
    field(922,208,Act::Filter,Icon::Filter,UiText(UiId::MacroConditions, L"触发条件"),text,filters?Mint:White);
    Rect({1144,157,186,67},Deck,8,Edge);
    Switch({1152,166,160,47},Act::Pass,m.pass,UiText(UiId::MacroPass, L"保留原键"),
        UiText(UiId::MacroPassTip, L"触发宏的同时执行主键原有的游戏绑定"));
}

void Ink::TimelinePanel() {
    auto& m=ui.Item();
    Rect({328,244,1004,332},Deck,10,Edge);
    Glyph(Icon::Wave,358,274,Fire,23);
    Label({380,248,130,50},UiText(UiId::MacroTimeline, L"时间轴"),21,White,Face::Bold);
    wchar_t buf[192];
    const bool adaptive=Adaptive(m);
    if (adaptive) Label({507,248,134,50},UiText(UiId::MacroAdaptive, L"自动等待"),17,Sun,Face::Bold);
    else {
        swprintf_s(buf,L"%d ms",m.Length()+(m.mode==Mode::Once?0:m.gap));
        Label({507,248,134,50},buf,19,Sun,Face::Number);
    }
    IconButton({653,254,37,39},Act::Zoom,-1,Icon::Minus,UiText(UiId::MacroZoomOut, L"缩小时间轴"),Fog,Inset);
    IconButton({696,254,37,39},Act::Fit,0,Icon::Fit,UiText(UiId::MacroFit, L"显示完整时间轴"),Fog,Inset);
    IconButton({739,254,37,39},Act::Zoom,1,Icon::Plus,UiText(UiId::MacroZoomIn, L"放大时间轴"),Fog,Inset);
    if (!ui.Empty()) {
        Button({822,254,158,39},Act::Add,0,UiText(UiId::MacroAddStep, L"添加动作"),Icon::Plus);
        Button({991,254,143,39},ui.inGame?Act::Record:Act::Nothing,0,UiText(UiId::MacroRecord, L"录制"),Icon::Record,Surface,ui.inGame?Red:Dim);
    }
    Button({1145,254,167,39},Act::Preview,0,ui.preview.origin?UiText(UiId::MacroStopPreview, L"停止预演"):UiText(UiId::MacroPreview, L"预演"),
        ui.preview.origin?Icon::Stop:Icon::Play,0xff24463f,Mint,UiText(UiId::MacroDry, L"仅播放时间轴，不执行游戏操作"));
    Rect({329,303,1002,39},Inset);
    Label({348,303,175,39},UiText(UiId::MacroSteps, L"动作"),15,Fog,Face::Bold);
    const int span=ui.Span();
    ui.layout.Add({GridX,302,GridW,41},Act::Pan,0,UiText(UiId::MacroPan, L"拖动标尺平移，滚轮缩放"));
    for (int i=0; i<Visible; ++i)
        if (i%2==1) Rect({329,StepY+i*RowH,1002,RowH},0xff1d242b);
    for (int i=0; i<=25; ++i) {
        int x=GridX+(GridW*i+12)/25;
        Line((float)x,i%5?335:332,(float)x,559,i%5?0xff262e35:0xff39434b);
        if (i%5==0) {
            swprintf_s(buf,L"%d",ui.offset+i*span/25);
            Label({x-43,304,86,29},buf,15,Fog,Face::Code,Align::Center);
        }
    }
    if (!adaptive && m.mode!=Mode::Once && m.gap>0) {
        int l=std::clamp(ui.X(m.Length()),GridX,GridEnd),r=std::clamp(ui.X(m.Length()+m.gap),GridX,GridEnd);
        if (r-l>4) {
            Rect({l,344,r-l,215},0x16101012);
            for (int k=l; k+18<r; k+=10) {
                Line((float)k,355,k+5.f,345,0x324d6574,3);
                Line((float)k,558,k+5.f,548,0x324d6574,3);
            }
            if (r-l>120) {
                swprintf_s(buf,UiText(UiId::MacroGapLabel, L"间隔  %d ms"),m.gap);
                Label({l+4,498,r-l-8,34},buf,15,Dim,Face::Regular,Align::Center);
            }
        }
    }
    for (int i=ui.top; i<m.count && i<ui.top+Visible; ++i) {
        const Step& step=m.steps[i];
        int y=StepY+(i-ui.top)*RowH;
        bool current=ui.row==i;
        Tint color=current?Fire:step.key?Blue:Mint;
        if (!ui.Empty()) ui.layout.Add({330,y,956,RowH},Act::Step,i);
        if (current) {
            Fade({329,y,978,RowH},0xff3a302a,0x0aff9954);
            Rect({329,y+2,4,RowH-4},Fire,2);
        }
        swprintf_s(buf,L"%02d",i+1);
        Label({347,y,36,RowH},buf,15,current?Sun:Dim,Face::Code);
        const auto quick=QuickStep(step);
        Glyph(quick==Quick::Meds?Icon::Capsule:quick==Quick::Melee?Icon::Axe:
            step.key?(step.key>=Mouse1?Icon::Mouse:Icon::Key):(*step.command=='+'?Icon::Wave:Icon::Command),396,y+21.f,color,17);
        Label({415,y,116,RowH},NameOf(step,buf),16,current?Sun:White,Face::Bold);
        int l=ui.X(step.at),r=ui.X(step.at+step.duration);
        if (const auto* hint=WaitHint(step.command)) {
            if (l<GridX || l>GridEnd) continue;
            const bool right=l+300<GridEnd;
            Line((float)l,y+8.f,(float)l,y+34.f,color,2);
            Dot((float)l,y+21.f,4,color);
            Label({right?l+13:l-300,y,287,RowH},hint,15,color,Face::Regular,right?Align::Left:Align::Right);
            continue;
        }
        const int sl=std::max(GridX,ui.X(std::max(0,step.at-step.jitter)));
        const int sr=std::min(GridEnd,ui.X(step.at+step.jitter+step.duration+step.durationJitter));
        if ((step.jitter || step.durationJitter) && sl<sr) {
            Rect({sl,y+4,sr-sl,35},Opacity(color,27),4,Opacity(color,62));
            for(int k=sl;k<sr-8;k+=7)Line((float)k,y+36.f,k+8.f,y+7.f,Opacity(color,47),2);
        }
        if (r<GridX || l>GridEnd) continue;
        l=std::clamp(l,GridX,GridEnd-14);
        r=std::clamp(r,l+14,GridEnd);
        Box bar{l,y+8,r-l,27};
        if (!ui.Empty()) ui.layout.Add({l,y+3,r-l,37},Act::Bar,i,UiText(UiId::MacroDrag, L"拖动色块改变开始时间，拖动右端改变按住时长"));
        Fade(bar,color,Opacity(color,192),false,5);
        if (bar.w>=40) Glyph(Icon::Grip,l+10.f,y+21.f,Opacity(Night,155),14);
        Rect({r-6,y+14,2,15},Opacity(Night,155),1);
        swprintf_s(buf,L"%d ms",step.duration);
        if (r-l>85) Label(bar,buf,15,Night,Face::Number,Align::Center);
        else if (r+68<GridEnd) Label({r+8,y,70,RowH},buf,15,color,Face::Number);
        else Label({l-77,y,68,RowH},buf,15,color,Face::Number,Align::Right);
    }
    if (m.count>Visible) {
        IconButton({1295,347,32,40},Act::StepScroll,-1,Icon::Up,nullptr);
        IconButton({1295,516,32,40},Act::StepScroll,1,Icon::Down,nullptr);
        Rect({1309,393,4,116},Edge,2);
        Rect({1309,393+ui.top*95/(m.count-Visible),4,21},Fire,2);
    }
}

void Ink::Inspector() {
    if (ui.Empty()) {
        Rect({328,593,1004,96},0xff20282f,8,Edge);
        Mark(355,615,49);
        Label({435,603,875,37},UiText(UiId::MacroWelcome, L"先选一个预设，或者从一个按键开始"),19,White,Face::Bold);
        Label({435,643,875,31},UiText(UiId::MacroExampleTip, L"这是一次空爆的四步操作。点击预演看节奏，不会在游戏里开枪。"),16,Fog);
        return;
    }
    Step& s=ui.Current();
    wchar_t buf[192];
    swprintf_s(buf,UiText(UiId::MacroCurrent, L"动作  %02d"),ui.row+1);
    Label({330,590,218,32},buf,15,Sun,Face::Bold);
    Box pick{330,627,222,46};
    ui.layout.Add(pick,Act::Action);
    Rect(pick,Surface,6,Edge);
    Label({344,627,165,46},NameOf(s,buf),17,White,Face::Bold);
    Glyph(Icon::Down,529,650,Fog,17);
    const auto* hint=WaitHint(s.command);
    for(int i=0; i<4; i+=hint?2:1) {
        int x=569+151*(hint?i/2:i);
        Field id=(Field)((int)Field::Start+i);
        Label({x,590,137,32},FieldName(id),15,Fog);
        Number({x,627,138,46},id,ui.Value(id),i>=2);
    }
    if (hint) {
        Label({872,590,300,32},UiText(UiId::MacroAdaptive, L"自动等待"),15,Fog);
        Label({872,627,300,46},UiText(UiId::MacroAutoWait, L"按游戏状态自动等待，无需额外设置延时。"),14,Mint);
    }
    IconButton({1186,592,62,37},Act::StepUp,0,Icon::Up,UiText(UiId::MacroMoveUp, L"上移一行"),Fog,Surface);
    IconButton({1264,592,62,37},Act::StepDown,0,Icon::Down,UiText(UiId::MacroMoveDown, L"下移一行"),Fog,Surface);
    IconButton({1186,638,62,37},Act::Duplicate,0,Icon::Clone,UiText(UiId::MacroDupStep, L"复制动作"),Fog,Surface);
    IconButton({1264,638,62,37},Act::Delete,0,Icon::Bin,UiText(UiId::MacroDelStep, L"移除动作"),Red,Surface);
}
void Ink::Footer() {
    Rect({0,706,Width,54},0xff101419);
    Line(0,706,Width,706,Edge);
    Tint c=ui.dirty?Fire:ui.book.enabled?Mint:Dim;
    Dot(32,733,4,c);
    Label({49,708,210,50},ui.dirty?UiText(UiId::MacroDirty, L"未保存"):ui.book.enabled?
        UiText(UiId::MacroOnline, L"总开关已开启"):UiText(UiId::MacroOffline, L"总开关已关闭"),16,c,Face::Bold);
    if (!ui.Empty()) {
        wchar_t cmd[124];
        const Macro& m=ui.Item();
        swprintf_s(cmd,m.mode==Mode::Once?L"skeeto_macro %d":L"+skeeto_macro %d",m.id);
        Label({987,708,342,50},cmd,16,Fog,Face::Code,Align::Right);
    }
}
void Paint(Studio& ui,unsigned char* bgra,int width,int height) {
    Bitmap sheet(width,height,4*width,PixelFormat32bppARGB,bgra);
    Graphics g(&sheet);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    float factor=width/(float)Width;
    g.ScaleTransform(factor,height/(float)Height);
    g.Clear(Color(Night));
    Ink draw(g,ui,factor);
    ui.layout.count=0;
    draw.Header();
    draw.Shelf();
    draw.Settings();
    draw.TimelinePanel();
    draw.Inspector();
    draw.Footer();
    if(ui.pane!=Pane::Main) draw.Dialog();
}
}
