// Offline minimap benchmark: compiles the real navigation adapter, drives the
// production Pump/Paint path against stubbed engine, entity, filesystem and
// Surface interfaces, and reports cost plus a digest of everything drawn.
// Usage: bench_minimap <time|digest> [file.nav ...]
#define _CRT_SECURE_NO_WARNINGS
#include <Windows.h>
#include <intrin.h>
#include <cstdio>
#include <cstdlib>
#include <algorithm>
#include <new>
#include <vector>

static DWORD g_clock=100000;
static bool g_frozenTimer=false; // digest mode: time budgets never expire, so output is deterministic
static DWORD WINAPI BenchTick(){return g_clock;}
static BOOL WINAPI BenchCounter(LARGE_INTEGER* v){if(g_frozenTimer){v->QuadPart=1;return TRUE;}return QueryPerformanceCounter(v);}
static unsigned long long g_heapCalls,g_heapBytes,g_newCalls;
static LPVOID BenchHeapAlloc(HANDLE h,DWORD f,SIZE_T n){++g_heapCalls;g_heapBytes+=n;return HeapAlloc(h,f,n);}
static LPVOID BenchHeapReAlloc(HANDLE h,DWORD f,LPVOID p,SIZE_T n){++g_heapCalls;g_heapBytes+=n;return HeapReAlloc(h,f,p,n);}
void* operator new(size_t n){++g_newCalls;void* p=std::malloc(n?n:1);if(!p)std::abort();return p;}
void operator delete(void* p)noexcept{std::free(p);}
void operator delete(void* p,size_t)noexcept{std::free(p);}
#define GetTickCount BenchTick
#define QueryPerformanceCounter BenchCounter
#define HeapAlloc BenchHeapAlloc
#define HeapReAlloc BenchHeapReAlloc
#include "navigation/skeeto_navigation.cpp"
#undef QueryPerformanceCounter
#undef HeapAlloc
#undef HeapReAlloc

// ---- capture ---------------------------------------------------------------
static unsigned long long g_digest=1469598103934665603ull;
static unsigned long long g_drawCalls,g_stateCalls,g_uploads,g_uploadBytes;
static bool g_hashing;
static void HashBytes(const void* p,size_t n){
    if(!g_hashing)return;
    auto b=static_cast<const unsigned char*>(p);
    for(size_t i=0;i<n;++i){g_digest^=b[i];g_digest*=1099511628211ull;}
}
template<class... A>static void Record(int slot,A... args){
    const int values[]={slot,static_cast<int>(args)...};HashBytes(values,sizeof values);
}

// ---- host symbols ----------------------------------------------------------
int LaserRoundModelKey(){return -1;}
int g_hudNudgeStep=1;
void* g_engine=nullptr;void* g_entlist=nullptr;
std::atomic<unsigned> g_campaignMapEpoch{0};
void Log(const char*,...){}
int SurfTextWFont(unsigned long,const wchar_t* t){int n=0;while(t[n])++n;return n*8;}
void* EntGet(int){return nullptr;}
void* EntNetworkable(int){return nullptr;}
void* EntFromHandle(int){return nullptr;}
static int g_highest=0;
int EntHighestIndex(){return g_highest;}
void* CvarFind(const char*){return nullptr;}
bool CvarReadNativeText(void*,char*,size_t){return false;}
int EngLocal(){return 1;}
bool EngInGame(){return true;}
bool ListenCampaignFlowPercent(int*){return false;}
void SurfColor(int,int,int,int){}
void SurfFill(int,int,int,int){}
void SurfTextAt(unsigned long,int,int,COLORREF,const wchar_t*){}
void SurfDrawTextured(int,int,int,int,int){}
bool SurfDrawTexturedUv(int a,int b,int c,int d,int id,float s0,float t0,float s1,float t1){
    ++g_drawCalls;Record(1000,a,b,c,d,id);const float uv[]={s0,t0,s1,t1};HashBytes(uv,sizeof uv);return true;
}
bool SkeetoNavUploadRgba(int id,const unsigned char* data,int width,int height){
    // Only the displayed square of the map texture is defined; the padding is never sampled.
    ++g_uploads;g_uploadBytes+=unsigned(width)*height*4u;Record(1001,id,width,height);
    const bool map=data==reinterpret_cast<const unsigned char*>(mapDisplay.rgba);
    const int side=map?mapDisplay.side:width,rows=map?mapDisplay.side:height;
    for(int y=0;y<rows;++y)HashBytes(data+size_t(y)*width*4,size_t(side)*4);
    return true;
}
bool SkeetoNavTraceLine(const float*,const float*,unsigned,void*,void*,unsigned){return false;}

