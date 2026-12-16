"""Exercise the scene renderer with a fake view-effects chain and client Cvars."""
from pathlib import Path
from tempfile import TemporaryDirectory
import _fixture_paths
from test_support.harness import compile_run

FIXTURE = r"""
#include "view/skeeto_scene_view.cpp"
#include <cassert>
#include <map>
#include <string>
#include <cstring>

SceneViewSettings g_sceneView{};
bool g_optClientFullbright = false;
std::atomic_bool g_run{true};
DWORD g_paintTid = GetCurrentThreadId();
static float pawn[] = {0, 3, -2, 1};
int EngLocal(){return 1;}
void* EntGet(int i){return i==1 ? pawn : nullptr;}
bool IsExec(void*){return true;}
int CountPat(const char*,const char*,uintptr_t*,int){return 0;}
void Log(const char*,...){}
static std::map<std::string,float> values;
static int reads=0, rebuilds=0;
void* CvarFind(const char* name){++reads;return &values[name];}
bool CvarReadPair(void* p,int*,float* f){*f=*static_cast<float*>(p);return true;}
bool CvarPokePair(void* p,int,float f){*static_cast<float*>(p)=f;return true;}
void EngClientCmdUnrestricted(const char* cmd){
    float v=0;
    assert(sscanf(cmd,"r_minlightmap %f",&v)==1);
    values["r_minlightmap"]=v;
    ++rebuilds;
}
struct Native {
    void Apply(float* pos,float* angles,float amount){pos[0]+=amount;angles[2]+=amount;}
};
int main(){
    SceneViewPump(true);
    assert(!reads && !g_sceneView.steady && !g_sceneView.enabled);
    SceneViewResolve(0);
    assert(!SceneShakeAvailable());
    Native obj;
    auto fn=&Native::Apply;
    static_assert(sizeof(fn)==sizeof(original));
    memcpy(&original,&fn,sizeof(fn));
    punchOffset=4;
    playerReturn[0]=77;
    float pos[]={1,2,3}, angles[]={43,18,6};
    suppress=true;
    ApplySceneEffects(&obj,pos,angles,1,77);
    assert(angles[0]==40 && angles[1]==20 && angles[2]==5 && pos[0]==1);
    ApplySceneEffects(&obj,pos,angles,.1f,123);
    assert(pos[0]==1 && angles[2]==5 && pawn[1]==3);
    suppress=false;
    ApplySceneEffects(&obj,pos,angles,1,77);
    assert(pos[0]==2 && angles[2]==6);
    values["cl_viewbob"]=1;
    values["mat_force_tonemap_scale"]=1.5f;
    values["mat_force_tonemap_percent_target"]=-1;
    values["mat_bloom_scalefactor_scalar"]=1;
    values["r_minlightmap"]=2;
    g_sceneView.steady=true;
    g_sceneView.enabled=true;
    SceneViewPump(true);
    assert(values["cl_viewbob"]==0 && values["mat_force_tonemap_scale"]==0);
    assert(values["mat_force_tonemap_percent_target"]==55 && values["mat_bloom_scalefactor_scalar"]==.75f);
    assert(!rebuilds);
    floorLight.Set(true,8,100);
    floorLight.Set(true,10,210);
    floorLight.Set(true,10,410);
    assert(!rebuilds);
    floorLight.Set(true,10,460);
    assert(rebuilds==1 && values["r_minlightmap"]==10);
    g_sceneView.floor=10;
    g_sceneView.low=true;
    g_sceneView.steady=false;
    SceneViewPump(true);
    assert(values["mat_disable_bloom"]==1 && values["mat_exposure_center_region_x"]==.5f);
    assert(values["cl_viewbob"]==1);
    g_sceneView.steady=true;
    g_sceneView.automatic=false;
    SceneViewPump(true);
    assert(values["mat_force_tonemap_scale"]==1.25f && values["mat_force_tonemap_percent_target"]==-1);
    assert(values["mat_exposure_center_region_x"]==0);
    SceneViewPump(false);
    assert(values["mat_force_tonemap_scale"]==1.5f && values["mat_disable_bloom"]==0);
    assert(values["r_minlightmap"]==2 && values["cl_viewbob"]==1);
    const int previous=reads;
    SceneViewPump(false);
    assert(previous==reads);
    puts("PASS scene view: camera-only stabilization, adaptive/manual HDR, reduced quality, delayed lightmaps and restore");
}
"""
if __name__ == "__main__":
    with TemporaryDirectory(prefix="skeeto-scene-") as folder:
        compile_run(FIXTURE, Path(folder))
