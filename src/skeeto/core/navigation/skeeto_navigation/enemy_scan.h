#pragma once
// Minimap enemy markers. Game/Paint thread only; included by skeeto_navigation.cpp.
// Only entities the client currently holds (non-dormant) are shown.
namespace enemy_scan {
using minimap::EnemyKind;
constexpr int Slice=256;
constexpr float CommonRange=800.f,CommonHeight=200.f;

struct Target {
    int slot;
    minimap::Enemy marker;
    float distance;
};
static Target tracked[minimap::MaxEnemies];
static int count, cursor;
static unsigned lastScan;
static bool more;

static void Reset(){
    count=cursor=0;
    lastScan=0;
    more=false;
}
static bool DiscoveryDue(unsigned now){return more&&now-lastScan>=25u;}
// Survivors in PvE only; mutations and unknown modes stay hidden.
static bool Allowed(){
    // Never fall back to the default cvar string when a live mutation is unknown.
    char mode[32];
    return CvarReadNativeText(CvarFind("mp_gamemode"),mode,sizeof mode)&&
        (!_stricmp(mode,"coop")||!_stricmp(mode,"realism")||!_stricmp(mode,"survival"));
}
static ClientClass* ActiveClass(int index){
    auto network=VCall<void*(__thiscall*)(void*,int)>(entities,0)(entities,index);
    if(!MethodOK(network,1)||!MethodOK(network,7)||VCall<bool(__thiscall*)(void*)>(network,7)(network))return nullptr;
    auto* cls=VCall<ClientClass*(__thiscall*)(void*)>(network,1)(network);
    return Readable(cls,sizeof *cls)&&cls->name?cls:nullptr;
}
static bool Origin(void* entity,ClientClass* cls,Vec& p){
    return ReadProperty(entity,cls,"m_vecOrigin",p)&&Finite(p.x)&&Finite(p.y)&&Finite(p.z);
}
// Only fetch an entity after its network class qualifies. No pointers or
// positions from a previous scan are trusted when a slot is reused.
static bool Read(int index,bool player,const minimap::View& view,Target& target){
    auto* cls=ActiveClass(index);
    if(!cls)return false;
    bool witch=false;
    if(!player){
        char name[12];
        if(!skmem::CopyCStr(name,sizeof name,cls->name))return false;
        witch=Same(name,"Witch");
        if(!witch&&!Same(name,"Infected"))return false;
    }
    auto* entity=VCall<void*(__thiscall*)(void*,int)>(entities,3)(entities,index);
    if(!entity)return false;
    EnemyKind kind;
    if(player){
        int team=0,zombie=0;
        unsigned char life=1,ghost=0;
        if(!ReadProperty(entity,cls,"m_iTeamNum",team)||team!=3||
           !ReadProperty(entity,cls,"m_lifeState",life)||life!=0||
           !ReadProperty(entity,cls,"m_isGhost",ghost)||ghost||
           !ReadProperty(entity,cls,"m_zombieClass",zombie))return false;
        if(zombie!=8&&(zombie<1||zombie>6))return false;
        kind=zombie==8?EnemyKind::Tank:EnemyKind::Special;
    }else{
        unsigned char ragdoll=0;
        unsigned short solid=0;
        if(!ReadProperty(entity,cls,"m_bClientSideRagdoll",ragdoll)||ragdoll)return false;
        if(ReadProperty(entity,cls,"m_usSolidFlags",solid)&&(solid&4))return false;
        kind=witch?EnemyKind::Witch:EnemyKind::Common;
    }
    Vec p;
    if(!Origin(entity,cls,p))return false;
    const auto delta=p-view.player;
    const float distance=delta.x*delta.x+delta.y*delta.y;
    if(kind==EnemyKind::Common){
        if(distance>CommonRange*CommonRange||nav::Abs(delta.z)>CommonHeight)return false;
        bool edge=false;
        minimap::TeamPoint(view,p,&edge);
        if(edge)return false;
    }
    target={index,{p,kind},distance};
    return true;
}

static bool HigherPriority(const Target& a,const Target& b){
    const auto rank=[](EnemyKind kind){
        return kind==EnemyKind::Common?2:kind==EnemyKind::Witch?1:0;
    };
    const int x=rank(a.marker.kind),y=rank(b.marker.kind);
    if(x!=y)return x<y;
    return a.distance!=b.distance?a.distance<b.distance:a.slot<b.slot;
}

// Rolling discovery is independent of the player's map refresh rate. Each
// slice is visible immediately. Keep existing targets outside it only after
// re-reading them, so a despawn never has to wait for a complete sweep.
static void Tick(unsigned now,const minimap::View& view,int maxClients){
    if(!Allowed()){Reset();return;}
    if(cursor&&now-lastScan<25u)return;
    lastScan=now;
    const int highest=Limit(EntHighestIndex(),maxClients,2047);
    if(cursor<=maxClients||cursor>highest)cursor=maxClients+1;
    const int end=(std::min)(cursor+Slice,highest+1);
    Target candidates[64+Slice+minimap::MaxEnemies];
    int n=0;
    for(int i=1;i<=maxClients;++i)
        if(Read(i,true,view,candidates[n]))++n;
    for(int i=0;i<count;++i){
        const int slot=tracked[i].slot;
        if(slot<=maxClients||slot>highest||(slot>=cursor&&slot<end))continue;
        if(Read(slot,false,view,candidates[n]))++n;
    }
    for(int i=cursor;i<end;++i)
        if(Read(i,false,view,candidates[n]))++n;
    cursor=end;
    more=end<=highest;
    count=(std::min)(n,minimap::MaxEnemies);
    if(n>count)std::nth_element(candidates,candidates+count,candidates+n,HigherPriority);
    // Stable order for Scene::Matches. Draw commons first and bosses on top.
    std::sort(candidates,candidates+count,[](const Target& a,const Target& b){
        if(a.marker.kind!=b.marker.kind)return a.marker.kind<b.marker.kind;
        return a.slot<b.slot;
    });
    for(int i=0;i<count;++i)tracked[i]=candidates[i];
}
static void Collect(minimap::Scene& scene){
    scene.enemyCount=count;
    for(int i=0;i<count;++i)scene.enemies[i]=tracked[i].marker;
}
}
