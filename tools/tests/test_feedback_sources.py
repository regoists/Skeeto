"""Run real JSON parsing, resolution and feedback entry points without Source IO."""
import _fixture_paths
from pathlib import Path
import tempfile
from test_support.harness import CORE, CPP17, block, compile_cpp, locate, run_fixture, write_cpp

PREFIX = r'''
#define _CRT_SECURE_NO_WARNINGS
#include <Windows.h>
#include <cstdio>
#include <atomic>
#include <optional>
#include <algorithm>
#include <cstdlib>
#include <cstring>
#include <cctype>
#include <string>
#include <new>
#include "settings/skeeto_settings_snapshot.h"
#include "clientux/combat/skeeto_style.h"
static DlcCatalog g_cat{};
static unsigned g_catalogGeneration=0;
static int g_styleLimit=64;
static constexpr int kPtWarmCap=256;
static int g_ptWarmCount=0;
static char g_ptWarmName[kPtWarmCap][64]{};
'''

PROVIDERS = r'''
static bool g_optSiVisual=true,g_optSiSound=true,g_optSound=true,g_optIcon=true,g_optFf=true;
static bool hitEnabled=true,g_optHitHead=false,g_optKillFx=false;
static const DlcCatalog* DlcGetCatalog(){return &g_cat;}
static std::vector<std::string> warmed;
static bool IsExec(void* fn){return fn != nullptr;}
static int FakePrecache(const char* name){warmed.emplace_back(name);return int(warmed.size());}
static int (*g_precache)(const char*)=FakePrecache;
static DWORD fixtureNow=1000,g_siStreakLastKillAt=0,g_ciStreakLastKillAt=0;
#define GetTickCount() fixtureNow
static int g_siStreak=0,g_ciStreak=0,g_feedbackStreakWindowSec=3,g_feedbackLogLeft=0;
static int g_ciMeleeStreak=0,g_siMeleeStreak=0;static DWORD g_ciMeleeLastKillAt=0,g_siMeleeLastKillAt=0;
static void* g_engine=(void*)1;
static bool g_haveImpactPos=false;
static float g_lastImpactPos[3]{};
static constexpr DWORD kOverlayClearMsHit=200,kOverlayClearMs=500;
static bool EngInGame(){return true;}
static bool HitModeSiAllowed(){return hitEnabled;}
static bool HitModeCiAllowed(){return hitEnabled;}
static void Log(const char*,...){}
static int eventDamageType=0;
static bool eventBlast=false,eventHeadshot=false,localAttacker=true;
static bool g_pendingCiImpactScan=false;
static bool IsLocalAttacker(void*){return localAttacker;}
static bool DamageKillHudNeedsCommonImpact(){return false;}
static constexpr DWORD kHeadImpactMatchMs=80,kCiTraceMinIntervalMs=40;
static std::atomic<DWORD> g_lastLocalGunImpactAt{0};
static DWORD g_ciTraceImpactAt=0,g_headTraceImpactAt=0,g_lastCiTraceAt=0;
static int g_headTraceEntity=0,traceCalls=0,traceVictim=12;
static CRITICAL_SECTION g_fxHpCs;
struct TraceResultPod {int hitgroup=0;};
static int TraceLocalBulletImpact(const float*,TraceResultPod& trace) {
 ++traceCalls;g_lastCiTraceAt=GetTickCount();trace.hitgroup=1;return traceVictim;
}
static void HitFeedbackClearDeferredCiImpacts() { g_pendingCiImpactScan = false; }
static void RunDeferredCiTrace(){
 ++traceCalls;g_lastCiTraceAt=GetTickCount();g_pendingCiImpactScan=false;g_headTraceImpactAt=g_ciTraceImpactAt;g_headTraceEntity=traceVictim;
}
#include "clientux/combat/skeeto_hit_feedback.h"
static bool EvBool(void*,const char* key){
 return (!strcmp(key,"blast") && eventBlast) || (!strcmp(key,"headshot") && eventHeadshot);
}
static int EvInt(void*,const char* key,int fallback=0){return !strcmp(key,"type")?eventDamageType:fallback;}
static float EvFloat(void*,const char*){return 0;}
static bool eventMelee=false;
static bool EventWeaponIsMelee(void*){return eventMelee;}
static int applied=0,splats=0;
static DlcFx last{};
static void BloodSplatNoteHit(){++splats;}
static void ApplyDlcFx(const DlcFx* fx,bool,float,float,float,DWORD=kOverlayClearMs,bool=false){++applied;last=*fx;}
struct FeedbackVoiceStreak { char source[48]{}; int count=0; DWORD lastKillAt=0; int meleeCount=0; DWORD meleeLastKillAt=0; };
static FeedbackVoiceStreak g_ciVoiceStreak,g_siVoiceStreak;
static void FeedbackAdvanceStreak(const DlcStyle*,int*,DWORD*);
static void FeedbackAdvanceMeleeStreak(const DlcStyle*,int*,DWORD*);
static bool FeedbackResolveKill(const char*,const char*,bool,bool,int,int,FeedbackVoiceStreak*,bool,DlcFx*);
static void CfXhairNoteHit(){}
static bool CfFeedbackWanted(){return false;}
static bool CkptZombieKillsReady(){return false;}
static void CfFeedbackEnqueue(int,int,int,int,int,int){}
static int CfFeedbackSiTarget(int){return -1;}
static const char* EvStr(void*,const char*){return "";}
static int EngPlayerForUserID(int){return 0;}
static bool g_optPauseSampling=false;
static std::string previewSound;
static constexpr int kMenuPageFeedbackPicker=159;
static int g_menuPage=kMenuPageFeedbackPicker,g_menuSub=0;
static void MenuNavigate(int page, int sub = 0, int = -1, int = -2) { g_menuPage = page; g_menuSub = sub; }
static bool g_menuVisible=true,g_menuParked=false;
static int g_feedbackPickerRole=0,g_feedbackPickerCount=0,g_feedbackPickerItems[kDlcMaxStyles+2]{};
static unsigned g_feedbackPickerGeneration=~0u;
static wchar_t g_feedbackPickerQuery[65]{};
static std::atomic_int g_feedbackPickerPreview{0};
static std::atomic_uint g_feedbackPickerText{0};
enum class UiId { FeedbackPickerChannelDisabled, FeedbackPickerFollow, FeedbackPickerOff,
                  FeedbackPickerNoVoice, FeedbackPickerMissing };
static const wchar_t* UiText(UiId id,const wchar_t* fallback) {
 return id==UiId::FeedbackPickerChannelDisabled?L"channel disabled":fallback;
}
static unsigned MainUiServicesText(const wchar_t*,const char*,int){return 1;}
static void SaveSettings(){}


static bool SkeetoFeaturesOn(){return true;}
static bool EngDrawingLoading(){return false;}
static void PlayHitSound(const char* sample){previewSound=sample;}
static std::shared_ptr<const DlcOverlaySequence> g_overlaySequence;
static int g_overlaySequenceCount=0,g_overlaySequenceIndex=0,commandCount=0;
static DWORD g_overlaySequenceStartAt=0,g_overlaySequenceStepMs=0,g_overlayClearAt=0;
static std::string lastCommand;
static void UnlockOverlayCommand(){}
static void EngClientCmd(const char* cmd){++commandCount;lastCommand=cmd;}
'''

