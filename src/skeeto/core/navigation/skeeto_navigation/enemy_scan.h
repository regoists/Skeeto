#pragma once
// Minimap enemy markers. Game/Paint thread only; included by skeeto_navigation.cpp.
// Only entities the client currently holds (non-dormant) are shown.
namespace enemy_scan {
constexpr int MaxIndex=2048,Slice=256,MaxTracked=192;
constexpr float CommonRange=800.f,CommonHeight=200.f;
static int tracked[MaxTracked],trackedCount=0,cursor=65;
static int found[MaxTracked],foundCount=0;
static void Reset(){trackedCount=foundCount=0;cursor=65;}
// Survivors in PvE only; mutations and unknown modes stay hidden.
static bool Allowed(){
    const char* mode=ReadMpGamemode();
    return mode&&(!_stricmp(mode,"coop")||!_stricmp(mode,"realism")||!_stricmp(mode,"survival"));
}
static bool Entity(int index,ClientClass*& cls,void*& entity){
    auto network=VCall<void*(__thiscall*)(void*,int)>(entities,0)(entities,index);
    if(!MethodOK(network,1)||!MethodOK(network,7)||VCall<bool(__thiscall*)(void*)>(network,7)(network))return false;
    cls=VCall<ClientClass*(__thiscall*)(void*)>(network,1)(network);
    entity=VCall<void*(__thiscall*)(void*,int)>(entities,3)(entities,index);
    return entity&&Readable(cls,sizeof *cls)&&cls->name;
}
static bool Origin(void* entity,ClientClass* cls,Vec& p){
    return ReadProperty(entity,cls,"m_vecOrigin",p)&&Finite(p.x)&&Finite(p.y)&&Finite(p.z);
}
// One slice per frame; the finished list is published when the pass wraps.
static void Discover(){
    for(int n=0;n<Slice&&cursor<MaxIndex;++n,++cursor){
        ClientClass* cls=nullptr;void* entity=nullptr;
        if(foundCount<MaxTracked&&Entity(cursor,cls,entity)&&(Same(cls->name,"Infected")||Same(cls->name,"Witch")))
            found[foundCount++]=cursor;
    }
    if(cursor<MaxIndex)return;
    for(int i=0;i<foundCount;++i)tracked[i]=found[i];
    trackedCount=foundCount;foundCount=0;cursor=65;
}
static void Collect(minimap::Scene& scene,int maxClients){
    scene.enemyCount=0;
    if(!Allowed()){Reset();return;}
    auto add=[&](Vec p,minimap::EnemyKind kind){
        if(scene.enemyCount<minimap::MaxEnemies)scene.enemies[scene.enemyCount++]={p,kind};
    };
    // Players first so a large horde cannot crowd them out.
    for(int i=1;i<=maxClients;++i){
        ClientClass* cls=nullptr;void* entity=nullptr;int team=0,zombie=0;unsigned char life=1,ghost=0;Vec p;
        if(!Entity(i,cls,entity)||!ReadProperty(entity,cls,"m_iTeamNum",team)||team!=3)continue;
        if(!ReadProperty(entity,cls,"m_lifeState",life)||life!=0)continue;
        if(ReadProperty(entity,cls,"m_isGhost",ghost)&&ghost)continue;
        if(!ReadProperty(entity,cls,"m_zombieClass",zombie)||!Origin(entity,cls,p))continue;
        add(p,zombie==8?minimap::EnemyKind::Tank:minimap::EnemyKind::Special);
    }
    Discover();
    for(int i=0;i<trackedCount;++i){
        ClientClass* cls=nullptr;void* entity=nullptr;Vec p;unsigned char ragdoll=0;unsigned short solid=0;
        if(!Entity(tracked[i],cls,entity))continue;
        const bool witch=Same(cls->name,"Witch");
        if(!witch&&!Same(cls->name,"Infected"))continue;
        if(ReadProperty(entity,cls,"m_bClientSideRagdoll",ragdoll)&&ragdoll)continue;
        if(ReadProperty(entity,cls,"m_usSolidFlags",solid)&&(solid&4))continue; // FSOLID_NOT_SOLID: corpse
        if(!Origin(entity,cls,p))continue;
        if(!witch){
            const float dx=p.x-scene.view.player.x,dy=p.y-scene.view.player.y;
            if(dx*dx+dy*dy>CommonRange*CommonRange||nav::Abs(p.z-scene.view.player.z)>CommonHeight)continue;
        }
        add(p,witch?minimap::EnemyKind::Witch:minimap::EnemyKind::Common);
    }
}
}
