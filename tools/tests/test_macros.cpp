// Production model, scheduler, session, document and editor. Only the game,
// graphics and input boundaries are substituted. No real input or clipboard use.
#include "macro/skeeto_macro.h"
#include "macro/document.h"
#include "macro/extra_input.h"
#include "macro/studio.h"
#include "shared/skeeto_inline_edit.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <map>
#include <string>
using namespace skmacro;

namespace {
Time clockMs = 100;
bool held[KeyLimit]{};
bool foreground = true, blocked = false, gameUi = false, playable = true, connected = true;
Player local;
Gear inventory;
WeaponFrame weapon;
bool reloadReady = false;
int reloadChecks = 0;
int ground = 1;
std::vector<std::string> commands;
std::map<std::string, void(*)(int*)> callbacks;
const char* args[3]{};
const char* reload = "+reload";
editor::Studio* view = nullptr;
}
bool g_menuVisible=false, g_mainUiOwned=false;
HWND g_gameHwnd=nullptr;
std::atomic_bool g_run{true};
bool SkeetoFeaturesOn() { return true; }
bool EngConnected() { return connected; }
bool EngInGame() { return true; }
bool EngDrawingLoading() { return false; }
bool EngGameUiVisible() { return gameUi; }
bool BackgroundConsoleOpen() { return false; }
void MenuForceClose() { g_menuVisible=false; }
void EngClientCmdUnrestricted(const char* c) { commands.emplace_back(c); }
void ConEcho(const char*) {}
const char* CmdArg(const int*, int i) { return args[i]; }
void* RegisterEngineCommand(const char* key, void* f, const char*) {
    callbacks[key]=(void(*)(int*))f;
    return f;
}
namespace skedit {
bool Active() { return false; }
unsigned Begin(const wchar_t*, int) { return 1; }
void End(unsigned) {}
}
namespace skmacro {
Time Now() { return clockMs; }
bool Down(int k) { return Extended(k) ? extra::Held(k) : held[k]; }
bool Foreground() { return foreground; }
bool InputReady() { return true; }
bool InPlay() { return foreground && !blocked && !g_menuVisible; }
const char* Binding(int k) {
    switch (k) {
    case 107: return "+attack";
    case 108: return "+attack2";
    case 28: return reload;
    case 15: return "+use"; // Must not affect the portable idle step.
    case 2: return "slot1; scripted_user_func slot1";
    case 3: return "slot2";
    case 27: return "lastinv";
    case 65: return "+jump";
    default: return nullptr;
    }
}
bool ShotgunReady(const Player&) { ++reloadChecks; return reloadReady; }
bool SelectGear(Quick, Gear& gear) { gear=inventory; return gear.target!=0; }
bool ReadWeaponFrame(Quick, const Gear&, WeaponFrame& frame) { frame=weapon; return true; }
bool ReadPlayer(Player& player, const PlayerReads& needs, bool allowIdle) {
    player=local;
    if (!needs.rapid) player.rapidReady=false;
    if (!needs.reload) player.reloadAvailable=false;
    player.grounded=ground;
    return playable && (player.team!=Team::Any || allowIdle);
}
namespace editor {
void ResetView() {}
void ReleaseView() {}
void Draw(Studio& s,int,int) { view=&s; }
void RecordingHud(int,Time) {}
}
}

static void Command(const char* name,const char* arg="",const char* key="") {
    args[0]=name; args[1]=arg; args[2]=key;
    callbacks.at(name)(nullptr);
}
static void Expect(std::initializer_list<const char*> want) {
    assert(commands.size()==want.size());
    int i=0;
    for (const char* text:want) assert(commands[i++]==text);
    commands.clear();
}
static void Frame(int ms=1,unsigned epoch=7) {
    clockMs+=ms;
    Pump(true,gameUi,epoch,true);
}
static void Configure(Macro& m,int key,bool pass=false) {
    Library lib;
    lib.enabled=true;
    m.pass=pass;
    m.chord={};
    assert(m.chord.Append(key));
    assert(lib.Add(m));
    assert(ValidMacro(m));
    assert(Apply(lib));
    Worker();
    Frame();
}
static void Press(int key,bool eat=true) { held[key]=true; assert(KeyEvent(key,1)==eat); }
static void ReleaseKey(int key,bool eat=true) { held[key]=false; assert(KeyEvent(key,0)==eat); }

