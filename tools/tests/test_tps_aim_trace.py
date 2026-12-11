"""Run real TPS target selection against analytic scene intersections, not a target stub."""
import _fixture_paths
from pathlib import Path
from tempfile import TemporaryDirectory
from test_support.harness import CORE, CPP17, locate, require_block, compile_cpp, write_cpp, check_fixture

BOUNDARIES = r'''
#include <cassert>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <initializer_list>
#include "shared/skeeto_trace_types.h"
using DWORD=unsigned;
static unsigned now=1000, calls=0, skipCalls=0, failCall=0;
static bool badFraction=false;
static void* const pawnEntity=(void*)2;
static void* const world=(void*)1;
struct Pose { float camera[3],forward[3];unsigned at;void* pawn;bool valid; };
static Pose g_tpsAimPose;
static unsigned g_tpsAimTraces=0;
static unsigned GetTickCount(){return now;}
void* EntGet(int i){assert(i==0);return world;}
struct Box {float lo[3],hi[3];void* entity;};
static Box boxes[5];static int count=0;
static bool Trace(const float* a,const float* b,void* skip0,void* skip1,TraceResultPod* out){
 ++calls;if(calls==failCall)return false;
 *out={};out->fraction=1.f;std::memcpy(out->endpos,b,12);
 for(int n=0;n<count;++n){
  const auto& box=boxes[n];
  if(box.entity==skip0 || (skip1 && box.entity==skip1))continue;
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
 if(badFraction)out->fraction=NAN;
 return true;
}
static bool EngTraceLine(const float* a,const float* b,unsigned mask,void* skip,TraceResultPod* out){
 assert(mask==kMaskShot && skip==pawnEntity);return Trace(a,b,skip,nullptr,out);
}
bool EngTraceLineSkip2(const float* a,const float* b,unsigned mask,void* skip0,void* skip1,TraceResultPod* out){
 assert(mask==kMaskShot && skip0==pawnEntity && skip1 && skip1!=pawnEntity);++skipCalls;
 return Trace(a,b,skip0,skip1,out);
}
'''

CASES = r'''
static void Reset(){
 g_tpsAimPose={{-40,20,0},{1,0,0},1000,pawnEntity,true};
 count=1;boxes[0]={{1000,-1000,-1000},{1010,1000,1000},world};
 calls=skipCalls=failCall=0;badFraction=false;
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
 // A front-facing hit must remain the target, even at cover/teammate distance.
 for(void* entity : {world,(void*)3}) {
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
 assert(!TpsAimCenterPoint(pawnEntity,eye,point) && calls<=3); // Actual shoot origin is solid.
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
 std::puts("PASS actual TPS center-point function: camera-side cover, overlapping actor/BSP, real obstruction, bounded retries and recovery");
}
'''


def run():
    source = "\n".join(require_block(locate("skeeto_tps_aim.cpp"), p) for p in (
        r"^static bool TpsAimFinite3\(", r"^static bool TpsAimPointAheadOfEye\(",
        r"^static bool TpsAimCenterPoint\("))
    with TemporaryDirectory(prefix="skeeto-tps-trace-") as temp:
        folder = Path(temp)
        exe = folder / "fixture.exe"
        compile_cpp([write_cpp(folder / "fixture.cpp", BOUNDARIES + source + CASES)], exe, includes=[CORE], flags=(*CPP17, "/W4", "/WX"))
        check_fixture(exe)


if __name__ == "__main__":
    run()
