"""Verify interaction HUD style selection, fill clipping and original-drawing fallback."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, block, compile_cpp, check_fixture, write_cpp

PROGRAM = r"""
#include "hud/shared/skeeto_interaction_skin.h"
#include "hud/interaction/skeeto_interaction_draw.h"
#include "hud/satellite/skeeto_interact_hud.h"
#include <atomic>
#include <algorithm>
#include <cwchar>
#include "hud/shared/skeeto_hud_finish.h"
#include "hud/shared/skeeto_world_hud_scale.h"
#include "hud/world/skeeto_world_notice_state.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <initializer_list>

static int lookups, draws, fillEnd;
static bool available = true;
static float fillUv;
static const char* material;
int SurfHudMat(const char* name) { ++lookups; material = name; return 12; }
bool SurfHudMatSize(int id, int* w, int* h) {
    assert(id == 12);
    *w = available ? 1024 : 64;
    *h = available ? 256 : 64;
    return true;
}
void SurfColor(int, int, int, int) {}
bool SurfDrawTexturedUv(int x0, int, int x1, int, int id, float, float t0, float u1, float) {
    assert(id == 12 && x1 > x0);
    ++draws;
    if (t0 > 0.8f) { fillEnd = x1; fillUv = u1; }
    return true;
}

static int labels, panels, fills, meters, width;
static unsigned long g_worldNoticeFont = 14;
unsigned long SurfAcquireWorldNamesFont(int tall, int* line) { *line = tall; return tall; }
int SurfTextWFont(unsigned long font, const wchar_t*) { return 4 * font; }
void SurfTextAt(unsigned long font, int, int, COLORREF, const wchar_t*) {
    assert(font >= 12 && font <= 22); ++labels;
}
void SurfFill(int x, int y, int r, int b) { assert(r > x && b > y); ++fills; }
namespace skfinish {
void Plate(int, int, int w, int h, COLORREF, int a) {
    assert(w > 0 && h > 0 && a > 0 && a <= 110); ++panels;
}
void Meter(int, int, int w, int h, float f, COLORREF, int) {
    assert(w > 0 && h > 0 && f == .5f); ++meters; width = w;
}
bool Icon(Mark, int, int, int, COLORREF, int) { return available; }
}
#define UiText(id,text) text
%WORLD%