// ---- Surface ----------------------------------------------------------------
static int g_screenW=1920,g_screenH=1080,g_textureNext=1,g_fontNext=1;
#define SELF void*,void*
static void __fastcall S11(SELF,int r,int g,int b,int a){++g_stateCalls;Record(11,r,g,b,a);}
static void __fastcall S12(SELF,int a,int b,int c,int d){++g_drawCalls;Record(12,a,b,c,d);}
static void __fastcall S15(SELF,int a,int b,int c,int d){++g_drawCalls;Record(15,a,b,c,d);}
static void __fastcall S17(SELF,unsigned f){++g_stateCalls;Record(17,f);}
static void __fastcall S19(SELF,int r,int g,int b,int a){++g_stateCalls;Record(19,r,g,b,a);}
static void __fastcall S20(SELF,int x,int y){++g_stateCalls;Record(20,x,y);}
static void __fastcall S22(SELF,const WCHAR* t,int n,int type){++g_drawCalls;Record(22,n,type);HashBytes(t,size_t(n)*sizeof(WCHAR));}
static void __fastcall S24(SELF){++g_stateCalls;Record(24);}
static void __fastcall S29(SELF,int id){++g_stateCalls;Record(29,id);}
static void __fastcall S31(SELF,int a,int b,int c,int d){++g_drawCalls;Record(31,a,b,c,d);}
static bool __fastcall S32(SELF,int id){++g_stateCalls;return id>0;}
static bool __fastcall S33(SELF,int){return true;}
static int __fastcall S34(SELF,bool){return g_textureNext++;}
static unsigned __fastcall S63(SELF){return g_fontNext++;}
static bool __fastcall S64(SELF,unsigned,const char*,int,int,int,int,int,int,int){return true;}
static void* g_surfaceTable[128];static void** g_surfaceObject=g_surfaceTable;

// ---- engine -----------------------------------------------------------------
static Vec g_player;static float g_yaw;static char g_level[128]="maps/bench.bsp";
static void __fastcall E5(SELF,int& w,int& h){w=g_screenW;h=g_screenH;}
static bool __fastcall E11(SELF){return false;}
static int __fastcall E12(SELF){return 1;}
static void __fastcall E19(SELF,Vec& a){a={0,g_yaw,0};}
static int __fastcall E21(SELF){return 8;}
static const char* __fastcall E52(SELF){return g_level;}
static void* g_engineTable[64];static void** g_engineObject=g_engineTable;

// ---- entities ---------------------------------------------------------------
struct FakeEntity {
    void** networkMethods;nav::ClientClass* cls;bool present;
    int team;unsigned char life;Vec origin;unsigned owner,weaponOwner;int effects;short model;int weaponId;
};
static FakeEntity g_entities[512];
static nav::ClientClass* __fastcall N1(void* self,void*){return reinterpret_cast<FakeEntity*>(self)->cls;}
static bool __fastcall N7(SELF){return false;}
static void* g_networkTable[8];
static void* __fastcall L0(SELF,int i){return i>0&&i<512&&g_entities[i].present?&g_entities[i]:nullptr;}
static void* __fastcall L3(SELF,int i){return i>0&&i<512&&g_entities[i].present?&g_entities[i]:nullptr;}
static void* g_listTable[8];static void** g_listObject=g_listTable;

// ---- filesystem ---------------------------------------------------------------
static std::vector<unsigned char> g_nav;static size_t g_navAt;
static int __fastcall F0(SELF,void* to,int n,void*){
    const size_t left=g_nav.size()-g_navAt,take=left<size_t(n)?left:size_t(n);
    memcpy(to,g_nav.data()+g_navAt,take);g_navAt+=take;return int(take);
}
static void* __fastcall F2(SELF,const char* name,const char*,const char*){
    const size_t n=std::strlen(name);if(g_nav.empty()||n<4||std::strcmp(name+n-4,".nav"))return nullptr;g_navAt=0;return &g_nav;
}
static void __fastcall F3(SELF,void*){}
static unsigned __fastcall F7(SELF,void*){return unsigned(g_nav.size());}
static void* g_fileTable[8];static void** g_fileObject=g_fileTable;