static void Presets() {
    const wchar_t* names[]={L"闲置换弹宏",L"空爆宏",L"速砍宏",L"速推宏",L"连跳宏",L"鼠标连射宏",L"自动换弹宏",L"一键吃药宏",L"快速近战宏"};
    const int lengths[]={227,75,572,48,67,50,250,10,10};
    const int starts[][4]={{0,50,207},{0,30,40,70},{0,30,52},{0,27,41},{0},{0},{0},{0},{0}};
    const int holds[][4]={{30,7,20},{25,5,25,5},{20,2,20},{20,7,7},{17},{10},{24},{10},{10}};
    const int keys[][4]={{28,0,0},{107,2,108,3},{107,2,3},{108,27,27},{0},{0},{0},{0},{0}};
    static_assert(_countof(names)==PresetCount);
    for(int i=0; i<PresetCount; ++i) {
        Macro m=Preset(i,true);
        assert(!wcscmp(m.name,names[i]) && !m.chord.size);
        assert(m.Length()+m.gap==lengths[i]);
        for(int j=0; j<m.count; ++j) {
            assert(m.steps[j].at==starts[i][j] && m.steps[j].duration==holds[i][j]);
            assert(m.steps[j].key==keys[i][j]);
        }
    }
    Macro m=Preset(0,true);
    assert(!strcmp(m.steps[2].command,"spec_next"));
    // A saved pre-fix preset must keep its key and timing without a new bind.
    m.id=5;
    m.chord.Append(30);
    m.steps[2].key=Mouse1; *m.steps[2].command=0;
    Library saved, upgraded;
    saved.list.push_back(m); saved.next=6;
    assert(DecodeLibrary(EncodeLibrary(saved),upgraded));
    m=upgraded.list[0];
    assert(m.id==5 && m.chord.Main()==30 && m.steps[2].at==207 && !m.steps[2].key
        && !strcmp(m.steps[2].command,"spec_next"));
    Configure(m,110);
    Press(110); Frame(0); Expect({"+reload -2"});
    ReleaseKey(110); reload="+use"; Frame(30); Expect({"-reload -2"});
    Frame(20); Expect({"go_away_from_keyboard"});
    local.team=Team::Any;
    Frame(157); Frame(200); Expect({});
    local.ownIdleBot=true;
    Frame(1); Expect({"spec_next"});
    local.team=Team::Survivor; local.ownIdleBot=false; Frame(1); Expect({});
    reload="+reload";
    Press(110); ReleaseKey(110); Frame(0); Frame(50);
    Expect({"+reload -2","-reload -2","go_away_from_keyboard"});
    Frame(157); Frame(1500); Expect({}); // server refused idle, no click on a live gun
    m=Preset(1,true);
    Configure(m,WheelUp);
    Press(WheelUp); ReleaseKey(WheelUp); Frame(0); Frame(25); Frame(5); Frame(10); Frame(25); Frame(5);
    Expect({"+attack -2","-attack -2","slot1; scripted_user_func slot1","+attack2 -2","-attack2 -2","slot2"});
    m=Preset(3,true);
    Configure(m,111);
    Press(111); Frame(0); Frame(20); Frame(7); Frame(14); Frame(7);
    Expect({"+attack2 -2","-attack2 -2","lastinv","lastinv","+attack2 -2"});
    ReleaseKey(111); Frame(); Expect({"-attack2 -2"});
    m=Preset(4,true);
    Configure(m,65);
    ground=0;
    Press(65); Frame(0); Frame(40); Expect({});
    ground=1; Frame(1); Expect({"+jump -2"});
    ground=0; Frame(18); Frame(220); Expect({"-jump -2"});
    ground=1; Frame(); Expect({"+jump -2"});
    ReleaseKey(65); Frame(); Expect({"-jump -2"});
}