// Exercise the real paint dispatch with an actor, an idle stand-in and
// an unrelated new pawn in the same entity slot.
struct Actor { float start, duration; int action, reviveOwner, reviveTarget, target; };
constexpr int g_offUseActionTarget=20;
struct FixtureObject { int script; char title[64], sub[64]; };
FixtureObject door{0,"Bunker door",""}, box{0x1043}, script{0,"Repair","Hold the switch"};
struct ClientClass { const char* name; int table; };
ClientClass doorType{"CButtonTimed",1}, boxType{"CPhysicsProp",2}, scriptType{"CPointScriptUseTarget",3};
void* EntFromHandleStrict(int h) {
    return h==0x1041 ? &door : h==0x1042 ? &box : h==0x1043 ? &script : nullptr;
}
ClientClass* EntClientClass(int i) { return i==65 ? &doorType : i==66 ? &boxType : &scriptType; }
int FindOffset(int type,const char* name) {
    if(type==2) return !strcmp(name,"m_hScriptUseTarget") ? 0 : -1;
    return !strcmp(name,"m_sUseString") ? 4 : !strcmp(name,"m_sUseSubString") ? 68 : -1;
}
bool EntReadBlock(void* p,int off,void* out,size_t n) {
    assert((off==4 || off==68) && n==64); memcpy(out,(char*)p+off,n); return true;
}
int resolutions;
void MapHudResolveText(const char* text,wchar_t (&out)[64]) {
    ++resolutions; swprintf_s(out,L"%hs",text);
}
Actor localPawn{10,4,1}, botPawn{10,4,8};
constexpr int g_offProgStart=0, g_offProgDur=4, g_offUseAction=8, g_offReviveOwner=12, g_offReviveTarget=16;
static float stamp=12;
int samples, timeFields;
bool actionReadable=true, timingReadable=true;
float EngLastTimeStamp() { ++samples; return stamp; }
bool PtrCommitted(const void* p) { return p!=nullptr && timingReadable; }
bool EntRead(void* p,int off,float* out) {
    ++timeFields;
    if(!p || !timingReadable || off<0 || off>0x4000) return false;
    memcpy(out,(char*)p+off,sizeof(*out)); return true;
}
bool EntRead(void* p,int off,int* out) {
    if (off==g_offUseAction && !actionReadable) return false;
    memcpy(out,(char*)p+off,sizeof(*out)); return true;
}
int EntReadHandleIndex(void* p,int off) { int v; EntRead(p,off,&v); return v; }
std::atomic_bool g_run{true};
void* g_engine=&localPawn;
bool EntReadable(void* e) { return !!e; }
void* EntGet(int i) { return i==1 ? &localPawn : &botPawn; }
bool EngInGame() { return true; }
bool EngDrawingLoading() { return false; }
int EngLocal() { return 1; }
bool MenuEnsureSurf() { return true; }
bool SkeetoFeaturesOn() { return true; }
bool SurfGetScreenSize(int* w,int* h) { *w=1500; *h=1024; return true; }
unsigned long SurfAcquireOwnedHudFont(SurfOwnedHudFont&,int px,int,int,const char*) { return px; }
int HudScalePx(int n,int) { return n; }
static int placed;
void HudFinalizePos(bool*,int*,int*,int,int,int,int,int,int* x,int* y) { *x=*y=0; ++placed; }
static bool preview;
constexpr int kMenuPageInteractHud=4;
bool HudMenuPage(int) { return preview; }
int g_interactHudScale=100,g_interactHudFont=14,g_optInteractHudAlign,g_interactHudOffX,g_interactHudOffY;
bool g_optInteractHudAbs,g_optInteractHud;
unsigned long g_interactHudFontId;
int g_interactHudFontPx;
#include "settings/skeeto_hud_gate_settings.h"
static HudSuiteSettings testSuites{ HudSuite::Bloom };
const HudSuiteSettings& g_hudSuites = testSuites;
int screenCalls, overheadCalls, lastLift;
HudSuite screen, overhead;
const wchar_t* caption;
bool attached, missing;
const interaction_hud::MapPrompt* shown;
bool interaction_hud::DrawPersonal(HudSuite theme,bool suite,int,int,float frac,float seconds,const wchar_t* label,
                                   const interaction_hud::MapPrompt* prompt) {
    shown=prompt;
    ++screenCalls; screen=theme; attached=suite; caption=label;
    assert(preview ? frac==.62f : (frac==.5f && seconds==2.f));
    return !missing;
}
bool interaction_hud::OverheadBatch::draw(int,int,WorldHudScale,float,float,int lift) {
    lastLift=lift;
    ++overheadCalls; overhead=style; return !missing;
}
TeamHudSlot roster[kTeamHudMax]{};
const TeamHudSlot (&g_teamHudSlots)[kTeamHudMax]=roster;
int g_localUserId=9;
bool g_optWorldBlackWhite, g_worldBileAnyActive, g_worldWitchStartleAny;
struct Notice {WorldNoticePlayer player;} g_worldBileNotices[1],g_worldWitchStartleNotice[1];
bool WorldNoticeHeadScreen(int ent,float* x,float* y,int,int,WorldHudScale&,const void* sampled) {
    *x=400; *y=300; return EntGet(ent)==sampled;
}
%TIMING%
void WorldActions(bool suiteProgress) {
    const bool actions=true;
    const int sw=1500,sh=1024;
    %ACTIONS%
}
#undef UiText
void CheckDispatch() {
    using namespace interaction_hud;
    g_selfInteractionStyle=4; g_worldInteractionStyle=7;
    TeamHudSlot& bot=roster[0];
    bot.ent=2; bot.present=true; bot.sampledPawn=&botPawn;
    bot.actionProgress=.5f; bot.actionRemain=2.f;
    g_optInteractHud=true;
    auto paintBot=[&] { InteractHudPaint(&bot,InteractHudSample(bot)); };
    g_run=false;
    InteractHudPaint(nullptr,{});
    assert(!samples && !timeFields && !screenCalls);
    g_run=true;
    const auto sample=InteractHudSample(bot);
    InteractHudPaint(&bot,sample);
    assert(samples==1 && timeFields==2);
    assert(screenCalls==1 && screen==HudSuite::Bloom && attached && !wcscmp(caption,L"灌油中"));
    InteractHudPaint(nullptr,{});
    assert(samples==2 && timeFields==4);
    assert(screenCalls==2 && screen==HudSuite::Signal && !attached && !wcscmp(caption,L"治疗中"));
    // A fresh suite sample must not reuse the roster's previous action fraction.
    botPawn.start=0;
    stamp=botPawn.duration+.12f;
    const auto endpoint=InteractHudSample(bot);
    assert(endpoint.pawn==&botPawn && endpoint.fraction==1 && endpoint.remain==0);
    stamp=std::nextafter(stamp,5.f);
    assert(!InteractHudSample(bot).pawn && samples==4 && timeFields==8);
    botPawn.start=10; stamp=12;
    localPawn.reviveOwner=2;
    assert(!wcscmp(InteractionCaption(&localPawn),L"正被救起"));
    localPawn.reviveOwner=0; localPawn.reviveTarget=2;
    assert(!wcscmp(InteractionCaption(&localPawn),L"救人中"));
    localPawn.reviveTarget=0; localPawn.action=11;
    for (int action : {0,99}) {
        botPawn.action=action;
        assert(!InteractHudSample(bot).pawn);
        paintBot();
    }
    botPawn.action=8;
    actionReadable=false; paintBot(); actionReadable=true;
    const int beforeFailure=samples, fieldsBeforeFailure=timeFields;
    timingReadable=false; paintBot(); timingReadable=true;
    assert(samples==beforeFailure && timeFields==fieldsBeforeFailure+1);
    botPawn.duration=31; paintBot(); botPawn.duration=4;
    assert(screenCalls==2);
    WorldActions(true);
    assert(overheadCalls==1 && overhead==HudSuite::Bloom);
    WorldActions(false);
    assert(overheadCalls==2 && overhead==HudSuite::Koi);
    bot.idleOwnerUid=g_localUserId;
    WorldActions(true);
    bot.idleOwnerUid=0; bot.sampledPawn=&localPawn;
    WorldActions(true);
    InteractHudPaint(&bot,sample); // Roster identity changed during native paint.
    paintBot();
    assert(overheadCalls==2 && screenCalls==2);
    bot.sampledPawn=&botPawn; bot.dead=true;
    WorldActions(true); assert(overheadCalls==2);
    bot.dead=false;
    g_worldBileAnyActive=true;
    g_worldBileNotices[0].player={bot.ent,&localPawn};
    WorldActions(true); assert(lastLift==0);
    g_worldBileNotices[0].player.sampledPawn=&botPawn;
    WorldActions(true); assert(lastLift==110);
    g_worldWitchStartleAny=true;
    g_worldWitchStartleNotice[0].player={bot.ent,&localPawn};
    WorldActions(true); assert(lastLift==110);
    g_worldWitchStartleNotice[0].player.sampledPawn=&botPawn;
    WorldActions(true); assert(lastLift==122);
    botPawn.duration=0;
    paintBot();
    stamp=16; InteractHudPaint(nullptr,{});
    assert(screenCalls==2);
    preview=true; InteractHudPaint(nullptr,{}); preview=false;
    assert(screenCalls==3 && !wcscmp(caption,L"互动中"));
    stamp=12; botPawn.duration=4; missing=true; g_optInteractHud=false;
    paintBot();
    assert(!placed && meters==1);
    // A failed attached style and a different standalone style share one
    // atlas. Keep one lookup per frame and retain a readable fallback.
    g_optInteractHud=true;
    const int before=screenCalls;
    for(int i=0;i<30;++i) paintBot();
    assert(screenCalls==before+30 && attached && screen==HudSuite::Bloom && meters==31);
    missing=false;
    paintBot();
    assert(screenCalls==before+31 && attached && meters==31);
    InteractHudPaint(nullptr,{});
    assert(screenCalls==before+32 && !attached && screen==HudSuite::Signal && !wcscmp(caption,L"互动中"));
    assert(g_selfInteractionStyle==4 && g_worldInteractionStyle==7);
    g_optInteractHud=false;
    for (auto theme : {HudSuite::Mw4,HudSuite::Bf6}) {
        testSuites.active=theme;
        botPawn={10,4,10,0,0,0x1041};
        const int initial=screenCalls;
        paintBot();
        assert(screenCalls==initial+1 && attached && screen==theme && shown);
        assert(!wcscmp(shown->lines[0],L"Bunker door") && !shown->lines[1][0]);
        botPawn.action=11; botPawn.target=0x1042;
        strcpy_s(script.sub,"Hold the switch");
        paintBot();
        assert(shown && !wcscmp(shown->lines[0],L"Repair") && !wcscmp(shown->lines[1],L"Hold the switch"));
        const int cached=resolutions;
        paintBot(); assert(resolutions==cached);
        strcpy_s(script.sub,"Almost done"); paintBot();
        assert(resolutions==cached+1 && !wcscmp(shown->lines[1],L"Almost done"));
        box.script=0x2043; paintBot(); box.script=0x1043;
        assert(!shown && !wcscmp(caption,L"互动中") && screenCalls==initial+5);
        botPawn.target=0x2042; paintBot();
        assert(!shown && screenCalls==initial+6);
        botPawn.duration=0; paintBot();
        botPawn.duration=4; stamp=15; paintBot(); stamp=12;
        assert(screenCalls==initial+6);
    }
    meters=0;
}
int main() {
    CheckDispatch();
    using namespace interaction_hud;
    assert(kDefaultStyle == 2);
    assert(NormalizeStyle(-1) == 2 && NormalizeStyle(3) == 3);
    assert(NextStyle(0, -1) == kStyleCount-1 && NextStyle(3, -1) == 2);
    for(int style=0;style<kStyleCount;++style) {
        assert(NextStyle(style) == (style+1)%kStyleCount);
        assert(NextStyle(NextStyle(style),-1) == style);
        assert(StyleSuite(style) == (style<=3 ? HudSuite::Off : HudSuite(style-3)));
        if (style>3) assert(!Resolve(style) && lookups == 0);
    }
    assert(StyleSuite(4)==HudSuite::Signal && StyleSuite(5)==HudSuite::DeadPrint);
    assert(StyleSuite(13)==HudSuite::Bloom && StyleSuite(14)==HudSuite::Mw4);
    assert(StyleSuite(15)==HudSuite::Bf6 && StyleSuite(kStyleCount)==HudSuite::Off);
    assert(!Resolve(99) && lookups==0);
    assert(!Resolve(3) && lookups == 0);
    assert(!Resolve(0) && lookups == 0);
    available = false;
    assert(!Resolve(1) && draws == 0);
    available = true;
    for (int mode : {1, 2}) {
        auto skin = Resolve(mode);
        assert(skin && strstr(material, mode == 1 ? "style_1" : "style_2"));
        const int height = Height(skin, 200);
        assert(height > 20 && height < 40);
        draws = 0;
        assert(Draw(skin, 10, 20, 200, height, 0.f) && draws == 1);
        draws = 0;
        assert(Draw(skin, 10, 20, 200, height, 0.5f) && draws == 2);
        assert(std::abs(fillUv - 0.5f) < 0.001f);
        const int half = fillEnd;
        assert(Draw(skin, 10, 20, 200, height, 1.f));
        assert(fillUv == 1.f && fillEnd > half && fillEnd < 210);
    }
    for (float factor : {.5f, 1.f, 1.25f}) {
        WorldHudScale scale{factor};
        for (bool present : {true, false}) {
            available = present;
            for (int mode : {0, 1, 2, 3}) {
                g_worldInteractionStyle = mode;
                meters = draws = labels = fills = 0;
                WorldNoticeDrawActionProgress(300, 400, -1.f, 0.f, scale);
                assert(!meters && !draws && !labels && !fills);
                WorldNoticeDrawActionProgress(300, 400, .5f, 1.2f, scale);
                assert(labels == 1);
                if (mode == 3) assert(!draws && !meters && fills > 0);
                else if (present && mode) assert(draws == 2 && !meters);
                else assert(!draws && meters == 1 && width == scale.Px(86));
            }
            labels = panels = 0;
            WorldNoticeDrawTrophy(120, 90, 220, L"TANK", scale.Badge());
            WorldNoticeDrawRescue(120, 90, 220, scale.Badge());
            WorldNoticeDrawFriendlyFire(120, 90, 220, scale.Badge());
            WorldNoticeDrawBile(120, 90, 220, scale.Badge());
            WorldNoticeDrawWitchStartle(120, 90, 220, scale.Badge());
            assert(labels == 4 && panels == 1);
        }
    }
}
"""

world = (CORE / "hud/world/skeeto_world_notice.cpp").read_text(encoding="utf-8-sig")
PROGRAM = PROGRAM.replace("%WORLD%", "\n".join(
    block(world, rf"^(?:static )?void WorldNotice{fn}\(") for fn in
    ("Caption", "DrawTrophy", "DrawRescue", "DrawFriendlyFire", "DrawActionProgress", "DrawBile", "DrawWitchStartle")))

team = (CORE / "hud/team/skeeto_team_roster.cpp").read_text(encoding="utf-8-sig")
personal = (CORE / "hud/satellite/skeeto_interact_hud.cpp").read_text(encoding="utf-8-sig")
PROGRAM = PROGRAM.replace("%TIMING%", "\n".join([
    block(team, r"^SurvivorProgress ReadSurvivorProgress\("),
    personal[personal.index("static char g_promptTokens"):personal.index("void InteractHudDropFont")],
    block(personal, r"^static const interaction_hud::MapPrompt\* MapUsePrompt\("),
    block(personal, r"^static const wchar_t\* InteractionCaption\("),
    block(personal, r"^SuiteInteraction InteractHudSample\("),
    block(personal, r"^void InteractHudPaint\("),
]))
PROGRAM = PROGRAM.replace("%ACTIONS%", block(world, r"^\tif \(actions\) \{"))

# Exercise the production table rows, not just the enum.
for file, key, var in [
    ("skeeto_team_world_hud_settings.cpp", "world_action_progress_style", "g_worldInteractionStyle"),
    ("skeeto_satellite_hud_settings.cpp", "interacthud_style", "g_selfInteractionStyle"),
]:
    settings = (CORE / "settings" / file).read_text(encoding="utf-8-sig")
    row = next(line for line in settings.splitlines() if f'SkeetoField("{key}", {var})' in line)
    PROGRAM = PROGRAM.replace("int main() {", f"""
int {var} = interaction_hud::kDefaultStyle;
static const SkeetoSettingsField k_{var}[] = {{ {row.strip()} }};
static int Parse_{var}(const char* value) {{
    SkeetoSettingsFieldsLoad(k_{var}, 1, "{key}", value, true);
    return {var};
}}
int main() {{
    assert({var} == 2 && Parse_{var}("0") == 0);
    assert(Parse_{var}("1") == 1);
    assert(Parse_{var}("3") == 3);
    assert(Parse_{var}("4") == 4 && Parse_{var}("13") == 13);
    assert(Parse_{var}("99") == 2);
""", 1)
PROGRAM = '#include "settings/skeeto_settings_fields.cpp"\n' + PROGRAM

with TemporaryDirectory(prefix="skeeto-interaction-hud-") as tmp:
    folder = Path(tmp)
    exe = folder / "interaction.exe"
    compile_cpp([write_cpp(folder / "fixture.cpp", PROGRAM)], exe, flags=CPP17, includes=[CORE])
    check_fixture(exe)