static nav::RecvProp g_props[8];static nav::RecvTable g_table{g_props,8};
static nav::ClientClass g_playerClass{},g_itemClasses[6]{};
static void SetupFakes(){
    auto put=[](void** table,int slot,auto fn){table[slot]=reinterpret_cast<void*>(fn);};
    put(g_surfaceTable,11,S11);put(g_surfaceTable,12,S12);put(g_surfaceTable,15,S15);put(g_surfaceTable,17,S17);
    put(g_surfaceTable,19,S19);put(g_surfaceTable,20,S20);put(g_surfaceTable,22,S22);put(g_surfaceTable,24,S24);
    put(g_surfaceTable,29,S29);put(g_surfaceTable,31,S31);put(g_surfaceTable,32,S32);put(g_surfaceTable,33,S33);
    put(g_surfaceTable,34,S34);put(g_surfaceTable,63,S63);put(g_surfaceTable,64,S64);
    put(g_engineTable,5,E5);put(g_engineTable,11,E11);put(g_engineTable,12,E12);put(g_engineTable,19,E19);
    put(g_engineTable,21,E21);put(g_engineTable,52,E52);
    put(g_networkTable,1,N1);put(g_networkTable,7,N7);
    put(g_listTable,0,L0);put(g_listTable,3,L3);
    put(g_fileTable,0,F0);put(g_fileTable,2,F2);put(g_fileTable,3,F3);put(g_fileTable,7,F7);
    const char* names[8]={"m_iTeamNum","m_lifeState","m_vecOrigin","m_hOwnerEntity","m_fEffects","m_nModelIndex","m_hOwner","m_weaponID"};
    const int offsets[8]={offsetof(FakeEntity,team),offsetof(FakeEntity,life),offsetof(FakeEntity,origin),offsetof(FakeEntity,owner),
        offsetof(FakeEntity,effects),offsetof(FakeEntity,model),offsetof(FakeEntity,weaponOwner),offsetof(FakeEntity,weaponId)};
    for(int i=0;i<8;++i){g_props[i].name=names[i];g_props[i].offset=offsets[i];}
    g_playerClass.name="CTerrorPlayer";g_playerClass.table=&g_table;
    const char* classes[6]={"CFirstAidKit","CPainPills","CMolotov","CPipeBomb","CVomitJar","CAmmoSpawn"};
    for(int i=0;i<6;++i){g_itemClasses[i].name=classes[i];g_itemClasses[i].table=&g_table;}
}

// ---- synthetic maps: walkable corridors with gaps and two height levels ---------
static void SyntheticMesh(int side){
    mesh.Clear();
    const unsigned total=unsigned(side)*side;
    mesh.areas=(nav::Area*)::HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,total*sizeof(nav::Area));
    std::vector<int> index(total,-1);unsigned n=0;
    auto open=[](int x,int y){return x%4==0||y%5==0||((x*7+y*13)%11)<5;};
    for(int y=0;y<side;++y)for(int x=0;x<side;++x){
        if(!open(x,y))continue;
        auto& a=mesh.areas[n];a.id=n+1;a.x1=x*100.f;a.y1=y*100.f;a.x2=a.x1+100;a.y2=a.y1+100;
        const float h=float((x/6+y/7)%3)*24.f;a.z1=h;a.z2=h+(x%3==0?12.f:0.f);a.zNE=h;a.zSW=a.z2;
        index[y*side+x]=int(n++);
    }
    mesh.count=n;mesh.ReserveEdges(n*4);
    for(int y=0;y<side;++y)for(int x=0;x<side;++x){
        const int at=index[y*side+x];if(at<0)continue;
        auto& a=mesh.areas[at];a.firstEdge=mesh.edgeCount;
        const int dx[4]={0,1,0,-1},dy[4]={-1,0,1,0};
        for(int d=0;d<4;++d){const int nx=x+dx[d],ny=y+dy[d];
            if(nx>=0&&ny>=0&&nx<side&&ny<side&&index[ny*side+nx]>=0)mesh.edges[mesh.edgeCount++]=unsigned(index[ny*side+nx]);
            a.dirEnd[d]=mesh.edgeCount-a.firstEdge;}
        a.edgeCount=mesh.edgeCount-a.firstEdge;
    }
    mesh.areas[n-1].spawn=guidance::Checkpoint;mesh.areas[0].spawn=guidance::PlayerStart;
    mesh.error=nullptr;
}

