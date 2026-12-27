#include "macro/ink.h"

namespace skmacro::editor {
namespace {
struct Keycap { int code, units=4; };
constexpr Keycap fun[] = {{0},{92},{93},{94},{95},{96},{97},{98},{99},{100},{101},{102},{103},{78},{71}};
constexpr Keycap nums[] = {{57},{2},{3},{4},{5},{6},{7},{8},{9},{10},{1},{62},{63},{66,8}};
constexpr Keycap qrow[] = {{67,6},{27},{33},{15},{28},{30},{35},{31},{19},{25},{26},{53},{54},{61,6}};
constexpr Keycap arow[] = {{68,7},{11},{29},{14},{16},{17},{18},{20},{21},{22},{55},{56},{64,9}};
constexpr Keycap zrow[] = {{79,9},{36},{34},{13},{32},{12},{24},{23},{58},{59},{60},{80,7},{88}};
constexpr Keycap bottom[] = {{83,6},{85},{81,5},{65,15},{82,5},{86},{87},{84,5},{89},{90},{91}};
constexpr Keycap extra[][4] = {
    {{72},{74},{76},{73}},{{75},{77},{69},{47}},
    {{44},{45},{46},{48}},{{41},{42},{43},{49}},
    {{38},{39},{40},{50}},{{37},{52},{51,8},{0,0}}
};
}

void Ink::Dialog() {
    ui.layout.count = 0;
    Rect({0,0,Width,Height},0xc0090c10);
    if (ui.pane==Pane::Trigger || ui.pane==Pane::Key) KeyPanel();
    else if (ui.pane==Pane::Action) Actions();
    else if (ui.pane==Pane::Timing) TimingPanel();
    else if (ui.pane==Pane::Conditions) Filters();
    else Confirm();
}

void Ink::KeyPanel() {
    const bool trigger=ui.pane==Pane::Trigger;
    Rect({80,82,1200,596},Deck,17,Edge);
    Label({113,99,454,55},trigger?UiText(UiId::MacroSelectTrigger, L"绑定触发键"):UiText(UiId::MacroSelectKey, L"选择游戏按键"),26,White,Face::Bold);
    if (trigger) {
        if (ui.detected) {
            wchar_t name[80];
            swprintf_s(name,UiText(UiId::MacroDetected,L"最近收到   %s"),KeyName(ui.detected));
            Dot(622,125,4,Mint);
            Label({638,99,310,53},name,17,Mint,Face::Bold);
        }
        Button({955,101,235,44},Act::ExtraKeys,0,
            ui.extraKeys?UiText(UiId::MacroStandard,L"常用按键"):UiText(UiId::MacroExtras,L"扩展键  /  DPI ±"),
            ui.extraKeys?Icon::Key:Icon::Mouse,ui.extraKeys?Surface:0xff293e4e,ui.extraKeys?White:Blue);
    }
    IconButton({1209,100,46,46},Act::Cancel,0,Icon::Times,nullptr);
    Label({113,157,1108,29},trigger?
        UiText(UiId::MacroChordHint, L"依次按下组合键，最后一个是触发键。鼠标左键请点选 M1，Esc 取消。"):
        UiText(UiId::MacroKeyHint, L"可多选。所选按键会同时按下，分别跟随游戏内的当前绑定。"),17,Fog);
    Rect({113,204,1131,58},Inset,8,Edge);
    wchar_t buf[160];
    ChordText(ui.chord,buf);
    Glyph(Icon::Key,143,233,Fire,25);
    Label({174,205,888,56},ui.chord.size?buf:UiText(UiId::MacroWaiting, L"等待按键…"),22,ui.chord.size?White:Dim,Face::Bold);
    IconButton({1081,211,55,44},Act::Pop,0,Icon::Undo,UiText(UiId::MacroPop, L"移除最后一键"));
    Button({1144,213,90,40},Act::Clear,0,UiText(UiId::MacroClear, L"清空"),Icon::Times);
    auto keycap=[&](Box b,int code,const wchar_t* title=nullptr) {
        if (!code) return;
        bool pressed=ui.chord.Has(code),main=ui.chord.Main()==code;
        Rect(b,main?Fire:pressed?0xff254b44:0xff283039,5,main?Sun:pressed?Mint:0xff414c56);
        const wchar_t* label=title?title:KeyName(code);
        Label(b,label,b.w<50&&wcslen(label)>=4?12:15,main?Night:pressed?Mint:White,Face::Bold,Align::Center);
        ui.layout.Add(b,Act::Button,code);
    };
    if (trigger && ui.extraKeys) {
        Fade({113,283,1130,101},0xff223c41,0xff202c36,false,9);
        Glyph(Icon::Mouse,148,331,Mint,32);
        Label({184,292,1044,36},UiText(UiId::MacroExtraTry,L"按一下鼠标上的 DPI+、DPI− 或 DIY 键，查看上方收到的键名。"),18,White,Face::Bold);
        Label({184,331,1044,38},UiText(UiId::MacroExtraHelp,L"没反应？先在鼠标驱动中把它们分别映射到空闲键，例如 F13、F14 或小键盘 7、9，再回来按一次。"),16,Fog);
        for(int i=0;i<12;++i) keycap({113+95*i,405,86,41},F13+i);
        for(int i=0;i<20;++i) keycap({113+114*(i%10),456+51*(i/10),105,41},BrowserBack+i);
    } else {
        auto row=[&](const auto& keys,int left,int y) {
            int x=left;
            for (auto key:keys) {
                if (!key.units) break;
                keycap({x,y,12*key.units-5,39},key.code);
                x+=12*key.units;
            }
        };
        row(fun,113,286); row(nums,113,332); row(qrow,113,378);
        row(arow,113,424); row(zrow,113,470); row(bottom,113,516);
        for (int i=0;i<6;++i) row(extra[i],847,286+46*i);
        Line(1051,287,1051,555,Edge);
        Rect({1077,286,162,269},Inset,62,Edge);
        keycap({1090,308,65,68},107);
        keycap({1161,308,65,68},108);
        keycap({1090,383,136,37},109);
        keycap({1090,427,65,38},110);
        keycap({1161,427,65,38},111);
        keycap({1090,472,65,48},112,L"↑");
        keycap({1161,472,65,48},113,L"↓");
        Label({1079,523,158,26},UiText(UiId::MacroWheel, L"滚轮"),13,Dim,Face::Bold,Align::Center);
    }
    const bool holdWheel=trigger && Wheel(ui.chord.Main()) && HeldMode(ui.Item().mode);
    if(holdWheel) Label({113,591,795,56},UiText(UiId::MacroWheelOnce, L"滚轮没有按住状态，绑定后改为执行一次。"),16,Sun);
    else if (trigger && ui.extraKeys)
        Label({113,591,793,56},UiText(UiId::MacroExtraMouse,L"能上报独立按键的鼠标可直接按下 M6–M32 绑定。按住循环需映射到可持续按住的键。"),15,Fog);
    else if (trigger && ui.Item().weapon==Weapon::PistolRapid)
        Label({113,591,805,56},UiText(UiId::MacroRapidTip,L"手枪有弹时按住连射。若已开启半自动武器按住连发，优先使用原功能。"),16,Sun);
    else if (trigger && ui.Item().weapon==Weapon::ShotgunReload)
        Label({113,591,805,56},UiText(UiId::MacroReloadTip,L"建议绑定侧键。按一次开启霰弹枪空闲补弹，再按一次或切枪停止。"),16,Sun);
    else if (trigger && ui.Item().count==1 && Adaptive(ui.Item()))
        Label({113,591,805,56},WaitHint(ui.Item().steps[0].command),16,Mint);
    else Label({113,591,780,56},trigger?
        UiText(UiId::MacroNoRebind, L"不会修改游戏原有的 bind，清空后仍可通过命令触发。"):
        UiText(UiId::MacroKeyBound, L"请先在游戏设置中为所选按键分配动作。"),15,Fog);
    Button({939,597,141,46},Act::Cancel,0,UiText(UiId::MacroCancel, L"取消"),Icon::Times);
    Button({1094,597,150,46},Act::Ok,0,UiText(UiId::MacroConfirm, L"确认"),Icon::Check,Fire,Night);
}

void Ink::Actions() {
    Rect({155,65,1050,630},Deck,16,Edge);
    Label({187,84,462,52},ui.addStep?UiText(UiId::MacroAddStep, L"添加动作"):UiText(UiId::MacroChangeStep, L"更换动作"),25,White,Face::Bold);
    IconButton({1135,88,40,40},Act::Cancel,0,Icon::Times,nullptr);
    Button({187,148,452,51},Act::Key,0,UiText(UiId::MacroKeyAction, L"按键  /  跟随当前游戏绑定"),Icon::Key,0xff263d54,Blue);
    Button({653,148,519,51},Act::Command,0,UiText(UiId::MacroConsole, L"自定义控制台命令"),Icon::Command,0xff413227,Sun);
    Label({187,207,970,41},UiText(UiId::MacroPalette, L"游戏动作"),16,Fog,Face::Bold);
    for(int i=0;i<DirectActions;++i) {
        const auto a=GameAction(i);
        const bool active=!ui.addStep && !_stricmp(ui.Current().command,a.cmd);
        const int x=187+(i%4)*249, y=243+(i/4)*54;
        Box box{x,y,237,48};
        Rect(box,active?0xff24463f:Surface,6,active?Mint:Edge);
        Label({x+14,y,212,28},a.label,16,active?Mint:White,Face::Bold);
        wchar_t command[64]{};
        swprintf_s(command,L"%hs",a.cmd);
        Label({x+14,y+24,214,22},command,14,Dim,Face::Code);
        ui.layout.Add(box,Act::Choose,i);
    }
    static constexpr Icon smart[]={Icon::Reload,Icon::Capsule,Icon::Axe};
    static_assert(_countof(smart)==NumActions-DirectActions);
    for(int i=DirectActions;i<NumActions;++i) {
        const auto a=GameAction(i);
        const bool active=!ui.addStep && !_stricmp(ui.Current().command,a.cmd);
        const int x=187+(i-DirectActions)*332;
        Box box{x,624,320,52};
        Rect(box,active?0xff24463f:0xff203138,6,active?Mint:Edge);
        Glyph(smart[i-DirectActions],x+23.f,650,Mint,22);
        Label({x+45,625,264,26},a.label,16,Mint,Face::Bold);
        Label({x+45,649,264,24},WaitHint(a.cmd),14,Fog);
        ui.layout.Add(box,Act::Choose,i);
    }
}

void Ink::TimingPanel() {
    Rect({234,133,892,495},Deck,16,Edge);
    Label({270,148,750,58},UiText(UiId::MacroPlayback, L"执行方式"),25,White,Face::Bold);
    IconButton({1058,154,44,44},Act::Cancel,0,Icon::Times,nullptr);
    auto& m=ui.Item();
    static constexpr Icon icons[]={Icon::Once,Icon::Loop,Icon::Toggle,Icon::Count,Icon::Hop};
    for (int i=0;i<5;++i) {
        const bool selected=i==(int)m.mode;
        const bool incompatible=HeldMode((Mode)i) && Wheel(m.chord.Main());
        const int x=267+i*167;
        Box b{x,225,158,85};
        Rect(b,selected?0xff483326:Surface,8,selected?Fire:Edge);
        Tint ink=selected?Sun:incompatible?Dim:White;
        Glyph(icons[i],x+79.f,250,ink,20);
        Label({x,267,158,32},ModeName((Mode)i),16,ink,Face::Bold,Align::Center);
        ui.layout.Add(b,Act::SetMode,i);
    }
    Label({269,332,831,34},m.mode==Mode::Once?UiText(UiId::MacroDoOnce, L"每次按下完整播放一轮，松开不会中断。"):
        m.mode==Mode::Hold?UiText(UiId::MacroDoHold, L"按住整组按键时重复播放，松开任意一键立即停止。"):
        m.mode==Mode::Toggle?UiText(UiId::MacroDoToggle, L"第一次按下开始循环，第二次按下停止。"):
        m.mode==Mode::Landing?UiText(UiId::MacroDoLanding, L"按住时只在地面开始新一轮，空中等待落地。松开即停止。"):
        UiText(UiId::MacroDoCount, L"每次触发播放指定轮数。"),17,Fog);
    if (m.mode==Mode::Once && Adaptive(m)) {
        Rect({269,389,818,108},Inset,8,Edge);
        Label({289,397,510,38},m.name,17,White,Face::Bold);
        Label({801,397,265,38},UiText(UiId::MacroAdaptive, L"自动等待"),17,Sun,Face::Bold,Align::Right);
        Label({289,438,776,45},UiText(UiId::MacroAutoWait, L"按游戏状态自动等待，无需额外设置延时。"),16,Mint);
    } else if (m.mode==Mode::Once) {
        // Read the whole gesture at a glance without leaving the mode picker.
        const int end=m.Length();
        Rect({269,389,818,108},Inset,8,Edge);
        wchar_t duration[32];
        swprintf_s(duration,L"%d ms",end);
        Label({289,397,510,38},m.name,17,White,Face::Bold);
        Label({801,397,265,38},duration,19,Sun,Face::Number,Align::Right);
        for (int i=0;i<=40;++i) {
            const int x=289+776*i/40;
            Line((float)x,469,(float)x,i%5?474.f:481.f,Dim);
        }
        for (int i=0;i<m.count;++i) {
            const auto& step=m.steps[i];
            const int l=step.at*776/end, r=(step.at+step.duration)*776/end;
            Rect({289+l,442,std::max(3,r-l),17},step.key?Blue:Mint,3);
        }
    } else {
        for(int i=0; i<(m.mode==Mode::Count?3:2); ++i) {
            int x=269+i*280;
            Field f=(Field)((int)Field::Gap+i);
            Label({x,381,254,34},FieldName(f),16,Fog);
            Number({x,425,247,49},f,ui.Value(f),i==1);
        }
    }
    if (m.mode!=Mode::Once)
        Label({268,533,600,60},UiText(UiId::MacroGapHelp, L"间隔从最后一步松开时开始计算，单位为毫秒。"),15,Dim);
    Button({887,538,199,49},Act::Ok,0,UiText(UiId::MacroDone, L"完成"),Icon::Check,Fire,Night);
}

void Ink::Filters() {
    auto& m=ui.Item();
    Rect({127,91,1106,578},Deck,16,Edge);
    Label({163,112,680,50},UiText(UiId::MacroConditions, L"触发条件"),25,White,Face::Bold);
    IconButton({1160,111,49,49},Act::Cancel,0,Icon::Times,nullptr);
    Label({164,166,1013,37},SmartWeapon(m.weapon)
        ? UiText(UiId::MacroSmartTip,L"智能条件只对未倒地的生还者生效。切枪停止，同类功能已开启时优先使用原功能。")
        : UiText(UiId::MacroFilterTip, L"只响应符合条件的按键。较长的组合键优先，条件更具体的宏优先。"),16,Fog);
    auto choices=[&](int y,const wchar_t* name,Act act,int count,int current,int first=0) {
        Label({162,y,121,45},name,16,Fog,Face::Bold);
        int w=std::min(195,904/count),left=288;
        for (int i=first; i<first+count; ++i) {
            if (act==Act::Actor && m.team==Team::Infected && i==7) continue;
            if (act==Act::Actor && m.team==Team::Any && i) break;
            const bool on=i==current;
            Box b{left,y,w-6,45};
            Rect(b,on?0xff26473f:Surface,6,on?Mint:Edge);
            Label(b,FilterName(act,i,m.team),count>5?14:16,on?Mint:White,Face::Bold,Align::Center);
            ui.layout.Add(b,act,i);
            left+=w;
        }
    };
    choices(215,UiText(UiId::MacroFilterTeam, L"阵营"),Act::Team,3,(int)m.team);
    choices(274,UiText(UiId::MacroFilterActor, L"角色"),Act::Actor,9,m.actor);
    if (m.team==Team::Any) Label({491,274,650,45},UiText(UiId::MacroActorHint, L"先选择阵营，再指定角色。"),15,Dim);
    choices(333,UiText(UiId::MacroFilterState, L"状态"),Act::State,3,(int)m.state);
    choices(392,UiText(UiId::MacroFilterWeapon, L"武器"),Act::Weapon,10,(int)m.weapon);
    choices(451,UiText(UiId::MacroSmart, L"智能条件"),Act::Weapon,2,(int)m.weapon,(int)Weapon::PistolRapid);
    Label({695,451,496,45},m.weapon==Weapon::ShotgunReload
        ? UiText(UiId::MacroLoadWhen,L"有备弹且弹匣未满时补弹，开火、推击或互动时等待。")
        : m.weapon==Weapon::PistolRapid ? UiText(UiId::MacroFireWhen,L"仅限有弹的手枪，换弹或互动时停止。")
        : UiText(UiId::MacroSmartAlt,L"也可在此选择带弹药判断的武器条件。"),15,Fog);
    choices(510,UiText(UiId::MacroFilterServer, L"服务器"),Act::Server,3,(int)m.server);
    Button({164,586,162,46},Act::Reset,0,UiText(UiId::MacroReset, L"重置条件"),Icon::Undo);
    Button({1010,586,186,46},Act::Ok,0,UiText(UiId::MacroDone, L"完成"),Icon::Check,Fire,Night);
}

void Ink::Confirm() {
    bool edit=ui.pane==Pane::Text, record=ui.pane==Pane::Record;
    const wchar_t* title = edit ? FieldName(ui.field) : record ? UiText(UiId::MacroRecordTitle, L"录制新的动作序列")
        : ui.pane==Pane::Remove?UiText(UiId::MacroSureRemove, L"删除这条宏？"):UiText(UiId::MacroSureExit, L"放弃未保存的更改？");
    Rect({343,219,674,322},Deck,17,Edge);
    Label({381,245,597,55},title,24,White,Face::Bold);
    if (edit) {
        Rect({380,316,600,54},Inset,7,Fire);
        const wchar_t* hint=ui.field==Field::Name ? UiText(UiId::MacroNameHint, L"回车确认，Esc 取消")
            : ui.field==Field::Command ? UiText(UiId::MacroCmdHint, L"每步一条命令，例如 impulse 100。带 + 的动作自动松开。")
            : ui.field==Field::Times ? UiText(UiId::MacroTimesHint, L"次数范围 1 – 999")
            : UiText(UiId::MacroPrecision, L"以毫秒为单位。抖动会在每轮开始时重新取值。");
        Label({381,379,600,43},hint,15,Fog);
    } else if (record) {
        Label({380,313,600,41},UiText(UiId::MacroRecordA, L"回到游戏后开始录制，按 Esc 结束并返回编辑器。"),17,Fog);
        Label({380,361,600,41},UiText(UiId::MacroRecordB, L"录制会实际操作角色。完成后用本次录制替换当前动作。"),16,Sun);
    } else Label({380,318,602,54},ui.pane==Pane::Remove?ui.Item().name:UiText(UiId::MacroDiscardHint, L"已保存的宏和游戏键位会保持原样。"),18,Fog);
    Button({639,452,142,49},Act::Cancel,0,UiText(UiId::MacroCancel, L"取消"),Icon::Times);
    Button({796,452,185,49},Act::Ok,0,edit?UiText(UiId::MacroConfirm, L"确认"):record?UiText(UiId::MacroStartRec, L"开始录制"):ui.pane==Pane::Remove?
        UiText(UiId::MacroDelete, L"删除"):UiText(UiId::MacroDiscard, L"放弃并退出"),record?Icon::Record:Icon::Check,edit||record?Fire:Red,Night);
}
}