static void QuickPresets() {
    local.state=State::Standing;
    Macro m=Preset(8,true);
    local.weapon=Weapon::Rifle;
    m.weapon=Weapon::Primary;
    Configure(m,110);
    auto tap=[](){ Press(110); ReleaseKey(110); Frame(0); };
    tap(); Expect({}); // no melee weapon or primary
    inventory={11,22,11,1,0,"slot1"};
    weapon.current=11; weapon.canReturn=true;
    tap(); Expect({"slot2"});
    Frame(70); weapon.current=22; local.weapon=Weapon::Melee; Frame(220); Expect({});
    weapon.ready=true; Frame(1); Expect({"+attack -2","-attack -2"});
    weapon.ready=false; Frame(5); Expect({});
    weapon.swinging=true; Frame(8); Frame(17); Expect({});
    weapon.swinging=false; Frame(1); Expect({"slot1"}); // cooldown still running
    local.weapon=Weapon::Rifle;
    Frame(15); Expect({});
    tap(); Expect({"slot2"});
    weapon.current=33; Frame(1); weapon.current=22; weapon.ready=true; Frame(1); Expect({});
    inventory.original=22;
    m.weapon=Weapon::Any;
    Configure(m,110);
    tap(); Expect({"+attack -2","-attack -2"}); // already deployed
    weapon.nextPrimary=2; weapon.ready=false; Frame(150); Expect({});
    weapon.ready=true; Frame(1); Expect({"slot1"}); // missed the swing between frames
    m=Preset(7,false);
    Configure(m,110);
    inventory={22,55,22,4,1,"slot2"};
    tap(); Expect({"slot5"});
    weapon.current=55; weapon.ready=false; Frame(120); Expect({});
    weapon.ready=true; Frame(1); Expect({"+attack -2","-attack -2"});
    Frame(400); Expect({});
    weapon.current=11; ++weapon.medicine; Frame(1); Expect({"slot2"});
    Frame(20); Expect({});
    tap(); Expect({"slot5"});
    weapon.current=55; Frame(1); Expect({"+attack -2","-attack -2"});
    weapon.canReturn=false; ++weapon.medicine; Frame(1); Expect({});
    Frame(20); tap(); Expect({"slot5"});
    Frame(4001); Frame(1); Expect({});
    tap(); Expect({"slot5"});
    Stop(); Frame(1); Expect({});
    m=Preset(8,false);
    m.steps[1]=m.steps[0]; m.steps[1].at=1;
    m.steps[0]={}; strcpy_s(m.steps[0].command,"+duck"); m.count=2;
    Configure(m,110);
    weapon.current=22; weapon.ready=false;
    tap(); Frame(1); Expect({"+duck -2","slot2"});
    Frame(29); Expect({"-duck -2"});
    Stop();
}