// ---- scripted walk ---------------------------------------------------------------
static std::vector<Vec> g_walk;
static void BuildWalk(){
    // Breadth-first tree from a central area; follow the branch to its deepest leaf and back.
    g_walk.clear();
    unsigned start=mesh.count/2;
    for(unsigned i=mesh.count/2;i<mesh.count;++i)if(mesh.areas[i].edgeCount>1){start=i;break;}
    std::vector<unsigned> parent(mesh.count,nav::Invalid),queue{start};parent[start]=start;
    for(size_t at=0;at<queue.size();++at){const auto& a=mesh.areas[queue[at]];
        for(unsigned e=0;e<a.edgeCount;++e){const unsigned to=mesh.edges[a.firstEdge+e];
            if(to<mesh.count&&parent[to]==nav::Invalid&&guidance::Passable(a,mesh.areas[to])){parent[to]=queue[at];queue.push_back(to);}}}
    for(unsigned i=queue.back();;i=parent[i]){g_walk.push_back(guidance::Center(mesh.areas[i]));if(i==start)break;}
    std::reverse(g_walk.begin(),g_walk.end());
}
static Vec WalkAt(float distance){
    float total=0;for(size_t i=1;i<g_walk.size();++i)total+=guidance::Length(g_walk[i]-g_walk[i-1]);
    if(total<1)return g_walk[0];
    distance=std::fmod(distance,2*total);if(distance>total)distance=2*total-distance;
    for(size_t i=1;i<g_walk.size();++i){const Vec d=g_walk[i]-g_walk[i-1];const float n=guidance::Length(d);
        if(distance<=n&&n>0)return g_walk[i-1]+d*(distance/n);distance-=n;}
    return g_walk.back();
}

struct Scenario {const char* name;int screenH,size,fps,items,style,shape,navigation,moving;};
struct Timing {std::vector<double> frames;double pump=0,paint=0;};
static double Ms(long long ticks){LARGE_INTEGER f;QueryPerformanceFrequency(&f);return ticks*1000.0/f.QuadPart;}
static long long Now(){LARGE_INTEGER v;QueryPerformanceCounter(&v);return v.QuadPart;}

static void Entities(Vec player){
    for(int i=1;i<512;++i){g_entities[i].present=false;}
    for(int i=1;i<=4;++i){auto& e=g_entities[i];e={};e.networkMethods=g_networkTable;e.cls=&g_playerClass;e.present=true;e.team=2;
        e.origin=i==1?player:player+Vec{90.f*i,-70.f*(i-2),0};}
    g_highest=300;
    for(int i=9;i<=300;++i){auto& e=g_entities[i];e={};e.networkMethods=g_networkTable;e.present=true;e.cls=&g_itemClasses[i%6];
        e.owner=~0u;e.weaponOwner=~0u;e.model=40;
        const Vec p=g_walk[(size_t(i)*37)%g_walk.size()];e.origin=p+Vec{float(i%7)*11,float(i%5)*13,0};}
}

static void Configure(const Scenario& s){
    g_screenH=s.screenH;g_screenW=s.screenH*16/9;
    settings=controls::Settings{};settings.enabled=1;settings.size=s.size;settings.refreshFps=s.fps;settings.items=s.items;
    settings.style=s.style;settings.shape=s.shape;settings.navigation=s.navigation;settings.worldNavigation=0;
    skeeto_nav::InvalidateFonts();
}

// One full interval: map load (or mesh install), cache builds, `seconds` of play, map change cleanup.
static void Run(const Scenario& s,bool synthetic,int syntheticSide,int seconds,Timing& timing,double& loadMs,unsigned& areas){
    ResetSession();supplyradar::ReleaseArtwork();
    Configure(s);
    engine=&g_engineObject;surface=&g_surfaceObject;entities=&g_listObject;filesystem=&g_fileObject;
    g_engine=engine;g_entlist=entities;ready=true;itemScanAvailable=true;modelInfo=nullptr;
    g_yaw=0;g_clock+=100000;
    for(int i=1;i<512;++i)g_entities[i].present=false;
    const long long loadStart=Now();
    if(synthetic){
        SyntheticMesh(syntheticSide);inSession=true;std::strcpy(mapName,"maps/bench");lastMapCheck=g_clock;++meshSerial;    }else{
        for(int i=0;i<100000&&!(inSession&&mesh.count&&!navFile&&!parser.phase);++i){g_clock+=60;skeeto_nav::Pump(true,false,false);}
    }
    for(int i=0;i<100000&&mesh.count&&!mesh.grid.ready&&!mesh.grid.failed;++i)mesh.grid.Step(mesh.areas,mesh.count,512);
    loadMs=Ms(Now()-loadStart);areas=mesh.count;
    if(!mesh.count){std::printf("mesh load failed for %s\n",s.name);std::exit(2);}
    BuildWalk();
    const int frames=seconds*144;
    float travelled=0;
    for(int frame=0;frame<frames;++frame){
        g_clock+=7;
        if(s.moving){travelled+=220.f*.007f;g_yaw=std::fmod(frame*.45f+35.f*std::sin(frame*.031f),360.f)-180.f;}
        g_player=WalkAt(travelled);
        Entities(g_player);
        const long long a=Now();
        skeeto_nav::Pump(true,false,false);
        const long long b=Now();
        skeeto_nav::Paint(true,false,false);
        const long long c=Now();
        timing.pump+=Ms(b-a);timing.paint+=Ms(c-b);timing.frames.push_back(Ms(c-a));
    }
}