CASES = r'''
static bool Check(bool value,const char* message){if(!value)puts(message);return value;}
static void Load(const char* channel,const char* events,const char* id=nullptr){
 std::string json=std::string("{\"id\":\"")+(id?id:channel)+"\",\"name\":\"fixture\",\"channel\":\""+channel+"\","+events+"}";
 AddStyleFromJson(json.c_str());if(!id)DlcSetSelected(channel,channel);
}
static const char* CiMedia="\"hit\":{\"overlay\":\"ci_icon\",\"particle\":\"ci_particle\",\"sound\":\"ci_sound\",\"priority\":9},\"kill\":{\"overlay\":\"ci_icon\",\"sound\":\"ci_sound\",\"priority\":9}";
static const char* SiMedia="\"hit\":{\"overlay\":\"si_icon\",\"particle\":\"si_particle\",\"sound\":\"si_sound\",\"priority\":17},\"kill\":{\"overlay\":\"si_icon\",\"sound\":\"si_sound\",\"priority\":17}";
static bool Warmed(const char* name){
 for(const auto& particle : warmed)if(particle==name)return true;
 return false;
}
static void ClearSink(){applied=0;splats=0;last={};}
static void Fire(bool kill){if(kill)FeedbackSiKill((void*)1);else HitFeedbackSiHit(0,0,0);}
int main(int argc,char** argv){
 if(argc!=2)return 2;const int test=atoi(argv[1]);bool ok=true;
 if(test==0){
  Load("ci",CiMedia);Load("si",SiMedia);DlcSetSelected("si","off");
  for(int visual=0;visual<2;++visual)for(int sound=0;sound<2;++sound)for(int kill=0;kill<2;++kill){
   g_optSiVisual=visual!=0;g_optSiSound=sound!=0;ClearSink();Fire(kill!=0);
   ok &= Check(applied==0 && splats==0 && g_siStreak==0,"SI off must not borrow CI media or advance SI feedback work");
  }
 }else if(test==1 || test==2 || test==18){
  Load("ci",CiMedia);Load("si","\"hit\":{},\"kill\":{}");
  if(test==18)DlcSetSelected("si","not-mounted");
  Fire(test==2);ok &= Check(applied==0,"missing selected SI event/pack must not borrow CI");
 }else if(test==3 || test==4 || test==20){
  Load("ci",CiMedia);Load("si",SiMedia);
  if(test==3){Load("si","\"hit\":{} ,\"kill\":{}");g_optSiSound=false;}
  else {DlcSetSelected("ci","off");g_optSiVisual=false;}
  if(test==20)g_optSiSound=false;
  for(int kill=0;kill<2;++kill){
   ClearSink();Fire(kill!=0);
   if(test==20)ok &= Check(!applied,"explicit CI sources do not fall back to available SI media");
   else ok &= Check(applied==1 && !last.overlay[0] && !last.particle[0] && !last.overlaySequence && !last.particleExtraCount
    && !strcmp(last.sound,test==3?"ci_sound":"si_sound") && last.priority==(test==3?9:17),"missing visual source stays empty while explicit audio retains its priority");
  }
 }else if(test==5 || test==6){
  Load("ci",CiMedia);Load("si",SiMedia);
  const int variants=test==5?1:2;
  for(int n=0;n<variants;++n){
   g_optSiVisual=test==6 && n==0;g_optSiSound=test==6 && n==1;
   for(int kill=0;kill<2;++kill){
    ClearSink();Fire(kill!=0);
    ok &= Check(applied==1 && !strcmp(last.overlay,g_optSiVisual?"si_icon":"ci_icon")
     && !strcmp(last.sound,g_optSiSound?"si_sound":"ci_sound") && last.priority==(g_optSiVisual?17:9),"explicit CI and mixed SI/CI sources remain independent");
   }
  }
 }else if(test==7 || test==8){
  Load("ci",test==8?"\"hit\":{\"overlay\":\"ci_icon\"}":CiMedia);
  Load("si",test==7?"\"hit\":{\"overlay\":\"si_icon\"}":SiMedia);
  g_optSiSound=test==7;HitFeedbackSiHit(0,0,0);
  ok &= Check(applied==1 && !last.sound[0] && !last.soundExtraCount,"empty audio in the chosen source stays silent");
 }else if(test>=9 && test<=14){
  const char* names[]={"hit","kill","headshot","melee","streak_1","streak_default"};
  const char* event=names[test-9];
  for(const char* channel:{"ci","si","ff"}){
   std::string events=test>=13?"\"streak\":{\"enabled\":true,\"wrap\":0},":"";
   if(test>=11)events+="\"kill\":{\"sound\":\"base_sound\",\"priority\":1},";
   events+=std::string("\"")+event+"\":{\"sounds\":[\"pool_a\",\"pool_b\"],\"priority\":30}";
   Load(channel,events.c_str());DlcFx fx{};
   bool resolved=DlcResolve(channel,test==9?"hit":"kill",test==11,test==12,test==13?1:test==14?8:0,0,&fx);
   ok &= Check(resolved && !fx.sound[0] && fx.soundExtraCount==2 && fx.priority==30,"real parser/resolver must retain pool-only events in CI/SI/FF");
   char sound[96]{};ok &= Check(DlcPickSound(&fx,sound,sizeof(sound)) && (!strcmp(sound,"pool_a") || !strcmp(sound,"pool_b")),"pool-only events must yield their own sound");
  }
 }else if(test==15 || test==16){
  Load("ci","\"streak\":{\"enabled\":true,\"wrap\":2},\"kill\":{\"sound\":\"base\",\"priority\":1},\"streak_1\":{\"sound\":\"one\",\"priority\":20},\"streak_default\":{\"sound\":\"overflow\",\"priority\":10},\"headshot\":{\"sound\":\"hs\",\"priority\":30},\"melee\":{\"sound\":\"knife\",\"priority\":20}");
  DlcFx fx{};
  if(test==15){
   DlcResolve("ci","kill",false,false,1,0,&fx);ok &= Check(!strcmp(fx.sound,"one"),"exact streak slot retained");
   DlcResolve("ci","kill",false,false,2,0,&fx);ok &= Check(!strcmp(fx.sound,"overflow"),"same-pack streak default retained");
   DlcResolve("ci","kill",false,false,3,0,&fx);ok &= Check(!strcmp(fx.sound,"one"),"streak wrap retained");
  }else {
   DlcResolve("ci","kill",true,false,1,0,&fx);ok &= Check(!strcmp(fx.sound,"hs"),"higher-priority headshot overrides streak");
   DlcResolve("ci","kill",false,true,1,1,&fx);ok &= Check(!strcmp(fx.sound,"one"),"equal-priority melee must not override streak");
  }
 }else if(test==17){
  Load("fx","\"skeet\":{\"particle\":\"\",\"sound\":\"\"}");DlcFx fx{};
  ok &= Check(DlcResolveNamed("fx","skeet",&fx) && fx.used && !fx.particle[0],"explicit empty named particle remains an intentional override");
 }else if(test==21){
  for(const char* channel:{"ci","si","ff"}){
   Load(channel,"\"hit\":{\"sounds\":[\"pool_a\",\"pool_b\"]}");ClearSink();
   if(!strcmp(channel,"ci"))HitFeedbackCi("hit",true,false,false,0,0,0);
   else if(!strcmp(channel,"si"))HitFeedbackSiHit(0,0,0);
   else HitFeedbackFf(1,0,0,0);
   ok &= Check(applied==1 && !last.sound[0] && last.soundExtraCount==2,"pool-only media reaches the real CI/SI/FF entry points");
  }
 }else if(test==22){
  Load("si",SiMedia);DlcSetSelected("ci","off");DlcSetSelected("ff","off");
  HitFeedbackCi("hit",true,false,false,0,0,0);HitFeedbackFf(1,0,0,0);
  ok &= Check(!applied && !splats,"disabled CI and FF channels do not borrow SI media");
 }else if(test==23){
  Load("si","\"streak\":{\"enabled\":true,\"wrap\":0},\"streak_1\":{\"overlay\":\"first_kill\",\"priority\":10},\"streak_2\":{\"sound\":\"silent_selection\",\"priority\":30}");
  DlcSetSelected("ci","off");g_optSiSound=false;
  FeedbackSiKill((void*)1);FeedbackSiKill((void*)1);
  ok &= Check(applied==1 && !strcmp(last.overlay,"first_kill") && last.priority==10 && g_siStreak==2,"empty composed kills must not be published while their streak still advances");
 }else if(test==24){
  Load("si","\"streak\":{\"enabled\":true,\"wrap\":0},\"streak_1\":{\"overlay\":\"first_kill\",\"priority\":10},\"streak_2\":{\"sounds\":[\"si_unused\"],\"priority\":30}");
  Load("ci","\"kill\":{\"sound\":\"ci_played\",\"priority\":9}");g_optSiSound=false;
  FeedbackSiKill((void*)1);ok &= Check(applied==1 && last.priority==10,"real visual media retains its event priority");
  FeedbackSiKill((void*)1);
  ok &= Check(applied==2 && !last.overlay[0] && !last.particle[0] && !strcmp(last.sound,"ci_played") && last.priority==9,"sound-only composition uses actual audio priority rather than discarded visual-event audio");
 }else if(test==25){
  Load("ci","\"hit\":{\"sounds\":[\"ci_unused\"],\"priority\":30}");
  Load("si","\"hit\":{\"sound\":\"si_played\",\"priority\":9}");g_optSiVisual=false;
  HitFeedbackSiHit(0,0,0);
  ok &= Check(applied==1 && !last.overlay[0] && !last.particle[0] && !strcmp(last.sound,"si_played") && last.priority==9,"reversed explicit sources also use actual audio priority when no visual remains");
 }else if(test==19){
  Load("ci",CiMedia);Load("si",SiMedia);hitEnabled=false;HitFeedbackSiHit(0,0,0);
  ok &= Check(!applied && !splats,"hit mode still gates SI hits");
 }else if(test==26){
  Load("ci","\"kill\":{\"sound\":\"kill\",\"priority\":10},\"grenade\":{\"sound\":\"blast\",\"priority\":120},\"headshot\":{\"sound\":\"hs\",\"priority\":100}");
  g_feedbackStreakWindowSec=0;
  eventBlast=true;
  localAttacker=false;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(!applied && !g_ciStreak,"remote blasts do not credit or play");
  localAttacker=true;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(applied==1 && g_ciStreak==1 && !strcmp(last.sound,"blast"),"CI blast plays once and increments once");
  eventHeadshot=true;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(applied==2 && g_ciStreak==2 && !strcmp(last.sound,"hs"),"CI headshot retains its existing route");
  eventHeadshot=false;eventBlast=false;eventDamageType=64;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(applied==3 && !strcmp(last.sound,"kill"),"CI requires its own blast field");
 }else if(test==27){
  Load("ci","\"grenade\":{\"sound\":\"ci_blast\",\"priority\":120}");
  Load("si","\"kill\":{\"sound\":\"si_kill\",\"priority\":10},\"grenade\":{\"overlay\":\"si_blast\",\"priority\":120}");
  g_feedbackStreakWindowSec=0;g_optSiSound=false;
  eventDamageType=64|8;
  HitFeedbackOnKill((void*)1,true);
  ok &= Check(applied==1 && g_siStreak==1 && !strcmp(last.overlay,"si_blast") && !strcmp(last.sound,"ci_blast"),
   "SI blast uses bitmask, one streak and explicit visual/audio sources");
  g_optSiSound=true;eventBlast=true;eventDamageType=8;
  HitFeedbackOnKill((void*)1,true);
  ok &= Check(applied==2 && !strcmp(last.sound,"si_kill"),"SI requires DMG_BLAST in type");
 }else if(test==28){
  Load("ci","\"kill\":{\"sound\":\"base\",\"priority\":10},\"grenade\":{\"sound\":\"same\",\"priority\":10}");
  DlcFx fx{};
  ok &= Check(DlcResolve("ci","grenade",false,false,0,0,&fx) && !strcmp(fx.sound,"base"),"ties preserve the ordinary effect");
  Load("ci","\"kill\":{\"sound\":\"base\",\"priority\":10},\"grenade\":{}");
  ok &= Check(DlcResolve("ci","grenade",false,false,0,0,&fx) && !strcmp(fx.sound,"base"),"empty grenade preserves the ordinary effect");
  Load("ci","\"kill\":{\"sound\":\"base\",\"priority\":10}");
  ok &= Check(DlcResolve("ci","grenade",false,false,0,0,&fx) && !strcmp(fx.sound,"base"),"old styles preserve the ordinary effect");
  Load("ci","\"streak\":{\"enabled\":true},\"streak_1\":{\"sound\":\"one\",\"priority\":10},\"grenade\":{\"sounds\":[\"blast_a\",\"blast_b\"],\"priority\":120}");
  ok &= Check(DlcResolve("ci","grenade",false,false,1,0,&fx) && fx.soundExtraCount==2 && fx.priority==120,
   "grenade can override a streak and use an audio pool");
  ok &= Check(DlcFindStyle("ci")->namedCount==0,"grenade uses no named-event slot");
 }else if(test==29){
  Load("ci","\"grenade\":{\"particle\":\"blast\",\"particles\":[\"blast\",\"spark\"]}");
  PtWarmBuildSelected();
  ok &= Check(g_ptWarmCount==2 && !strcmp(g_ptWarmName[0],"blast") && !strcmp(g_ptWarmName[1],"spark"),
   "grenade particles join the bounded, deduplicated warmup queue");
 }else if(test==30){
  std::string json=R"("kill":{"overlay":"fallback","overlay_step_ms":1000,"overlay_sequence":[)";
  for(int i=1;i<=91;++i){
   if(i>1)json+=",";
   json+=std::string("\"frame_")+std::to_string(i)+"\"";
  }
  json+="]}";
  Load("ci",json.c_str());
  DlcFx fx{};
  ok &= Check(DlcResolve("ci","kill",false,false,0,0,&fx) && fx.OverlayFrameCount()==90,
    "the parser keeps the first 90 overlay paths");
  ok &= Check(StartFeedbackOverlay(&fx,200,1000) && lastCommand=="r_screenoverlay frame_1"
    && g_overlaySequenceStepMs==55 && g_overlayClearAt==5950,"sequence takes precedence and fits five seconds");
  Load("ci",R"("kill":{"overlay":"new_pack"})");
  fx={}; // Playback retains the original sequence across a catalog change.
  PumpFeedbackOverlaySequence(1330);
  ok &= Check(commandCount==2 && lastCommand=="r_screenoverlay frame_7","low FPS skips obsolete frames");
  PumpFeedbackOverlaySequence(5895);
  ok &= Check(commandCount==3 && lastCommand=="r_screenoverlay frame_90","the last frame is playable");
 }else if(test==31){
  Load("ci",R"("hit":{"sound":"body"},"hit_head":{"sound":"head_hit"},"headshot":{"sound":"head_kill"},"streak":{"enabled":true},"streak_1":{"sound":"streak"})");
  DlcFx fx{};
  ok &= Check(DlcResolve("ci","hit_head",false,false,1,0,&fx) && !strcmp(fx.sound,"head_hit"),"head hit resolves separately");
  HitFeedbackCi("hit_head",true,false,false,0,0,0);
  ok &= Check(applied==1 && g_ciStreak==0 && !strcmp(last.sound,"head_hit"),"CI head hit does not advance the streak");
  Load("ci",R"("hit":{"sound":"body"},"hit_head":{})");
  ok &= Check(DlcResolve("ci","hit_head",false,false,0,0,&fx) && !strcmp(fx.sound,"body"),"empty head media uses hit");
  Load("ff",R"("hit":{"sound":"ff_hit"},"hit_head":{"sound":"ignored"})");
  ok &= Check(!DlcFindStyle("ff")->hitHead.used && DlcFindStyle("ff")->namedCount==0,"hit_head reserved outside CI/SI");
 }else if(test==32){
  InitializeCriticalSection(&g_fxHpCs);
  Load("ci",R"("hit":{"sound":"ci_body"},"hit_head":{"sound":"ci_head"})");
  Load("si",R"("hit":{"overlay":"si_body","sound":"si_body"},"hit_head":{"overlay":"si_head","sound":"si_head"})");
  g_optSiSound=false;g_lastLocalGunImpactAt=fixtureNow;
  HitFeedbackSiHit(0,0,0,12);
  ok &= Check(traceCalls==0 && !strcmp(last.overlay,"si_body") && !strcmp(last.sound,"ci_body"),"off preserves SI hit with no trace");
  g_optHitHead=true;
  HitFeedbackSiHit(0,0,0,9);
  ok &= Check(traceCalls==1 && !strcmp(last.overlay,"si_body"),"SI head hit requires a matching victim");
  HitFeedbackSiHit(0,0,0,12);
  ok &= Check(traceCalls==1 && !strcmp(last.overlay,"si_head") && !strcmp(last.sound,"ci_head"),"one trace and explicit media sources");
  HitFeedbackSiHit(0,0,0,12);
  ok &= Check(traceCalls==1 && !strcmp(last.overlay,"si_body"),"head trace consumed once");
  fixtureNow+=50;g_lastLocalGunImpactAt=fixtureNow;g_ciTraceImpactAt=fixtureNow;g_pendingCiImpactScan=true;
  HitFeedbackSiHit(0,0,0,12);
  ok &= Check(traceCalls==2 && !strcmp(last.overlay,"si_head") && !g_pendingCiImpactScan,"shared CI trace reused for SI");
  fixtureNow+=50;g_lastLocalGunImpactAt=fixtureNow;g_ciTraceImpactAt=fixtureNow-1;g_pendingCiImpactScan=true;
  HitFeedbackSiHit(0,0,0,12);
  ok &= Check(traceCalls==3 && !strcmp(last.overlay,"si_body"),"a different pending CI impact has priority over an optional SI ray");
  fixtureNow+=50;g_lastLocalGunImpactAt=fixtureNow;Load("si",SiMedia);g_optSiSound=true;
  HitFeedbackSiHit(0,0,0,12);
  ok &= Check(traceCalls==3 && !strcmp(last.sound,"si_sound"),"no eligible head media, no extra ray");
  DeleteCriticalSection(&g_fxHpCs);
 }else if(test==33){
  Load("ci",R"("hit":{"particle":"ci_body"},"hit_head":{"particle":"ci_head"},"grenade":{"particle":"ci_blast"},"streak":{"enabled":false},"streak_1":{"particle":"ci_unused"})");
  Load("si",R"("hit":{"particle":"si_body"},"streak":{"enabled":true},"streak_1":{"particle":"si_streak"})");
  Load("ff",R"("hit":{"particle":"ff_hit"},"kill":{"particle":"ff_kill"},"headshot":{"particle":"ff_unused"})");
  Load("fx",R"("skeet":{"particle":"custom","particles":["custom","extra"]},"crown":{"particle":"","sound":"sound_only"},"unused":{"particle":"fx_unused"})");
  g_optIcon=false;PrecacheSelectedParticles("levelinit");
  ok &= Check(warmed.empty(),"all particle-producing features off makes zero engine precache calls");
  g_optKillFx=true;PrecacheSelectedParticles("menu-selection");
  ok &= Check(warmed.size()==9 && Warmed("custom") && Warmed("extra") && Warmed("level")
       && !Warmed("skeet") && !Warmed("crown") && !Warmed("fx_unused") && !Warmed("si_body"),
       "named override, explicit no-particle override, and reachable builtins work with icon off");
  g_optIcon=true;g_optSiVisual=false;g_optFf=false;g_optKillFx=false;warmed.clear();
  PrecacheSelectedParticles("menu-icon");
  ok &= Check(warmed.size()==2 && Warmed("ci_body") && Warmed("ci_blast"),
       "CI inherited visuals remain; no SI audio-only, FF, head hit or disabled streak warmup");
  g_optFf=true;g_optSiVisual=true;g_optHitHead=true;warmed.clear();
  PrecacheSelectedParticles("menu-options");
  ok &= Check(warmed.size()==7 && Warmed("ci_head") && Warmed("si_body") && Warmed("si_streak")
       && Warmed("ff_hit") && Warmed("ff_kill") && !Warmed("ff_unused"),
       "live option enable makes every newly reachable particle eligible");
  warmed.clear();PrecacheSelectedParticles("levelinit");
  ok &= Check(warmed.size()==7,"next map repeats the real precache, not a process-level cache");
 }else if(test==34){
  Load("ci",CiMedia);
  Load("ci",R"("kill":{"sound":"voice","overlay":"unused","priority":20},"headshot":{"overlay":"silent","priority":50})","voice");
  DlcSetSoundSelected("ci","voice");
  HitFeedbackCi("headshot",false,false,false,0,0,0);
  ok &= Check(applied==1 && !strcmp(last.sound,"voice") && !strcmp(last.overlay,"ci_icon") && last.priority==9,
    "voice changes only audio and visual-only voice candidates cannot mask audible ones");
  ClearSink();HitFeedbackCi("hit",false,false,false,0,0,0);
  ok &= Check(applied==1 && !strcmp(last.sound,"ci_sound"),"nonlethal hit still uses the normal pack");
 }else if(test==35){
  Load("si",SiMedia);
  Load("ci",CiMedia);
  Load("si",R"("streak":{"enabled":true},"streak_1":{"sound":"one"},"streak_2":{"sound":"two"})","voice");
  DlcSetSoundSelected("si","voice");
  Fire(true);ok &= Check(!strcmp(last.sound,"one") && !strcmp(last.overlay,"si_icon"),"SI voice has an independent streak");
  fixtureNow+=100;Fire(true);ok &= Check(!strcmp(last.sound,"two"),"visual pack without streak does not cap the voice streak");
  DlcSetSoundSelected("si","missing");Fire(true);ok &= Check(!strcmp(last.sound,"si_sound"),"missing voice follows the normal sound of the same channel");
  DlcSetSoundSelected("si","voice");g_optSiSound=false;Fire(true);
  ok &= Check(!strcmp(last.sound,"ci_sound"),"explicit CI source does not use the SI voice");
  DlcSetSelected("si","off");ClearSink();Fire(true);ok &= Check(!applied,"voice cannot re-enable an off channel");
 }else if(test==36){
  Load("ci",CiMedia);
  Load("ci",R"("grenade":{"sound":"alt_grenade","overlay":"unused"})","voice");
  DlcSetSoundSelected("ci","voice");
  HitFeedbackPreviewFx("ci",true);
  ok &= Check(previewSound=="alt_grenade" && applied==0,"voice preview auditions the selected pack's audio only, even for a grenade-only pack");
  HitFeedbackPreviewFx("ci",false);
  ok &= Check(applied==1 && !strcmp(last.overlay,"ci_icon") && !last.sound[0],"visual preview uses the base pack without audio");
  DlcSetSoundSelected("ci","off");previewSound.clear();HitFeedbackPreviewFx("ci",true);
  ok &= Check(previewSound.empty(),"muted voice never previews the fallback");
  ClearSink();HitFeedbackCi("kill",false,false,false,0,0,0);
  ok &= Check(applied==1 && !strcmp(last.overlay,"ci_icon") && !last.sound[0],"muted voice still allows kill visuals");
  ClearSink();HitFeedbackCi("hit",false,false,false,0,0,0);
  ok &= Check(applied==1 && !strcmp(last.sound,"ci_sound"),"voice off must not silence nonlethal feedback");
 }else if(test==37){
  Load("ci",CiMedia);Load("si",SiMedia);
  g_optSiSound=false;DlcSetSoundSelected("ci","off");
  Fire(true);ok &= Check(applied==1 && !strcmp(last.overlay,"si_icon") && !last.sound[0],
      "SI using CI sound also honors CI kill-voice mute");
  ClearSink();Fire(false);ok &= Check(applied==1 && !strcmp(last.sound,"ci_sound"),"borrowed nonlethal sound is unchanged");
 }else if(test==38){
  DlcSetSoundSelected("ci","off");DlcSetSoundSelected("si","selected_si");
  FILE* config=tmpfile();if(!config)return 2;
  SkeetoSettingsSnapshot snapshot;
  HitFeedbackSaveKillVoiceSelection(snapshot);
  if(!snapshot.Valid() || fwrite(snapshot.Data(),1,snapshot.Size(),config)!=snapshot.Size())return 2;
  rewind(config);
  DlcSetSoundSelected("ci","follow");DlcSetSoundSelected("si","follow");
  char key[48]{},value[48]{};
  while(fscanf(config," %47[^=]=%47s",key,value)==2) HitFeedbackLoadKillVoiceSelection(key,value);
  fclose(config);
  ok &= Check(!strcmp(DlcGetSoundSelected("ci"),"off") &&
       !strcmp(DlcGetSoundSelected("si"),"selected_si"),"picker mute and independent pack ID survive settings save/reload");
 }else if(test==39){
  Load("ci",CiMedia);Load("si",SiMedia);
  Load("ci",R"("kill":{"sound":"ci_only"})","ci_voice");
  Load("si",R"("kill":{"sound":"si_only"})","si_voice");
  g_feedbackPickerRole=1;FeedbackPickerCollect();
  ok &= Check(g_feedbackPickerCount==4 && g_feedbackPickerItems[0]==-2 && g_feedbackPickerItems[1]==-1
      && !strcmp(g_cat.styles[g_feedbackPickerItems[2]]->id,"ci_voice")
      && !strcmp(g_cat.styles[g_feedbackPickerItems[3]]->id,"ci"),"CI lists only CI audio, dedicated voice first");
  g_feedbackPickerRole=3;FeedbackPickerCollect();
  ok &= Check(g_feedbackPickerCount==4 && !strcmp(g_cat.styles[g_feedbackPickerItems[2]]->id,"si_voice")
      && !strcmp(g_cat.styles[g_feedbackPickerItems[3]]->id,"si"),"SI lists only SI audio");
 }else if(test==40){
  Load("ci",CiMedia);Load("si",SiMedia);
  Load("si",R"("kill":{"sound":"si_alt"})","voice");DlcSetSoundSelected("si","voice");
  g_feedbackPickerPreview=1;FeedbackPickerPreviewPump();
  ok &= Check(applied==1 && !strcmp(last.overlay,"ci_icon") && previewSound.empty(),"button 1 dispatches CI visuals only");
  g_feedbackPickerPreview=2;FeedbackPickerPreviewPump();
  ok &= Check(applied==1 && previewSound=="ci_sound","button 2 dispatches CI voice");
  g_feedbackPickerPreview=3;FeedbackPickerPreviewPump();
  ok &= Check(applied==2 && !strcmp(last.overlay,"si_icon") && previewSound=="ci_sound","button 3 dispatches SI visuals only");
  g_feedbackPickerPreview=4;FeedbackPickerPreviewPump();
  ok &= Check(applied==2 && previewSound=="si_alt","button 4 dispatches selected SI voice");
  g_menuParked=true;g_feedbackPickerPreview=4;previewSound.clear();FeedbackPickerPreviewPump();
  ok &= Check(previewSound.empty() && !g_feedbackPickerPreview,"parked menu discards pending preview");
 }else if(test==41){
  Load("ci",R"("throw_molotov":{"sound":"base_molly"})");
  Load("ci",R"("throw_pipe":{"sound":"custom_pipe"})","throw_ci");
  Load("si",R"("throw_pipe":{"sound":"wrong_si"})","throw_si");
  DlcFx fx{};
  ok &= Check(DlcResolveKillVoiceNamed("ci","throw_molotov",&fx) && !strcmp(fx.sound,"base_molly"),"follow uses the CI picture pack");
  DlcSetSoundSelected("ci","throw_ci");
  ok &= Check(DlcResolveKillVoiceNamed("ci","throw_pipe",&fx) && !strcmp(fx.sound,"custom_pipe"),"explicit voice supplies its own named throw sound");
  ok &= Check(!DlcResolveKillVoiceNamed("ci","throw_molotov",&fx) && !fx.used,"missing named event does not override vanilla");
  DlcSetSoundSelected("ci","throw_si");
  ok &= Check(!DlcResolveKillVoiceNamed("ci","throw_pipe",&fx),"wrong channel cannot replace local speech");
  DlcSetSoundSelected("ci","off");
  ok &= Check(!DlcResolveKillVoiceNamed("ci","throw_molotov",&fx),"voice off never falls through to the picture pack");
 }else if(test==42){
  for(int i=0;i<22;++i){
   const std::string id="ci"+std::to_string(i);
   Load("ci",CiMedia,id.c_str());
  }
  FeedbackPickerCollect();
  ok &= Check(FeedbackPickerPageCount()==3,"three pages for CI icons");
  FeedbackPickerKey(VK_LEFT);
  ok &= Check(g_menuSub==0 && g_feedbackPickerRole==0,"left stops at first page");
  FeedbackPickerKey(VK_RIGHT);FeedbackPickerKey(VK_RIGHT);FeedbackPickerKey(VK_RIGHT);
  ok &= Check(g_menuSub==2 && g_feedbackPickerRole==0,"right pages without changing role or passing the end");
  FeedbackPickerKey(VK_LEFT);
  ok &= Check(g_menuSub==1 && g_feedbackPickerRole==0,"left returns to previous page");
  g_feedbackPickerPreview=1;
  FeedbackPickerKey(VK_DOWN);
  ok &= Check(g_menuSub==0 && g_feedbackPickerRole==1 && !g_feedbackPickerPreview,"down changes role and resets page and preview");
  FeedbackPickerKey(VK_UP);FeedbackPickerKey(VK_UP);
  ok &= Check(g_menuSub==0 && g_feedbackPickerRole==3,"up changes role and wraps");
  FeedbackPickerKey(VK_RIGHT);
  ok &= Check(g_menuSub==0 && g_feedbackPickerRole==3,"right does nothing on a single page");
  FeedbackPickerKey('F');
  FeedbackPickerKey(VK_DOWN);
  ok &= Check(g_feedbackPickerText!=0 && g_feedbackPickerRole==3,"search owns keys while open");
  g_feedbackPickerText=0;
  FeedbackPickerKey(VK_DOWN);
  ok &= Check(g_menuSub==0 && g_feedbackPickerRole==0,"down wraps to first role");
 }else if(test==43){
  Load("ci",CiMedia);Load("si",SiMedia);
  Load("si",R"("kill":{"sound":"si_only"})","si_voice");
  DlcSetSoundSelected("si","si_voice");
  DlcSetSelected("si","off");
  wchar_t label[96]{};
  FeedbackPickerChoiceLabel(2,label,_countof(label));
  ok &= Check(!wcscmp(label,L"channel disabled"),"disabled SI hides icon selection");
  FeedbackPickerChoiceLabel(3,label,_countof(label));
  ok &= Check(!wcscmp(label,L"channel disabled"),"disabled SI hides explicit kill voice");
  g_optSiSound=false;
  FeedbackPickerChoiceLabel(3,label,_countof(label));
  ok &= Check(!wcscmp(label,L"channel disabled"),"disabled SI hides borrowed kill voice");
  DlcSetSelected("ci","");
  FeedbackPickerChoiceLabel(1,label,_countof(label));
  ok &= Check(!wcscmp(label,L"channel disabled"),"empty CI selection disables its kill voice summary");
  DlcSetSelected("si","si");g_optSiSound=true;
  FeedbackPickerChoiceLabel(3,label,_countof(label));
  ok &= Check(!wcscmp(label,L"fixture") && !strcmp(DlcGetSoundSelected("si"),"si_voice"),
              "re-enabling SI reveals the saved voice without a rewrite");
 }else if(test==44){
  // Visual: the first knife keeps the knife badge and later knives use melee-streak
  // badges. Those follow the dedicated consecutive-knife count, not the shared
  // kill streak, so a gun kill resets them back to the first knife.
  Load("ci","\"streak\":{\"enabled\":true,\"wrap\":0},\"kill\":{\"overlay\":\"kill_base\",\"priority\":10},"
   "\"streak_1\":{\"overlay\":\"s1\",\"priority\":10},\"streak_2\":{\"overlay\":\"s2\",\"priority\":10},\"streak_3\":{\"overlay\":\"s3\",\"priority\":10},"
   "\"melee\":{\"overlay\":\"knife\",\"sound\":\"knife_s\",\"priority\":110},\"melee_streak_2\":{\"overlay\":\"ms2\",\"priority\":110},\"melee_streak_3\":{\"overlay\":\"ms3\",\"priority\":110}");
  DlcFx fx{};
  DlcResolve("ci","kill",false,true,1,1,&fx);ok &= Check(!strcmp(fx.overlay,"knife"),"first melee kill keeps the knife badge");
  DlcResolve("ci","kill",false,true,2,2,&fx);ok &= Check(!strcmp(fx.overlay,"ms2"),"second melee kill uses the melee-streak badge");
  DlcResolve("ci","kill",false,true,3,3,&fx);ok &= Check(!strcmp(fx.overlay,"ms3"),"third melee kill uses its melee-streak badge");
  DlcResolve("ci","kill",false,true,2,1,&fx);ok &= Check(!strcmp(fx.overlay,"knife"),"gun kill then one knife keeps the knife badge");
  DlcResolve("ci","kill",false,false,2,0,&fx);ok &= Check(!strcmp(fx.overlay,"s2"),"non-melee kills keep the ordinary streak badge");
  ok &= Check(DlcFindStyle("ci")->namedCount==0,"melee-streak keys are reserved, not named events");
  // A pack that only defines melee slots (no ordinary streak_N) still reaches a double kill.
  Load("ci","\"melee\":{\"overlay\":\"knife\",\"sound\":\"knife_s\",\"priority\":110},\"melee_streak_2\":{\"overlay\":\"ms2\",\"sound\":\"ms2_s\",\"priority\":110}");
  DlcResolve("ci","kill",false,true,2,2,&fx);ok &= Check(!strcmp(fx.overlay,"ms2"),"melee-only pack reaches the double-kill badge");
  // Missing concrete slot falls back to melee default, then the knife badge.
  Load("ci","\"streak\":{\"enabled\":true},\"melee\":{\"overlay\":\"knife\",\"sound\":\"knife_s\",\"priority\":110},\"melee_streak_default\":{\"overlay\":\"msdef\",\"sound\":\"msdef_s\",\"priority\":110}");
  DlcResolve("ci","kill",false,true,2,2,&fx);ok &= Check(!strcmp(fx.overlay,"msdef"),"missing melee-streak slot falls back to its default");
  Load("ci","\"streak\":{\"enabled\":true},\"melee\":{\"overlay\":\"knife\",\"sound\":\"knife_s\",\"priority\":110}");
  DlcResolve("ci","kill",false,true,2,2,&fx);ok &= Check(!strcmp(fx.overlay,"knife"),"no melee-streak slots fall back to the knife badge");
  // Sound-only voice selection: a visual-only slot must not stop the chain; keep
  // walking to the default voice, then the original knife sound.
  Load("ci","\"melee\":{\"overlay\":\"knife\",\"sound\":\"knife_s\",\"priority\":110},"
   "\"melee_streak_2\":{\"overlay\":\"ms2\",\"priority\":110},"
   "\"melee_streak_default\":{\"overlay\":\"msdef\",\"sound\":\"msdef_s\",\"priority\":110}");
  DlcResolveForStyle(DlcFindStyle("ci"),"kill",false,true,2,2,&fx,true);ok &= Check(!strcmp(fx.sound,"msdef_s"),"visual-only slot falls through to the default voice");
  Load("ci","\"melee\":{\"overlay\":\"knife\",\"sound\":\"knife_s\",\"priority\":110},\"melee_streak_2\":{\"overlay\":\"ms2\",\"priority\":110}");
  DlcResolveForStyle(DlcFindStyle("ci"),"kill",false,true,2,2,&fx,true);ok &= Check(!strcmp(fx.sound,"knife_s"),"no default voice falls through to the knife sound");
  // Real event flow through HitFeedbackCi: a non-killing hit must not break the
  // knife streak, so the next knife kill still reaches the double-kill badge.
  Load("ci","\"hit\":{\"overlay\":\"body\",\"sound\":\"body_s\",\"priority\":9},"
   "\"melee\":{\"overlay\":\"knife\",\"sound\":\"knife_s\",\"priority\":110},"
   "\"melee_streak_2\":{\"overlay\":\"ms2\",\"sound\":\"ms2_s\",\"priority\":110}");
  ClearSink();
  HitFeedbackCi("kill",false,true,false,0,0,0);ok &= Check(!strcmp(last.overlay,"knife"),"event flow: first knife kill uses the knife badge");
  HitFeedbackCi("hit",false,false,false,0,0,0);ok &= Check(!strcmp(last.overlay,"body"),"event flow: a non-killing hit resolves without resetting the knife streak");
  HitFeedbackCi("kill",false,true,false,0,0,0);ok &= Check(!strcmp(last.overlay,"ms2"),"event flow: the next knife kill after a hit still reaches the double-kill badge");
 }else if(test==45){
  Load("ci",R"("kill":{"overlay":"gun","priority":10},"melee":{"overlay":"knife","priority":110},"melee_streak_2":{"overlay":"ms2","priority":110},"melee_streak_default":{"overlay":"msdef","priority":110})");
  const char* expected[]={"knife","ms2","msdef","msdef"};
  for(const char* badge:expected){
   HitFeedbackCi("kill",false,true,false,0,0,0);
   ok &= Check(!strcmp(last.overlay,badge),"timed melee tiers must reach and stay on the default after the last exact slot");
   fixtureNow+=100;
  }
  HitFeedbackCi("kill",false,false,false,0,0,0);
  HitFeedbackCi("kill",false,true,false,0,0,0);
  ok &= Check(!strcmp(last.overlay,"knife"),"gun kill resets melee count");
  fixtureNow+=3000;
  HitFeedbackCi("kill",false,true,false,0,0,0);
  ok &= Check(!strcmp(last.overlay,"knife"),"time window still resets melee count");
  Load("fx",R"("melee_streak_custom":{"sound":"custom_fx"})");
  ok &= Check(DlcFindNamedFx(DlcFindStyle("fx"),"melee_streak_custom")!=nullptr,"new exact keys must not swallow legacy named events");
 }else if(test==46){
  Load("ci",R"("hit":{"overlay":"hit"},"kill":{"overlay":"gun","priority":10},"headshot":{"overlay":"head","priority":100},"melee":{"overlay":"knife","priority":110},"melee_streak_2":{"overlay":"double","priority":110},"melee_streak_default":{"overlay":"multi","priority":110})");
  eventMelee=true;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciMeleeStreak==1 && !strcmp(last.overlay,"knife"),"event: first melee kill counts");
  eventHeadshot=true;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciMeleeStreak==2 && !strcmp(last.overlay,"double"),"event: melee headshot advances the melee tier");
  HitFeedbackCi("hit",false,false,false,0,0,0);
  eventHeadshot=false;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciMeleeStreak==3 && !strcmp(last.overlay,"multi"),"event: nonlethal hit keeps the mixed melee streak");
  eventMelee=false;eventHeadshot=true;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciMeleeStreak==0 && !strcmp(last.overlay,"head"),"event: firearm headshot still resets melee count");
  eventMelee=true;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciMeleeStreak==1 && !strcmp(last.overlay,"head"),"first melee headshot keeps the legacy headshot presentation");
  fixtureNow+=3000;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciMeleeStreak==1,"event: expiry resets melee headshots");
 }else if(test==47){
  // Old JSON has no optional tiers. A higher-priority ordinary knife effect
  // must not newly enter the CI headshot route, even for a real melee weapon.
  Load("ci",R"("streak":{"enabled":true,"wrap":0},"streak_1":{"overlay":"streak","sound":"streak_s","priority":10},"headshot":{"overlay":"head","sound":"head_s","priority":100},"melee":{"overlay":"knife","sound":"knife_s","priority":110})");
  eventMelee=true;eventHeadshot=true;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciMeleeStreak==1 && !strcmp(last.overlay,"head") && !strcmp(last.sound,"head_s"),"legacy CI melee headshot keeps headshot media despite higher knife priority");
  Load("ci",R"("streak":{"enabled":true,"wrap":0},"streak_1":{"overlay":"streak","sound":"streak_s","priority":100},"headshot":{"overlay":"head","sound":"head_s","priority":100},"melee":{"overlay":"knife","sound":"knife_s","priority":110})");
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(!strcmp(last.overlay,"streak") && !strcmp(last.sound,"streak_s"),"legacy equal priorities still retain the ordinary streak");
 }else if(test==48){
  Load("ci",R"("hit":{"overlay":"hit"},"headshot":{"overlay":"head","sound":"base_head","priority":100},"melee":{"overlay":"knife","priority":110})");
  Load("ci",R"("headshot":{"sound":"voice_head","priority":100},"melee":{"sound":"voice_knife","priority":110},"melee_streak_2":{"overlay":"voice_visual_only","priority":120},"melee_streak_default":{"sound":"voice_multi","priority":110})","voice");
  DlcSetSoundSelected("ci","voice");
  eventMelee=true;eventHeadshot=true;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciVoiceStreak.meleeCount==1 && !strcmp(last.overlay,"head") && !strcmp(last.sound,"voice_head"),"independent voice keeps first headshot presentation");
  HitFeedbackCi("hit",false,false,false,0,0,0);
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciVoiceStreak.meleeCount==2 && !strcmp(last.overlay,"head") && !strcmp(last.sound,"voice_multi"),"voice advances independently of a visual pack without tiers and skips a silent exact tier");
  eventMelee=false;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciVoiceStreak.meleeCount==0 && !strcmp(last.sound,"voice_head"),"firearm headshot resets independent melee voice");
  eventMelee=true;
  HitFeedbackOnKill((void*)1,false);
  fixtureNow+=3000;
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(g_ciVoiceStreak.meleeCount==1 && !strcmp(last.sound,"voice_head"),"expiry resets independent melee headshot voice");
  DlcSetSoundSelected("ci","off");
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(!last.sound[0] && !last.soundExtraCount,"explicit voice off remains silent");
 }else if(test==49){
  Load("ci",R"("headshot":{"overlay":"head","sound":"base_head","priority":100},"melee":{"overlay":"knife","sound":"base_knife","priority":110})");
  Load("ci",R"("headshot":{"sound":"voice_head","priority":100},"melee":{"sound":"voice_knife","priority":110})","voice");
  DlcSetSoundSelected("ci","voice");
  eventMelee=true;eventHeadshot=true;
  HitFeedbackOnKill((void*)1,false);HitFeedbackOnKill((void*)1,false);
  ok &= Check(!strcmp(last.overlay,"head") && !strcmp(last.sound,"voice_head"),"legacy independent voice retains the CI headshot route");
  DlcSetSoundSelected("ci","follow");
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(!strcmp(last.sound,"base_head"),"follow retains base headshot audio");
  Load("ci",R"("hit":{"sound":"hit_only"})","missing_kill_voice");
  DlcSetSoundSelected("ci","missing_kill_voice");
  HitFeedbackOnKill((void*)1,false);
  ok &= Check(!strcmp(last.sound,"base_head"),"missing independent kill media retains base headshot audio");
  Load("si",R"("headshot":{"overlay":"si_head","priority":100},"melee":{"overlay":"si_knife","priority":110})");
  HitFeedbackOnKill((void*)1,true);
  ok &= Check(!strcmp(last.overlay,"si_knife") && g_siMeleeStreak==1,"SI retains its existing melee versus headshot priority");
 }else return 2;
 return ok?0:1;
}
'''