static void WeaponPresets() {
    local.state=State::Standing;
    local.weapon=Weapon::Pistol;
    local.weaponHandle=1234;
    Macro m=Preset(5,true);
    assert(!m.pass && m.mode==Mode::Hold && m.weapon==Weapon::PistolRapid);
    Configure(m,Mouse1);
    assert(!NeedsShotgunCapacity());
    Press(Mouse1,false); ReleaseKey(Mouse1,false); Frame(); Expect({}); // not ready, native input wins
    local.rapidReady=true; Frame();
    Press(Mouse1); ReleaseKey(Mouse1); Frame(); Expect({"+attack -2","-attack -2"});
    Press(Mouse1); Frame(); Expect({"+attack -2"});
    Frame(10); Expect({"-attack -2"}); Frame(39); Expect({}); Frame(1); Expect({"+attack -2"});
    local.rapidReady=false; Frame(); Expect({"-attack -2"});
    local.rapidReady=true; Frame(60); Expect({}); ReleaseKey(Mouse1);
    local.state=State::Down; Frame(); Press(Mouse1,false); ReleaseKey(Mouse1,false);
    local.state=State::Standing; local.weapon=Weapon::Rifle; Frame();
    Press(Mouse1,false); ReleaseKey(Mouse1,false); Frame(); Expect({});
    local.weapon=Weapon::Pistol; Frame();
    Press(Mouse1); ++local.weaponHandle; Frame(); ReleaseKey(Mouse1); Frame(); Expect({});

    m=Preset(6,false);
    local.weapon=Weapon::Shotgun;
    Configure(m,110);
    assert(NeedsShotgunCapacity() && m.mode==Mode::Toggle);
    Macro imported;
    assert(DecodeItem(EncodeItem(m),imported) && imported.weapon==Weapon::ShotgunReload);
    Press(110,false); ReleaseKey(110,false); Frame(); Expect({}); // existing shotgun option
    local.reloadAvailable=true; Frame();
    Press(110); ReleaseKey(110); Frame(); Expect({});
    assert(reloadChecks==1);
    reloadReady=true; Frame(249); Expect({}); assert(reloadChecks==1);
    Frame(1); Expect({"+reload -2"}); Frame(24); Expect({"-reload -2"});
    reloadReady=false; Frame(226); Expect({}); // top-up pauses, still toggled on
    reloadReady=true; Frame(250); Expect({"+reload -2"});
    Press(110); ReleaseKey(110); Frame(); Expect({"-reload -2"});
    Frame(250); Expect({});
    Press(110); ReleaseKey(110); Frame(); Expect({"+reload -2"});
    ++local.weaponHandle; Frame(); Expect({"-reload -2"}); Frame(300); Expect({});
    local=Player{}; local.team=Team::Survivor;
}

static void Scheduling() {
    Player p; p.team=Team::Survivor;
    Timeline t({Binding,EngClientCmdUnrestricted});
    Macro a,b;
    a.count=2; a.steps[0].key=107; a.steps[1].key=107; a.steps[1].at=12;
    b.count=1; strcpy_s(b.steps[0].command,"+attack");
    t.Start(a,0,0);
    t.Pump(0,Down,p);
    t.Pump(12,Down,p);
    t.Start(b,0,18);
    t.Pump(18,Down,p);
    t.Pump(42,Down,p);
    Expect({"+attack -2"});
    t.Pump(48,Down,p); Expect({"-attack -2"}); assert(!t.Active());
    b.mode=Mode::Count; b.times=3; b.gap=10;
    t.Start(b,1,100);
    for (int i=100;i<=220;i+=10) t.Pump(i,Down,p);
    Expect({"+attack -2","-attack -2","+attack -2","-attack -2","+attack -2","-attack -2"});
    assert(!t.Active());
    b.mode=Mode::Toggle;
    t.Start(b,110,300); t.Pump(300,Down,p); t.Start(b,110,301);
    Expect({"+attack -2","-attack -2"}); assert(!t.Active());
    b.steps[0].jitter=5; b.steps[0].durationJitter=12; b.gapJitter=30;
    Cycle cycle; unsigned seed=1777;
    for (int i=0; i<100; ++i) {
        cycle.Plan(b,seed);
        Timing c=cycle.notes[0];
        assert(c.begin>=0 && c.begin<=5 && c.end-c.begin>=18 && c.end-c.begin<=42);
        assert(cycle.length>=c.end && cycle.length<=c.end+40);
    }
    Library test;
    a.chord.Append(110);
    assert(test.Add(a));
    b.chord.Append(83); b.chord.Append(11); b.chord.Append(110);
    b.team=Team::Survivor; b.weapon=Weapon::Primary; b.actor=2;
    assert(test.Add(b));
    held[83]=held[11]=true; p.actor=2; p.weapon=Weapon::Melee;
    assert(Match(test,p,110,Down)==0);
    p.weapon=Weapon::Rifle; assert(Match(test,p,110,Down)==1);
    held[83]=false; assert(Match(test,p,110,Down)==0);
    assert(test.Add(a) && Conflict(test,0)==2);
    held[11]=false;
    skmacro::Chord chord;
    assert(chord.Append(80) && !chord.Append(80) && chord.Append(113) && !chord.Append(20));
    assert(!Bindable(70) && !Bindable(106) && Bindable(51) && Bindable(64));
}