int main(int argc,char** argv){
    if(argc<2){std::puts("usage: bench_minimap <time|digest> [file.nav ...]");return 2;}
    const bool digest=!std::strcmp(argv[1],"digest");
    g_frozenTimer=digest;g_hashing=digest;
    // One pinned high-priority core keeps run-to-run frequency noise down.
    SetProcessAffinityMask(GetCurrentProcess(),1<<2);SetPriorityClass(GetCurrentProcess(),HIGH_PRIORITY_CLASS);
    SetupFakes();
    const Scenario scenarios[]={
        {"1080p default 10Hz",1080,300,10,0,2,0,0,1},
        {"1080p items+route 10Hz",1080,300,10,1,2,0,1,1},
        {"1440p items+route 10Hz",1440,300,10,1,2,0,1,1},
        {"1440p items+route 60Hz",1440,300,60,1,2,0,1,1},
        {"2160p items+route 10Hz",2160,300,10,1,2,0,1,1},
        {"1440p classic square 30Hz",1440,300,30,0,0,1,0,1},
        {"1440p tactical 30Hz",1440,300,30,0,1,0,0,1},
        {"1440p bloom 30Hz",1440,300,30,0,3,0,0,1},
        {"1440p idle player 60Hz",1440,300,60,1,2,0,1,0},
    };
    struct Map {const char* name;const char* path;int side;};
    std::vector<Map> maps;
    for(int i=2;i<argc;++i){const char* slash=std::strrchr(argv[i],'\\');maps.push_back({slash?slash+1:argv[i],argv[i],0});}
    if(maps.empty())maps={{"synthetic-small",nullptr,30},{"synthetic-medium",nullptr,80},{"synthetic-large",nullptr,160}};
    for(const auto& map:maps){
        g_nav.clear();
        if(map.path){
            FILE* f=std::fopen(map.path,"rb");if(!f){std::printf("cannot open %s\n",map.path);return 2;}
            std::fseek(f,0,SEEK_END);g_nav.resize(size_t(std::ftell(f)));std::fseek(f,0,SEEK_SET);
            if(std::fread(g_nav.data(),1,g_nav.size(),f)!=g_nav.size())return 2;std::fclose(f);
        }
        for(const auto& s:scenarios){
            g_digest=1469598103934665603ull;g_drawCalls=g_stateCalls=g_uploads=g_uploadBytes=0;g_textureNext=g_fontNext=1;
            frameCost={};itemCost={};paintCost={};uploadCost={};
            const unsigned builds=rasterBuilds;const unsigned long long heap=g_heapCalls,bytes=g_heapBytes;
            Timing timing;timing.frames.reserve(20*144);double load=0;unsigned areas=0;
            const unsigned long long newBase=g_newCalls;
            Run(s,!map.path,map.side,digest?8:20,timing,load,areas);
            const unsigned long long newUsed=g_newCalls-newBase;
            std::sort(timing.frames.begin(),timing.frames.end());
            const size_t n=timing.frames.size();
            if(digest)std::printf("%s | %s | digest=%016llx draws=%llu uploads=%llu rebuilds=%u\n",map.name,s.name,g_digest,g_drawCalls,g_uploads,rasterBuilds-builds);
            else std::printf("%s | %s | areas=%u load=%.1fms pump=%.1fms paint=%.1fms frameP50=%.3f p99=%.3f max=%.3fms compose=%u@%uus paintAvg=%uus upload=%u@%uus items=%u@%uus draws=%llu state=%llu uploads=%llu (%.0fMB) heap=%llu (%.1fMB) new=%llu\n",
                map.name,s.name,areas,load,timing.pump,timing.paint,timing.frames[n/2],timing.frames[n*99/100],timing.frames[n-1],
                frameCost.count,frameCost.Average(),paintCost.Average(),uploadCost.count,uploadCost.Average(),itemCost.count,itemCost.Average(),
                g_drawCalls,g_stateCalls,g_uploads,g_uploadBytes/1048576.0,g_heapCalls-heap,(g_heapBytes-bytes)/1048576.0,newUsed);
            std::fflush(stdout);
        }
    }
    ResetSession();supplyradar::ReleaseArtwork();supplyradar::UnloadFonts();
    return 0;
}