def main(source_path=None):
    core = CORE
    style = (core / 'clientux/combat/skeeto_style.cpp').read_text(encoding='utf-8-sig')
    proxy = (source_path or locate('skeeto_hit_feedback.cpp')).read_text(encoding='utf-8-sig')
    parser = style[style.index('static const char* SkipWs('):style.index('static bool LooksLikeStyleJsonName(')]
    style_functions = '\n'.join(block(style, p) for p in [
        r'^unsigned DlcCatalogGeneration\(', r'^static void AddStyleFromJson\(const char\* json\) \{', r'^const DlcStyle\* DlcFindStyle\(',
        r'^void DlcSetSelected\(', r'^const char\* DlcGetSelected\(', r'^static void Consider\(', r'^static bool FxMediaPresent\(',
        r'^void DlcSetSoundSelected\(', r'^const char\* DlcGetSoundSelected\(', r'^bool DlcResolveForStyle\(', r'^bool DlcResolve\(', r'^const DlcFx\* DlcFindNamedFx\(', r'^bool DlcResolveNamed\(', r'^bool DlcResolveKillVoiceNamed\(', r'^const char\* DlcPickSound\(',
    ])
    timing = locate('skeeto_hit_feedback_runtime_externs.h').read_text(encoding='utf-8-sig')
    runtime = proxy[proxy.index('std::optional<DWORD> g_lastHitFeedbackAt;'):proxy.index('// Stamp impact events')]
    runtime += block(timing, r'^__forceinline bool HitFeedbackThrottled\(') + '\n'
    runtime += '\n'.join(block(proxy, r'^(?:static )?(?:void|bool|int) '+name+r'\([^;]*?\) \{') for name in [
        'StartFeedbackOverlay', 'PumpFeedbackOverlaySequence', 'CiChannelOn', 'SiChannelOn', 'AssembleSiFx', 'HitFeedbackCi', 'HitFeedbackFf',
        'FeedbackStreakMax', 'FeedbackAdvanceStreak', 'FeedbackMeleeStreakMax', 'FeedbackAdvanceMeleeStreak', 'FeedbackResolveKill', 'PickFeedbackPreviewMedia', 'HitFeedbackPreviewFx', 'HeadHitMediaEnabled', 'MatchSiHeadImpact', 'HitFeedbackSiHit', 'FeedbackSiKill', 'HitFeedbackOnKill',
    ])
    precache = (core / 'clientux/system/skeeto_catalog_precache.cpp').read_text(encoding='utf-8-sig')
    for function in ('PtWarmEnqueue', 'PtWarmEnqueueFx', 'PtWarmEnqueueCombatStyle',
                     'PtWarmBuildSelected', 'PrecacheSelectedParticles'):
        runtime += '\n' + block(precache, r'^(?:static )?void ' + function + r'\(')
    picker = (core / 'menu/pages/skeeto_feedback_picker.cpp').read_text(encoding='utf-8-sig')
    for function in ('FeedbackPickerChannel', 'FeedbackPickerVoice', 'FeedbackPickerHasVisual',
                     'FeedbackPickerHasVoice', 'FeedbackPickerMatches', 'FeedbackPickerCollect', 'FeedbackPickerEditing', 'FeedbackPickerPageCount',
                     'FeedbackPickerKey', 'FeedbackPickerPreviewPump', 'FeedbackPickerChoiceLabel'):
        runtime += '\n' + block(picker, r'^(?:const char\*|bool|void|int) ' + function + r'\(')
    settings = (core / 'settings/skeeto_hit_feedback_settings.cpp').read_text(encoding='utf-8-sig')
    for function in ('HitFeedbackSaveKillVoiceSelection', 'HitFeedbackLoadKillVoiceSelection'):
        runtime += '\n' + block(settings, r'^static void ' + function + r'\(')
    with tempfile.TemporaryDirectory(prefix='skeeto-feedback-sources-') as directory:
        work = Path(directory)
        signature = """
#include <type_traits>
static_assert(std::is_same_v<decltype(&HitFeedbackSiHit),
                            void(*)(float, float, float, int, int)>);
"""
        cpp = write_cpp(work / 'fixture.cpp', PREFIX + parser + style_functions + PROVIDERS + runtime + signature + CASES)
        exe = work / 'fixture.exe'
        compile_cpp([cpp], exe, flags=('/MT', *CPP17, '/W3', '/WX'), includes=[core])
        failed = []
        for case in range(50):
            result = run_fixture(exe, case, timeout=10)
            print(f'case {case}: {"PASS" if result.returncode == 0 else "FAIL"}', flush=True)
            if result.returncode:
                failed.append(case)
                print(result.stdout + result.stderr, flush=True)
        assert not failed, f'failed cases: {failed}'
    print('PASS: real parser/resolver, disabled SI, strict sources, pool-only media and intentional same-pack priorities')


if __name__ == '__main__':
    main()