static void GatesAndCommands() {
    Macro m;
    wcscpy_s(m.name,L"Fire");
    m.count=1;
    m.steps[0].key=107;
    m.steps[0].duration=800;
    m.mode=Mode::Hold;
    Configure(m,110);
    blocked=true; Press(110,false); ReleaseKey(110,false); blocked=false; Frame(); Expect({});
    for(int i=0;i<7;++i) {
        Press(110); Frame(); Expect({"+attack -2"});
        if (i==0) foreground=false;
        if (i==1) g_menuVisible=true;
        if (i==2) blocked=true;
        if (i==3) gameUi=true;
        if (i==4) playable=false;
        if (i==5) Pump(false,false,7,true);
        Frame(1,i==6?8:7);
        Expect({"-attack -2"});
        ReleaseKey(110);
        foreground=playable=true;
        g_menuVisible=blocked=gameUi=false;
        Frame(); Frame(); Expect({});
    }
    Configure(m,110,true);
    Press(110,false); Frame(); Expect({"+attack -2"});
    held[110]=false; // Source routed this up to the native binding instead.
    Frame(); Expect({"-attack -2"});
    Command("+skeeto_macro","1","110"); Frame(); Expect({"+attack -2"});
    Command("-skeeto_macro","1","111"); Frame(); Expect({});
    Command("-skeeto_macro","1","110"); Frame(); Expect({"-attack -2"});
    Command("skeeto_macro","1"); Frame(); Expect({"+attack -2"});
    Command("skeeto_macro_stop"); Frame(); Expect({"-attack -2"});
    Command("skeeto_macro","off"); Worker(); Frame();
    Press(110,false); Frame(); ReleaseKey(110,false); Expect({});
    Command("skeeto_macro","on");
    Command("skeeto_macro","off");
    assert(!Enabled());
    Worker(); Frame(); Worker(); Frame();
    Command("skeeto_macro","on"); Worker(); Frame();
    assert(Enabled());
    Configure(m,53);
    Press(53); Frame(); Expect({"+attack -2"});
    assert(CapturesMenuKeys());
    ReleaseKey(53); Frame(); Expect({"-attack -2"});
    assert(!CapturesMenuKeys());
}

