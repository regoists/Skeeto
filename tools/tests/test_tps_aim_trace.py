"""Run real TPS target selection against analytic scene intersections, not a target stub."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, locate, require_block, compile_cpp, write_cpp, check_fixture

BOUNDARIES = r'''
#include <cassert>
#include <cstdint>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <initializer_list>
#include "shared/skeeto_trace_types.h"
using DWORD=unsigned;
static unsigned now=1000, calls=0, skipCalls=0, failCall=0;
static bool badFraction=false,mergedEyeHit=false;
static void* const pawnEntity=(void*)2;
static void* const world=(void*)1;
struct Pose { float camera[3],forward[3];unsigned at;void* pawn;bool valid; };
static Pose g_tpsAimPose;
static unsigned g_tpsAimTraces=0;
static unsigned GetTickCount(){return now;}
// The synthetic scene includes players, a stale player handle and a prop.
static void* const human=(void*)8;
static void* const bot=(void*)9;
static void* const prop=(void*)10;
static void* const stale=(void*)11;
static void* const reserveBot=(void*)12;
static int g_offTeam=12;
static int EntGetRefHandle(void* entity){return int(uintptr_t(entity))|0x1000;}
static void* EntGet(int i){return i==0 ? world : i==11 ? nullptr : (void*)i;}
static const char* EntNetClassName(int i){
 return i==9 || i==12 ? "SurvivorBot" : i==10 ? "CPhysicsProp" : "CTerrorPlayer";
}
static bool EntRead(void* entity,int off,int* team){
 assert(off==g_offTeam);
 *team=entity==reserveBot ? 4 : (entity==human || entity==bot || entity==prop || entity==stale) ? 2 : 3;
 return true;
}
// FILTER
struct Box {float lo[3],hi[3];void* entity;};
static Box boxes[5];static int count=0;
static bool Trace(const float* a,const float* b,void* skip0,TraceFilterSkip2* filter,TraceResultPod* out){
 ++calls;if(calls==failCall)return false;
 *out={};out->fraction=1.f;std::memcpy(out->endpos,b,12);
 for(int n=0;n<count;++n){
  const auto& box=boxes[n];
  if(box.entity==skip0 || (filter && !filter->ShouldHitEntity(box.entity,kMaskShot)))continue;
  float enter=0,exit=1;bool inside=true,hit=true;
  for(int i=0;i<3;++i){
   inside=inside && a[i]>box.lo[i] && a[i]<box.hi[i];
   const float d=b[i]-a[i];
   if(std::fabs(d)<1.e-7f){if(a[i]<box.lo[i] || a[i]>box.hi[i])hit=false;continue;}
   float t0=(box.lo[i]-a[i])/d,t1=(box.hi[i]-a[i])/d;
   if(t0>t1){float t=t0;t0=t1;t1=t;}
   if(t0>enter)enter=t0;if(t1<exit)exit=t1;
  }
  if(!hit || enter>exit || exit<0 || enter>1)continue;
  if(inside || enter<out->fraction){
   out->fraction=inside?0:enter;out->startsolid=inside;out->allsolid=inside && exit>=1;
   // Source exposes BSP exit fractions; an overlapping actor needs the skip filter.
   out->fractionleftsolid=inside && box.entity==world ? exit : 0;
   out->ent=box.entity;
   for(int i=0;i<3;++i)out->endpos[i]=a[i]+(b[i]-a[i])*out->fraction;
   if(inside)break;
  }
 }
 // ClipTraceToTrace can keep a previous startsolid flag after replacing
 // the entity in a merged trace. A filtered ray must prove the source.
 if(mergedEyeHit && !filter && out->startsolid && out->ent==human)out->ent=world;
 if(badFraction)out->fraction=NAN;
 return true;
}
static bool EngTraceLine(const float* a,const float* b,unsigned mask,void* skip,TraceResultPod* out){
 assert(mask==kMaskShot && skip==pawnEntity);return Trace(a,b,skip,nullptr,out);
}
bool EngTraceLineSkip2(const float* a,const float* b,unsigned mask,void* skip0,void* skip1,TraceResultPod* out,bool (*alsoSkip)(void*)){
 assert(mask==kMaskShot && skip0==pawnEntity && skip1!=pawnEntity);
 if(skip1)++skipCalls;
 TraceFilterSkip2 filter{};
 filter.skip0=skip0;filter.skip1=skip1;filter.alsoSkip=alsoSkip;
 return Trace(a,b,nullptr,&filter,out);
}
'''

CASES = r'''
static void Reset(){
 g_tpsAimPose={{-40,20,0},{1,0,0},1000,pawnEntity,true};
 count=1;boxes[0]={{1000,-1000,-1000},{1010,1000,1000},world};
 calls=skipCalls=failCall=0;badFraction=mergedEyeHit=false;
}
int main(){
 float eye[3]={0,0,0},point[3]{};
 Reset();assert(TpsAimCenterPoint(pawnEntity,eye,point));assert(point[0]==1000);
 assert(calls==2); // Candidate selection and the real eye-to-candidate path.
 Reset();boxes[0]={{1.5f,15,-5},{2,25,5},(void*)7};
 assert(TpsAimCenterPoint(pawnEntity,eye,point) && point[0]==1.5f); // No arbitrary close-target cutoff.
 Reset();boxes[count++]={{-20,15,-5},{-10,25,5},world};
 assert(TpsAimCenterPoint(pawnEntity,eye,point) && point[0]==1000 && calls==2);
 Reset();boxes[count++]={{-5,15,-5},{10,25,5},(void*)3};
 assert(TpsAimCenterPoint(pawnEntity,eye,point) && point[0]==1000 && calls==3 && skipCalls==1);
 Reset();boxes[count++]={{-5,15,-5},{10,25,5},world};
 assert(TpsAimCenterPoint(pawnEntity,eye,point) && point[0]==1000 && calls==3 && skipCalls==0);
 bool blocked=false;
 // Two simultaneous overlaps at the near plane. An ally must not consume
 // the escape trace needed to get out of the prop and acquire the real target.
 for(float side : {-20.f,20.f}) {
  Reset();g_tpsAimPose.camera[1]=side;
  float raw[3]{},base[3]{},aim[3]{};
  boxes[count++]={{150,side-1,-5},{155,side+1,5},(void*)7};
  assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked)&&!blocked&&point[0]==150);
  assert(TpsAimAnglesToPoint(eye,point,raw,base));
  for(void* ally : {human,bot,reserveBot}) {
   calls=skipCalls=0;count=2;
   boxes[count++]={{-5,side-4,-5},{8,side+4,5},ally};
   boxes[count++]={{-5,side-4,-5},{12,side+4,5},prop};
   boxes[count++]={{25,side-4,-5},{35,side+4,5},human};
   assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked)&&!blocked);
   assert(point[0]==150 && calls<=3 && TpsAimAnglesToPoint(eye,point,raw,aim));
   assert(!std::memcmp(base,aim,sizeof(base)));
   boxes[4]={{5,-4,-5},{10,4,5},ally};
   assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked)&&blocked);
   assert(TpsAimAnglesToPoint(eye,point,raw,aim)&&!std::memcmp(base,aim,sizeof(base)));
  }
 }
 // Alternate a clear view with both kinds of survivors crossing each shoulder.
 // Verify the actual eye angle, not only the trace or a success flag.
 for(float side : {-20.f,20.f}) {
  Reset();g_tpsAimPose.camera[1]=side;
  float raw[3]{},base[3]{},aim[3]{};
  assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && !blocked);
  assert(TpsAimAnglesToPoint(eye,point,raw,base));
  for(void* entity : {human,bot}) {
   calls=skipCalls=0;count=1;
   boxes[count++]={{5,side-5,-5},{10,side+5,5},entity};
   boxes[count++]={{14,side-5,-5},{24,side+5,5},entity==human ? bot : human};
   assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && !blocked);
   assert(calls==2 && skipCalls==0 && point[0]==1000 && point[1]==side);
   assert(TpsAimAnglesToPoint(eye,point,raw,aim) && !std::memcmp(base,aim,sizeof(base)));
   boxes[count++]={{45,side-5,-5},{50,side+5,5},(void*)7};
   assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && point[0]==45 && !blocked);
   boxes[3].entity=world;
   assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && point[0]==45 && !blocked);
  }
 }
 // An ally overlapping the origin or blocking the true shot remains a physical obstruction.
 Reset();boxes[count++]={{-5,-5,-5},{10,25,5},human};
 boxes[count++]={{-4,15,-5},{20,25,5},bot};
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && blocked && point[0]==1000 && calls==3);
 Reset();boxes[count++]={{5,15,-5},{10,25,5},human};
 boxes[count++]={{25,-4,-5},{35,4,5},bot};
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && blocked && point[0]==1000 && calls==2);
 Reset();boxes[count++]={{-5,15,-5},{10,25,5},world};
 boxes[count++]={{15,15,-5},{20,25,5},bot};
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && !blocked && point[0]==1000 && calls==3);
 // The reported end entity is not necessarily what overlapped the eyes.
 Reset();mergedEyeHit=true;boxes[count++]={{-4,-4,-4},{4,4,4},human};
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked)&&blocked&&point[0]==1000&&calls==3);
 boxes[count++]={{-5,-4,-4},{4,4,4},world};
 assert(!TpsAimCenterPoint(pawnEntity,eye,point)); // Real solid behind the overlap.
 // A failed origin check cannot publish a point. Both rays may need recovery.
 Reset();boxes[count++]={{-5,15,-5},{10,25,5},prop};
 boxes[count++]={{-4,-4,-4},{4,4,4},human};failCall=4;
 point[0]=-5;
 assert(!TpsAimCenterPoint(pawnEntity,eye,point)&&point[0]==-5&&calls==4);
 calls=0;failCall=0;
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked)&&blocked&&point[0]==1000&&calls==4);
 // Real cover, infected, props and unverified entities must stay in the camera ray.
 for(void* entity : {world,(void*)3,prop,stale}) {
  Reset();boxes[count++]={{5,15,-5},{10,25,5},entity};
  assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked));
  assert(point[0]==5 && !blocked && calls==2 && skipCalls==0);
 }
 // Mirror the shoulder offset: eye-only obstacles must still block the shot.
 for(float side : {-20.f,20.f}) {
  Reset();g_tpsAimPose.camera[1]=side;
  boxes[count++]={{50,-4,-5},{60,4,5},(void*)3};
  assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked));
  assert(blocked && point[0]==1000 && point[1]==side && calls==2 && skipCalls==0);
 }
 // Recover immediately when the teammate leaves the actual eye ray.
 count=1;calls=0;
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && !blocked && calls==2);
 // Target-selection overlap recovery must not suppress that same actor on the eye ray.
 Reset();boxes[count++]={{-5,0.5f,-5},{50,25,5},(void*)3};
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked));
 assert(blocked && point[0]==1000 && calls==3 && skipCalls==1);
 Reset();boxes[count++]={{50,-4,-5},{60,4,5},(void*)3};
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && blocked && point[0]==1000 && calls==2);
 Reset();boxes[count++]={{50,-4,-5},{60,4,5},world};
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && blocked && point[0]==1000);
 Reset();boxes[0].entity=(void*)7;boxes[count++]={{50,-4,-5},{60,4,5},(void*)7};
 assert(TpsAimCenterPoint(pawnEntity,eye,point,&blocked) && !blocked); // Another hitbox on the intended actor.
 Reset();boxes[count++]={{-5,-5,-5},{10,25,5},world};
 assert(!TpsAimCenterPoint(pawnEntity,eye,point) && calls==4); // Both rays start in solid and each gets at most one retry.
 Reset();boxes[count++]={{-5,15,-5},{10,25,5},(void*)3};
 boxes[count++]={{-5,15,-5},{10,25,5},(void*)4};
 assert(!TpsAimCenterPoint(pawnEntity,eye,point) && calls==2); // No unbounded skip chain.
 Reset();boxes[0]={{-100,-100,-100},{9000,100,100},world};
 assert(!TpsAimCenterPoint(pawnEntity,eye,point) && calls==1);
 for(unsigned failure=1;failure<=3;++failure){
  Reset();boxes[count++]={{-5,15,-5},{10,25,5},(void*)3};failCall=failure;
  const float untouched[3]={7,8,9};std::memcpy(point,untouched,sizeof(point));
  assert(!TpsAimCenterPoint(pawnEntity,eye,point) && calls==failure && !std::memcmp(point,untouched,sizeof(point)));
  failCall=0;calls=0;assert(TpsAimCenterPoint(pawnEntity,eye,point)); // Next usable frame recovers.
 }
 Reset();badFraction=true;assert(!TpsAimCenterPoint(pawnEntity,eye,point) && calls==1);
 Reset();g_tpsAimPose.valid=false;assert(!TpsAimCenterPoint(pawnEntity,eye,point) && calls==0);
 Reset();g_tpsAimPose.at=899;assert(!TpsAimCenterPoint(pawnEntity,eye,point) && calls==0);
 Reset();g_tpsAimPose.pawn=(void*)8;assert(!TpsAimCenterPoint(pawnEntity,eye,point) && calls==0);
 std::puts("PASS actual TPS center-point function: stable aim across survivors, real obstruction, overlapping actor/BSP and bounded recovery");
}
'''


def run():
    source = "\n".join(require_block(locate("skeeto_tps_aim.cpp"), p) for p in (
        r"^static bool TpsAimFinite3\(", r"^static bool TpsAimPointAheadOfEye\(",
        r"^static bool TpsAimTeammate\(", r"^static bool TpsAimAnglesToPoint\(",
        r"^static bool TpsAimCenterPoint\("))
    trace_filter = require_block(locate("skeeto_engine_helpers.cpp"), r"^struct TraceFilterSkip2 ") + ";"
    boundary = BOUNDARIES.replace("// FILTER", trace_filter)
    with TemporaryDirectory(prefix="skeeto-tps-trace-") as temp:
        folder = Path(temp)
        exe = folder / "fixture.exe"
        compile_cpp([write_cpp(folder / "fixture.cpp", boundary + source + CASES)], exe, includes=[CORE], flags=(*CPP17, "/W4", "/WX"))
        check_fixture(exe)


if __name__ == "__main__":
    run()