static void ExtraTriggers() {
    // Deliver test messages to a private message-only window. No system input.
    g_gameHwnd=CreateWindowExW(0,L"STATIC",L"",0,0,0,0,0,HWND_MESSAGE,nullptr,nullptr,nullptr);
    assert(g_gameHwnd);
    auto send=[](UINT msg, WPARAM vk, LPARAM data=0) { SendMessageW(g_gameHwnd,msg,vk,data); };
    extra::MouseState buttons;
    assert(!buttons.Update(1,31));
    assert(buttons.Update(1,32)==32 && !buttons.Update(1,32));
    assert(!buttons.Update(2,0) && buttons.Update(2,1u<<31)==(1u<<31));
    assert(buttons.Update(1,0)==32 && buttons.Update(2,0)==(1u<<31));

    Macro m=Preset(4,true);
    m.mode=Mode::Hold;
    m.steps[0].duration=200;
    Configure(m,F13);
    assert(!KeyEvent(F13,1) && !KeyEvent(114,1)); // neither a joystick nor an extra key is a Source bind
    send(WM_KEYDOWN,VK_F13); send(WM_KEYDOWN,VK_F13,1u<<30);
    Frame(); Expect({"+jump -2"});
    assert(extra::Held(F13) && extra::Presses(F13)==1);
    send(WM_KEYUP,VK_F13); Frame(); Expect({"-jump -2"});
    send(WM_KEYDOWN,VK_F13); Frame(); Expect({"+jump -2"});
    send(WM_KILLFOCUS,0); Frame(); Expect({"-jump -2"});
    send(WM_KEYDOWN,VK_F13,1u<<30); Frame(); Expect({});
    send(WM_KEYUP,VK_F13);

    m.mode=Mode::Once;
    Configure(m,WheelLeft);
    send(WM_MOUSEHWHEEL,MAKEWPARAM(0,-120)); Frame(); Expect({"+jump -2"});
    Frame(201); Expect({"-jump -2"});
    send(WM_MOUSEHWHEEL,MAKEWPARAM(0,120)); Frame(); Expect({});
    m.mode=Mode::Hold;
    assert(!ValidMacro(m));
    m.chord={};
    m.chord.Append(F13+1); m.chord.Append(110);
    Library lib,decoded;
    lib.enabled=true;
    assert(lib.Add(m) && DecodeLibrary(EncodeLibrary(lib),decoded));
    assert(m.chord.Same(decoded.list[0].chord) && Apply(decoded));
    Worker(); Frame();
    Press(110,false); ReleaseKey(110,false); Frame(); Expect({});
    send(WM_KEYDOWN,VK_F14); Press(110); Frame(); Expect({"+jump -2"});
    send(WM_KEYUP,VK_F14); Frame(); Expect({"-jump -2"}); ReleaseKey(110);
    m.steps[0]={}; m.steps[0].key=F13;
    assert(!ValidMacro(m) && !DecodeItem(EncodeItem(m),m));
    assert(!wcscmp(KeyName(TriggerLimit-1),L"M32") && !wcscmp(KeyName(F13+11),L"F24"));

    Command("skeeto_macro","off"); Worker(); Frame();
    unsigned before=extra::Presses(F13);
    send(WM_KEYDOWN,VK_F13); send(WM_KEYUP,VK_F13);
    assert(before==extra::Presses(F13));
    assert(extra::Listen(extra::Watch::Capture));
    send(WM_KEYDOWN,VK_F13); send(WM_KEYUP,VK_F13);
    send(WM_KEYDOWN,VK_VOLUME_UP); send(WM_KEYUP,VK_VOLUME_UP);
    assert(extra::Presses(F13)==before+1 && extra::Presses(BrowserBack+9)==1);
    assert(!extra::Held(F13));
    DestroyWindow(g_gameHwnd); g_gameHwnd=nullptr;
    assert(extra::LostFocus());
}

static void Document(const wchar_t* dir) {
    Library lib;
    storage::Load(dir,lib);
    assert(storage::Writable() && lib.enabled && lib.list.size()==1);
    Macro m=Preset(0,true);
    wcscpy_s(m.name,L"组合 \"A\" / 测试");
    m.chord.Append(84); m.chord.Append(110);
    assert(lib.Add(m));
    Library fresh;
    auto json=EncodeLibrary(lib);
    assert(DecodeLibrary(json,fresh) && json==EncodeLibrary(fresh));
    assert(!DecodeLibrary(json+"extra",fresh));
    assert(!DecodeLibrary(json.substr(0,json.size()/2),fresh));
    assert(EncodeLibrary(fresh)==json);
    assert(DecodeItem(EncodeItem(m),m) && !m.enabled);
    assert(!DecodeItem("{}",m));
    assert(!ValidCommand("+attack;quit") && !ValidCommand("-jump") && !ValidCommand("skeeto_macro 1"));
    assert(!ValidCommand("+attack 15"));
    assert(!ValidCommand("+skeeto_macro 2") && !ValidCommand("slot1\nslot2"));
    assert(ValidCommand("+duck") && ValidCommand("impulse 100") && ValidCommand("go_away_from_keyboard"));
}

static void Editor() {
    using namespace editor;
    Command("skeeto_macro_editor"); Expect({"gameui_activate"});
    gameUi=true; Frame(); DrawEditor(1360,760);
    assert(view && view->book.list.size()==1);
    view->inGame=true;
    auto click=[](Act a,int i=0){view->Activate({{},a,i});};
    click(Act::Preset,0); click(Act::Button,83); click(Act::Button,111); click(Act::Ok);
    assert(view->Item().chord.Main()==111 && view->Item().chord.size==2);
    assert(!strcmp(view->Item().steps[1].command,"go_away_from_keyboard"));
    click(Act::Timing); click(Act::SetMode,3); click(Act::Adjust,(int)Field::Gap);
    click(Act::Cancel); assert(view->Item().mode==Mode::Once && view->Item().gap==0);
    click(Act::Add); click(Act::Choose,5); assert(view->Item().count==4);
    click(Act::Delete); assert(view->Item().count==3);
    click(Act::Add); click(Act::Key); click(Act::Button,83); click(Act::Button,65); click(Act::Ok);
    assert(view->Item().count==5 && view->Item().steps[3].key==83 && view->Item().steps[4].key==65);
    assert(view->Item().steps[3].at==view->Item().steps[4].at);
    click(Act::Step,1); click(Act::Action); click(Act::Key);
    click(Act::Button,79); click(Act::Button,107); click(Act::Ok);
    assert(view->Item().count==6 && view->Item().steps[1].key==79 && view->Item().steps[2].key==107);
    assert(view->Item().steps[2].at==50 && view->Item().steps[2].duration==7 && view->Item().steps[3].at==207);
    click(Act::Preview); Frame(); Expect({});
    click(Act::Record); click(Act::Ok); Expect({"gameui_hide"});
    gameUi=false; Frame(); Press(28,false); Frame();
    blocked=true; Frame(); ReleaseKey(28,false); Frame(); Expect({});
    blocked=false; Frame(); Expect({"gameui_activate"});
    gameUi=true; Frame(); DrawEditor(1360,760);
    assert(view->Item().count==6 && view->dirty);
    click(Act::Record); click(Act::Ok); Expect({"gameui_hide"});
    gameUi=false; Frame();
    Press(28,false); Frame(6); held[28]=false; Frame(5);
    Press(113,false); ReleaseKey(113,false); Frame();
    Press(skmacro::Escape); Frame(); ReleaseKey(skmacro::Escape);
    Expect({"gameui_activate"});
    gameUi=true; Frame(); DrawEditor(1360,760);
    assert(view->Item().count==2 && view->Item().steps[0].duration==11 && view->Item().steps[1].key==113);
    click(Act::Save); Worker(); Frame();
    click(Act::Exit); Expect({"gameui_hide"});
    assert(!EditorWanted());
    gameUi=false; connected=false; g_mainUiOwned=true;
    OpenEditor(); Frame(); DrawEditor(1360,760);
    click(Act::New);
    view->Current().duration=3000; view->Current().durationJitter=1000;
    click(Act::Action); click(Act::Choose,30);
    assert(QuickStep(view->Current())==Quick::Melee && view->Current().duration==10
        && !view->Current().durationJitter);
    view->book.next=MaxId;
    std::wmemset(view->Item().name,L'甲',47); view->Item().name[47]=0;
    click(Act::Clone);
    assert(wcslen(view->Item().name)==47 && wcsstr(view->Item().name,L" · 99999999"));
    SuspendEditorInput(true); g_mainUiOwned=false; Frame(); assert(!EditorWanted());
    g_mainUiOwned=true; Frame();
    assert(EditorWanted() && view->dirty && view->Item().id==MaxId);
    click(Act::Exit); click(Act::Ok); Expect({});
}
int wmain(int argc,wchar_t** argv) {
    assert(argc==2);
    Startup(argv[1]);
    assert(!Enabled());
    RegisterCommands();
    assert(callbacks.size()==5);
    local.team=Team::Survivor;
    Frame();
    Presets(); QuickPresets(); WeaponPresets(); Scheduling(); ExtraTriggers(); GatesAndCommands(); Document(argv[1]); Editor();
    puts("PASS macros: portable presets, release ownership, real timings, overlap, gates, editor, recording, JSON and persistence");
}
