#pragma once
#include "navigation/skeeto_navigation/nav.h"
namespace guidance {
constexpr unsigned Checkpoint=2048,Rescue=32768,PlayerStart=128,Finale=64;
inline unsigned GoalKind(unsigned flags){return flags&Rescue?Rescue:flags&Checkpoint?Checkpoint:flags&Finale?Finale:0;}
constexpr unsigned Excluded=65536|131072|262144|134217728|268435456;
constexpr unsigned Crouch=0x1,Jump=0x2,Stairs=0x1000;
constexpr unsigned MaxGoals=16,MaxRoute=2048,MaxLiftLinks=256;
constexpr unsigned Elevator=0x40000000,Closet=0x10000;
inline Vec Center(const nav::Area& a){float x=(a.x1+a.x2)*.5f,y=(a.y1+a.y2)*.5f;return{x,y,nav::Height(a,x,y)};}
inline float DistanceSq(const nav::Area& a,Vec p){Vec q{Limit(p.x,a.x1,a.x2),Limit(p.y,a.y1,a.y2),0};q.z=nav::Height(a,q.x,q.y);Vec d=q-p;return d.x*d.x+d.y*d.y+d.z*d.z*4;}
inline bool Walkable(const nav::Area& a){return !(a.flags&Excluded);}
// The original connections are stored separately by side (N/E/S/W).
// Use the overlapping interval on that side, not the average of two area boxes.
inline Vec Portal(const nav::Area& a,const nav::Area& b,unsigned dir=nav::Invalid){
    float minX=nav::Max(a.x1,b.x1),maxX=nav::Min(a.x2,b.x2);
    float minY=nav::Max(a.y1,b.y1),maxY=nav::Min(a.y2,b.y2);
    float x=(minX+maxX)*.5f,y=(minY+maxY)*.5f;
    switch(dir){
    case 0:y=a.y1;break;case 1:x=a.x2;break;case 2:y=a.y2;break;case 3:x=a.x1;break;
    }
    x=Limit(x,a.x1,a.x2);y=Limit(y,a.y1,a.y2);
    return{x,y,nav::Height(a,x,y)};
}
inline bool Passable(const nav::Area& a,const nav::Area& b,unsigned dir=nav::Invalid){
    if(!Walkable(b)||((b.flags&Jump)&&!(b.flags&Stairs)))return false;Vec p=Portal(a,b,dir);
    float dx=nav::Max(0.f,nav::Max(a.x1-b.x2,b.x1-a.x2)),dy=nav::Max(0.f,nav::Max(a.y1-b.y2,b.y1-a.y2));
    float dz=nav::Height(b,p.x,p.y)-p.z;
    return dx*dx+dy*dy<=80*80&&dz<=66&&dz>=-240;
}
enum class State {Off,NoNav,NoGoals,NoRescue,Ambiguous,InvalidGoal,Searching,Route,DirectionOnly,AtGoal,Unavailable};
struct Goal {unsigned root=0,area=0,areas=0;Vec position{};bool start=false,rescue=false,finale=false;};
struct Cost {
    unsigned unusual;double distance;
    bool Before(const Cost& b)const{
        if(unusual!=b.unusual)return unusual<b.unusual;
        return distance<b.distance;
    }
};
struct Node {unsigned parent,visit;int group;unsigned edge,heap,goalNext,rescueDepth;Cost cost;};
inline float Length(Vec d){return std::sqrt(d.Dot(d));}
inline float LinkLength(const nav::Mesh& m,unsigned from,unsigned to,unsigned ladder,unsigned down){
    Vec a=Center(m.areas[from]),b=Center(m.areas[to]);
    if(ladder>=m.ladderCount)return Length(a-b);
    const auto& l=m.ladders[ladder];
    return Length(a-(down?l.top:l.bottom))+l.length+Length(b-(down?l.bottom:l.top));
}
struct BackLink {unsigned from,next,ladder=nav::Invalid,down=0;bool unusual=false,lift=false;float distance=0;unsigned direction=nav::Invalid;float effort=0;};
struct Navigator {
    Node* nodes=nullptr;unsigned* queue=nullptr;unsigned capacity=0;
    Goal goals[MaxGoals]{};unsigned goalCount=0;bool overflow=false,prepared=false;
    unsigned route[MaxRoute]{},routeCount=0,serial=0,generation=0,head=0,tail=0,edgeCursor=0,source=nav::Invalid;
    unsigned* incoming=nullptr;BackLink* links=nullptr;unsigned linkCount=0,routeSource=nav::Invalid,searches=0;bool building=false;
    unsigned routeLadders=0,routeUnusual=0,seed=nav::Invalid;unsigned goalHead[MaxGoals]{};
    // Optional progress consumer: length is accumulated in the existing bounded
    // route walk, never by another graph search or per-area distance array.
    bool measureLength=false;float routeLength=0;unsigned lengthVisits=0,locationQueries=0;
    // Ambiguous automatic destinations share one bounded reverse search.
    static_assert(MaxGoals<=32);
    unsigned autoGroups=0,seedGroup=0;
    int selected=-1,exitGoal=-1,radioGoal=-1,flowGoal=-1;
    Vec infectedLadders[256]{};unsigned infectedCount=0;
    bool Restricted(const nav::Ladder& l)const{
        Vec mid=(l.top+l.bottom)*.5f;
        for(unsigned i=0;i<infectedCount;++i){
            Vec d=mid-infectedLadders[i];
            if(d.x*d.x+d.y*d.y<=16*16&&nav::Abs(d.z)<=32)return true;
        }
        return false;
    }
    unsigned liftAreas[MaxLiftLinks]{},liftCount=0,firstLift=nav::Invalid;
    Vec shaft[MaxLiftLinks]{};
    unsigned fallback=0,manual=0,closet=nav::Invalid;
    bool rescueStage=false;
    bool hintsRead=false,vehicleReady=false,singleSeed=false;
    unsigned rescueArea=nav::Invalid,exitArea=nav::Invalid,radioArea=nav::Invalid,flowArea=nav::Invalid,targetArea=nav::Invalid;
    Vec target{};bool targetSet=false;State state=State::Off;
    unsigned preparePhase=0,prepareAt=0,prepareEdgeAt=0;Vec prepareAnchor{},startHint{};float startHintDistance=0,startFloor=0;int startGoal=-1;bool findStart=false;float goalBest[MaxGoals]{};
    void Clear(){if(nodes)HeapFree(GetProcessHeap(),0,nodes);if(queue)HeapFree(GetProcessHeap(),0,queue);if(incoming)HeapFree(GetProcessHeap(),0,incoming);if(links)HeapFree(GetProcessHeap(),0,links);
        ResetProbe();probeTime=crossingCount=0;infectedCount=fallback=manual=liftCount=0;firstLift=closet=nav::Invalid;rescueStage=false;
        autoGroups=seedGroup=0;nodes=nullptr;queue=incoming=nullptr;links=nullptr;capacity=goalCount=routeCount=head=tail=edgeCursor=generation=linkCount=searches=routeLadders=routeUnusual=lengthVisits=locationQueries=0;routeLength=0;selected=exitGoal=radioGoal=flowGoal=-1;hintsRead=singleSeed=false;rescueArea=exitArea=radioArea=flowArea=targetArea=nav::Invalid;targetSet=false;state=State::Off;prepared=overflow=building=false;seed=nav::Invalid;preparePhase=prepareAt=prepareEdgeAt=0;source=routeSource=nav::Invalid;++serial;}
    unsigned Root(unsigned index){while(nodes[index].parent!=index){nodes[index].parent=nodes[nodes[index].parent].parent;index=nodes[index].parent;}return index;}
    bool BeginPrepare(const nav::Mesh& mesh,Vec anchor){
        Clear();prepareAnchor=startHint=anchor;startHintDistance=1e30f;
        if(!mesh.count){prepared=true;state=State::NoNav;return false;}
        nodes=(Node*)HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,mesh.count*sizeof(Node));
        queue=(unsigned*)HeapAlloc(GetProcessHeap(),0,mesh.count*4);
        unsigned totalLinks=mesh.edgeCount+mesh.ladderLinkCount+MaxLiftLinks;
        incoming=(unsigned*)HeapAlloc(GetProcessHeap(),0,mesh.count*4);
        if(totalLinks)links=(BackLink*)HeapAlloc(GetProcessHeap(),0,totalLinks*sizeof(BackLink));
        if(!nodes||!queue||!incoming||(totalLinks&&!links)){Clear();prepared=true;state=State::Unavailable;return false;}
        capacity=mesh.count;preparePhase=1;prepareAt=prepareEdgeAt=0;state=State::Searching;return true;
    }
    bool PrepareStep(const nav::Mesh& mesh,unsigned budget=512){
        if(!preparePhase)return prepared;
        if(capacity!=mesh.count){Clear();prepared=true;state=State::Unavailable;return false;}
        unsigned done=0;
        while(preparePhase&&done<budget){
            if(preparePhase==1){
                while(prepareAt<capacity&&done++<budget){nodes[prepareAt].parent=prepareAt;nodes[prepareAt].group=-1;incoming[prepareAt]=nav::Invalid;++prepareAt;}
                if(prepareAt<capacity)break;preparePhase=2;prepareAt=0;continue;
            }
            if(preparePhase==2){
                while(prepareAt<capacity&&done<budget){
                    unsigned i=prepareAt;const auto& a=mesh.areas[i];
                    if(!Walkable(a)||prepareEdgeAt>=a.edgeCount){++prepareAt;prepareEdgeAt=0;++done;continue;}
                    unsigned dir=0;while(dir<4&&prepareEdgeAt>=a.dirEnd[dir])++dir;
                    unsigned to=mesh.edges[a.firstEdge+prepareEdgeAt++];++done;
                    if(to>=capacity||!Walkable(mesh.areas[to]))continue;
                    const auto& b=mesh.areas[to];
                    const Vec portal=Portal(a,b,dir);
                    const float rise=nav::Height(b,portal.x,portal.y)-portal.z;
                    const float distance=LinkLength(mesh,i,to,nav::Invalid,0);
                    const float effort=rise>18?distance:rise< -18?distance*(-rise-18)/82.f:0.f;
                    links[linkCount]={i,incoming[to],nav::Invalid,0,!Passable(a,b,dir),false,distance,dir,effort};
                    incoming[to]=linkCount++;
                }
                if(prepareAt<capacity)break;preparePhase=3;prepareAt=prepareEdgeAt=0;continue;
            }
            if(preparePhase==3){
                while(prepareAt<mesh.ladderLinkCount&&done++<budget){const auto& link=mesh.ladderLinks[prepareAt++];if(link.from>=capacity||link.to>=capacity||link.ladder>=mesh.ladderCount||!Walkable(mesh.areas[link.from])||!Walkable(mesh.areas[link.to]))continue;
                    links[linkCount]={link.from,incoming[link.to],link.ladder,link.down,false,false,LinkLength(mesh,link.from,link.to,link.ladder,link.down),nav::Invalid,450+mesh.ladders[link.ladder].length*30};incoming[link.to]=linkCount++;}
                if(prepareAt<mesh.ladderLinkCount)break;preparePhase=4;prepareAt=0;continue;
            }
            if(preparePhase==4){
                while(prepareAt<capacity&&done<budget){
                    unsigned i=prepareAt;const auto& a=mesh.areas[i];
                    if(!GoalKind(a.spawn)||prepareEdgeAt>=a.edgeCount){++prepareAt;prepareEdgeAt=0;++done;continue;}
                    unsigned to=mesh.edges[a.firstEdge+prepareEdgeAt++];++done;
                    if(to>=capacity)continue;
                    const auto& b=mesh.areas[to];if(GoalKind(a.spawn)==GoalKind(b.spawn))nodes[Root(to)].parent=Root(i);
                }
                if(prepareAt<capacity)break;preparePhase=5;prepareAt=prepareEdgeAt=0;continue;
            }
            if(preparePhase==5){
                while(prepareAt<capacity&&done++<budget){unsigned i=prepareAt++;const auto& a=mesh.areas[i];if(!Walkable(a))continue;
                    if((a.flags&Elevator)&&liftCount<MaxLiftLinks)liftAreas[liftCount++]=i;
                    if((a.spawn&(Finale|Closet))==(Finale|Closet)&&GoalKind(a.spawn)==Finale&&closet==nav::Invalid)closet=i;
                    if(a.spawn&PlayerStart){Vec p=Center(a),d=p-prepareAnchor;if(d.Dot(d)<startHintDistance){startHintDistance=d.Dot(d);startHint=p;}}
                    if(!GoalKind(a.spawn))continue;
                    unsigned root=Root(i),g=0;for(;g<goalCount&&goals[g].root!=root;++g){}
                    if(g==goalCount){if(goalCount==MaxGoals){overflow=true;continue;}goalHead[goalCount]=nav::Invalid;goals[goalCount++]={root,i,0,{},false,GoalKind(a.spawn)==Rescue,GoalKind(a.spawn)==Finale};}
                    auto& goal=goals[g];nodes[i].group=int(g);nodes[i].goalNext=goalHead[g];goalHead[g]=i;goal.position=goal.position+Center(a);++goal.areas;
                    if(a.spawn&PlayerStart)goal.start=true;}
                if(prepareAt<capacity)break;
                for(unsigned g=0;g<goalCount;++g){goals[g].position=goals[g].position*(1.f/goals[g].areas);goalBest[g]=1e30f;}
                bool haveStart=false;
                for(unsigned g=0;g<goalCount;++g)if(goals[g].start){haveStart=true;break;}
                findStart=!haveStart;startGoal=-1;startFloor=-1e20f;
                preparePhase=6;prepareAt=0;continue;
            }
            if(preparePhase==6){
                while(prepareAt<capacity&&done++<budget){unsigned i=prepareAt++;int g=nodes[i].group;if(g<0||unsigned(g)>=goalCount)continue;
                    const auto& a=mesh.areas[i];
                    if(findStart&&!goals[g].rescue&&!goals[g].finale&&startHint.x>=a.x1&&startHint.x<=a.x2&&startHint.y>=a.y1&&startHint.y<=a.y2){
                        float z=nav::Height(a,startHint.x,startHint.y);
                        if(z>startFloor&&z<=startHint.z+5&&z>=startHint.z-48){startFloor=z;startGoal=g;}
                    }
                    Vec d=Center(a)-goals[g].position;float score=d.Dot(d);if(score<goalBest[g]){goalBest[g]=score;goals[g].area=i;}}
                if(prepareAt<capacity)break;
                if(startGoal>=0)goals[startGoal].start=true;
                for(unsigned g=0;g<goalCount;++g)goals[g].position=Center(mesh.areas[goals[g].area]);
                unsigned rescueGroups=0;for(unsigned g=0;g<goalCount;++g)if(goals[g].rescue)++rescueGroups;
                if(rescueGroups<2)return FinishPrepare();
                preparePhase=7;prepareAt=prepareEdgeAt=head=tail=0;continue;
            }
            if(preparePhase==7){
                // Start at the perimeter: unlike distance to the player this
                // favors the interior of the rescue vehicle, as the game's
                // RescueVehicleAreaDepth selection does.
                while(prepareAt<capacity&&done<budget){
                    const auto& a=mesh.areas[prepareAt];++done;
                    if(prepareEdgeAt>=a.edgeCount){++prepareAt;prepareEdgeAt=0;continue;}
                    unsigned to=mesh.edges[a.firstEdge+prepareEdgeAt++];if(to>=capacity)continue;
                    bool r=IsRescue(prepareAt),t=IsRescue(to);if(r==t)continue;
                    unsigned area=r?prepareAt:to;if(!nodes[area].rescueDepth){nodes[area].rescueDepth=1;queue[tail++]=area;}
                }
                if(prepareAt<capacity)break;preparePhase=8;prepareEdgeAt=0;edgeCursor=nav::Invalid;continue;
            }
            if(preparePhase==8){
                while(head<tail&&done++<budget){
                    unsigned i=queue[head];auto& node=nodes[i];const auto& a=mesh.areas[i];
                    if(!prepareEdgeAt){edgeCursor=incoming[i];prepareEdgeAt=1;}
                    if(node.rescueDepth==16){++head;prepareEdgeAt=0;continue;}
                    unsigned next=nav::Invalid;
                    if(prepareEdgeAt<=a.edgeCount)next=mesh.edges[a.firstEdge+prepareEdgeAt++-1];
                    else if(edgeCursor!=nav::Invalid){next=links[edgeCursor].from;edgeCursor=links[edgeCursor].next;}
                    else {++head;prepareEdgeAt=0;continue;}
                    if(next<capacity&&IsRescue(next)&&!nodes[next].rescueDepth){
                        nodes[next].rescueDepth=node.rescueDepth+1;queue[tail++]=next;
                    }
                }
                if(head<tail)break;preparePhase=9;prepareAt=0;continue;
            }
            if(preparePhase==9){
                while(prepareAt<capacity&&done++<budget){
                    unsigned i=prepareAt++,depth=nodes[i].rescueDepth;if(!depth)continue;
                    if(rescueArea==nav::Invalid||depth>nodes[rescueArea].rescueDepth)rescueArea=i;
                }
                if(prepareAt<capacity)break;
                return FinishPrepare();
            }
        }
        return prepared;
    }
    bool IsRescue(unsigned i)const{return nodes[i].group>=0&&goals[nodes[i].group].rescue;}
    bool FinishPrepare(){prepared=true;preparePhase=0;state=goalCount?State::Ambiguous:State::NoGoals;return true;}
    // A static NAV flag alone is insufficient (e.g. raised bridges). Require
    // two matching stops in the same BSP shaft, then link adjacent floors.
    void ConnectLift(const nav::Mesh& mesh,Vec origin,Vec top,Vec bottom,const Vec* floors,unsigned count){
        struct Stop {float z;unsigned area;float score;};
        Stop stops[10]{};unsigned used=0;
        auto add=[&](Vec p){
            if(nav::Abs(p.x-origin.x)>128||nav::Abs(p.y-origin.y)>128)return;
            for(unsigned i=0;i<used;++i)if(nav::Abs(stops[i].z-p.z)<48){stops[i].z=p.z;return;}
            if(used==_countof(stops))return;
            unsigned at=used++;
            while(at&&stops[at-1].z>p.z){stops[at]=stops[at-1];--at;}
            stops[at]={p.z,nav::Invalid,1e20f};
        };
        add(bottom);add(top);
        for(unsigned i=0;i<count;++i)if(floors[i].z>=bottom.z-40&&floors[i].z<=top.z+40)add(floors[i]);
        auto stopFor=[&](unsigned area){
            Vec p=Center(mesh.areas[area]);
            if(nav::Abs(p.x-origin.x)<=144&&nav::Abs(p.y-origin.y)<=144)
                for(unsigned s=0;s<used;++s)if(nav::Abs(p.z-stops[s].z)<=30)return s;
            return used;
        };
        for(unsigned i=0;i<liftCount;++i){
            unsigned a=liftAreas[i],s=stopFor(a);if(s==used)continue;
            Vec delta=Center(mesh.areas[a])-origin;
            float score=delta.x*delta.x+delta.y*delta.y;
            if(score<stops[s].score){stops[s].area=a;stops[s].score=score;}
        }
        if(firstLift==nav::Invalid)firstLift=linkCount;
        for(unsigned i=0;i<liftCount;++i){
            unsigned a=liftAreas[i],s=stopFor(a);if(s==used)continue;
            for(unsigned t=0;t<used;++t){
                if(t+1!=s&&s+1!=t)continue;
                unsigned b=stops[t].area;if(b==nav::Invalid||linkCount-firstLift>=MaxLiftLinks)continue;
                shaft[linkCount-firstLift]=origin;
                auto& edge=links[linkCount];
                edge={a,incoming[b],nav::Invalid,unsigned(s>t),false,true,Length(Center(mesh.areas[a])-Center(mesh.areas[b])),nav::Invalid,420};
                incoming[b]=linkCount++;
            }
        }
        // BSP metadata can finish after the initial reverse search.
        if(linkCount>firstLift){fallback=0;selected=-1;autoGroups=0;building=false;state=State::Ambiguous;source=routeSource=nav::Invalid;routeCount=0;}
    }
    unsigned GoalNear(const nav::Mesh& mesh,Vec p,unsigned kind)const{
        unsigned area=nav::Invalid;float best=200.f*200;
        mesh.grid.Query(mesh.areas,mesh.count,p.x-200,p.y-200,p.x+200,p.y+200,[&](unsigned i){
            int g=nodes[i].group;if(!Walkable(mesh.areas[i])||(g>=0&&goals[g].start&&g!=startGoal))return;
            if(kind&&(g<0||GoalKind(mesh.areas[i].spawn)!=kind))return;
            float d=DistanceSq(mesh.areas[i],p);if(d<best||(d==best&&i<area)){best=d;area=i;}
        });
        return area;
    }
    void SetGoalHints(const nav::Mesh& mesh,const Vec* exit,const Vec* radio,const Vec* flow,const Vec* cabinets=nullptr,unsigned cabinetCount=0,
                      const Vec* infected=nullptr,unsigned count=0){
        if(!prepared||hintsRead)return;
        hintsRead=true;fallback=0;
        if(infected&&count&&mesh.ladderLinkCount){
            infectedCount=count<_countof(infectedLadders)?count:unsigned(_countof(infectedLadders));
            memcpy(infectedLadders,infected,infectedCount*sizeof(Vec));
            selected=-1;autoGroups=0;building=false;state=State::Ambiguous;source=routeSource=nav::Invalid;routeCount=0;
        }
        if(exit){exitArea=GoalNear(mesh,*exit,Checkpoint);if(exitArea<capacity)exitGoal=nodes[exitArea].group;}
        if(radio){radioArea=GoalNear(mesh,*radio,Finale);if(radioArea<capacity)radioGoal=nodes[radioArea].group;}
        bool checkpoint=false;
        for(unsigned i=0;i<goalCount;++i)
            if(!goals[i].start&&!goals[i].rescue&&!goals[i].finale)checkpoint=true;
        if(!checkpoint&&exitGoal<0&&radioGoal<0){
            for(unsigned i=0;i<cabinetCount&&radioArea==nav::Invalid;++i)radioArea=GoalNear(mesh,cabinets[i],Finale);
            if(radioArea==nav::Invalid)radioArea=closet;
            if(radioArea<capacity)radioGoal=nodes[radioArea].group;
        }
        if(flow){
            flowArea=GoalNear(mesh,*flow,0);
            if(flowArea<capacity){
                flowGoal=nodes[flowArea].group;
                if(flowGoal<0&&goalCount<MaxGoals){
                    flowGoal=int(goalCount++);
                    goals[flowGoal]={flowArea,flowArea,1,Center(mesh.areas[flowArea]),false,false,true};
                    nodes[flowArea].group=flowGoal;nodes[flowArea].goalNext=nav::Invalid;goalHead[flowGoal]=flowArea;
                }
            }
        }
    }
    void Select(int requested){
        if(state==State::NoNav||state==State::Unavailable)return;
        if(manual!=unsigned(requested)||rescueStage!=vehicleReady){
            manual=unsigned(requested);rescueStage=vehicleReady;fallback=0;
        }
        int choice=-1;unsigned exact=nav::Invalid,groups=0;
        if(requested){if(unsigned(requested)<=goalCount)choice=requested-1;}
        else {
            auto candidates=[&](unsigned kind){
                int pick=-1;
                for(unsigned g=0;g<goalCount;++g){const auto& goal=goals[g];
                    unsigned type=goal.rescue?Rescue:goal.finale?Finale:Checkpoint;
                    if(goal.start||kind!=type)continue;
                    groups|=1u<<g;
                    if(pick<0||goal.areas>goals[pick].areas)pick=int(g);
                }
                return pick;
            };
            if(vehicleReady){
                if(rescueArea!=nav::Invalid&&fallback<3){choice=nodes[rescueArea].group;exact=rescueArea;}
                else choice=candidates(Rescue);
            }
            else if(flowGoal>=0&&fallback<2){choice=flowGoal;exact=flowArea;}
            else if(exitGoal>=0&&fallback<3){choice=exitGoal;exact=exitArea;}
            else if(radioGoal>=0&&fallback<3){choice=radioGoal;exact=radioArea;}
            else {
                bool hasExit=false;
                for(unsigned g=0;g<goalCount;++g)if(!goals[g].start&&!goals[g].rescue&&!goals[g].finale)hasExit=true;
                choice=candidates(hasExit?Checkpoint:Finale);
            }
        }
        if(fallback==1&&choice>=0)exact=nav::Invalid;
        if(groups&&(groups&(groups-1))){
            // Refresh may already have resolved a different, cheaper group.
            if(groups==autoGroups&&!(fallback&&singleSeed))return;
        }else groups=0;
        if(!fallback&&!groups&&choice>=0&&exact==nav::Invalid&&goals[choice].finale)exact=goals[choice].area;
        if(choice!=selected||exact!=targetArea||groups!=autoGroups||(groups&&fallback&&singleSeed)){ResetProbe();autoGroups=groups;selected=choice;targetArea=exact;targetSet=false;source=routeSource=nav::Invalid;routeCount=head=tail=routeLadders=routeUnusual=0;edgeCursor=nav::Invalid;building=false;seed=nav::Invalid;state=State::Ambiguous;++serial;
            if(selected>=0){if(++generation==0){for(unsigned i=0;i<capacity;++i)nodes[i].visit=0;generation=1;}
                singleSeed=exact!=nav::Invalid;seedGroup=0;
                seed=autoGroups?NextGroupSeed():singleSeed?exact:goalHead[selected];
                head=edgeCursor=nav::Invalid;
                building=seed!=nav::Invalid;state=building?State::Searching:State::DirectionOnly;}}
        if(selected<0){State next=(!requested&&vehicleReady)?State::NoRescue:!goalCount?State::NoGoals:requested?State::InvalidGoal:State::Ambiguous;if(state!=next){state=next;++serial;}}
    }
    unsigned NextGroupSeed(){
        while(seedGroup<goalCount){
            const unsigned g=seedGroup++;
            if(autoGroups&(1u<<g)){
                singleSeed=goals[g].finale&&!fallback;
                return singleSeed?goals[g].area:goalHead[g];
            }
        }
        return nav::Invalid;
    }
    Vec Target()const{return targetSet?target:goals[selected].position;}
    unsigned Nearest(const nav::Mesh& mesh,Vec p)const{float ground;float best=256*256;
        unsigned result=nav::Locate(mesh,p,96,ground,Walkable);
        // Mid-ladder positions may be far above either floor. Keep navigation
        // attached to an explicitly linked, goal-reachable ladder endpoint.
        if(result==nav::Invalid)for(unsigned i=0;i<mesh.ladderLinkCount;++i){const auto& link=mesh.ladderLinks[i];
            if(link.from>=capacity||link.to>=capacity||link.ladder>=mesh.ladderCount||nodes[link.from].visit!=generation||!Walkable(mesh.areas[link.from])||!Walkable(mesh.areas[link.to]))continue;
            const auto& l=mesh.ladders[link.ladder];Vec d=l.top-l.bottom;float length=d.Dot(d);if(length<1)continue;float t=Limit((p-l.bottom).Dot(d)/length,0.f,1.f);Vec diff=p-(l.bottom+d*t);float score=diff.Dot(diff);
            if(score<=64*64&&score<best&&!Restricted(l)){best=score;result=link.from;}}
        return result;
    }
    // Straighten only the visible prefix. Every crossing must still lie on
    // its original shared edge, in order, with room on both sides.
    Vec crossings[64]{},position{},smoothAnchor{};
    unsigned crossingCount=0;
    Vec blockedPoint{};
    unsigned bypass=nav::Invalid,bypassTo=nav::Invalid,blockedSamples=0,probeTime=0;
    unsigned RouteEdge(unsigned i)const{
        return i==0&&bypass<linkCount?bypass:nodes[route[i]].edge;
    }
    Vec Crossing(const nav::Mesh& mesh,unsigned i)const{
        if(i<crossingCount)return crossings[i];
        const unsigned edge=RouteEdge(i);
        return Portal(mesh.areas[route[i]],mesh.areas[route[i+1]],edge<linkCount?links[edge].direction:nav::Invalid);
    }
    bool Ordinary(unsigned edge)const{
        if(edge>=linkCount)return false;
        const auto& e=links[edge];
        return e.direction<4&&!e.unusual&&!e.lift&&e.ladder==nav::Invalid&&e.effort==0;
    }
    void Smooth(const nav::Mesh& mesh){
        crossingCount=0;smoothAnchor=position;
        if(routeCount<2)return;
        struct Gate {float lo,hi;bool vertical,valid;};
        Gate gates[_countof(crossings)]{};
        while(crossingCount+1<routeCount&&crossingCount<_countof(crossings)){
            unsigned i=crossingCount,edge=RouteEdge(i);
            const auto& a=mesh.areas[route[i]];const auto& b=mesh.areas[route[i+1]];
            crossings[i]=Crossing(mesh,i);++crossingCount;
            if(!Ordinary(edge)||(i==0&&bypass<linkCount))continue;
            unsigned dir=links[edge].direction;
            float gap=dir==0?a.y1-b.y2:dir==1?a.x2-b.x1:dir==2?a.y2-b.y1:a.x1-b.x2;
            if(nav::Abs(gap)>1)continue;
            bool x=dir&1;
            float lo=x?nav::Max(a.y1,b.y1):nav::Max(a.x1,b.x1);
            float hi=x?nav::Min(a.y2,b.y2):nav::Min(a.x2,b.x2);
            float pad=nav::Min(12.f,(hi-lo)*.25f);
            gates[i]={lo+pad,hi-pad,x,hi>lo};
        }
        const auto& start=mesh.areas[route[0]];
        Vec from{Limit(position.x,start.x1,start.x2),Limit(position.y,start.y1,start.y2),0};
        for(unsigned i=0;i<crossingCount;){
            if(!gates[i].valid){from=Center(mesh.areas[route[++i]]);continue;}
            unsigned last=i;
            while(last+1<crossingCount&&last<i+6&&gates[last+1].valid)++last;
            for(;last>i;--last){
                Vec d=crossings[last]-from,points[6];float prev=0;unsigned j=i;
                for(;j<last;++j){
                    const auto& gate=gates[j];float span=gate.vertical?d.x:d.y;
                    if(nav::Abs(span)<.01f)break;
                    float t=(gate.vertical?crossings[j].x-from.x:crossings[j].y-from.y)/span;
                    if(t<prev||t>1)break;
                    Vec p=from+d*t;float side=gate.vertical?p.y:p.x;
                    if(side<gate.lo||side>gate.hi)break;
                    p.z=nav::Height(mesh.areas[route[j]],p.x,p.y);
                    if(nav::Abs(nav::Height(mesh.areas[route[j+1]],p.x,p.y)-p.z)>18)break;
                    points[j-i]=p;prev=t;
                }
                if(j!=last)continue;
                for(j=i;j<last;++j)crossings[j]=points[j-i];
                break;
            }
            from=crossings[last];i=last+1;
        }
    }
    void ResetProbe(){bypass=bypassTo=nav::Invalid;blockedSamples=0;}
    void DisableProbes(){
        if(bypass!=nav::Invalid)routeSource=nav::Invalid;
        ResetProbe();
    }
    void Begin(const nav::Mesh& mesh,Vec p,unsigned ground=nav::Invalid){
        if(selected<0||capacity!=mesh.count)return;
        ++locationQueries;position=p;
        unsigned found=ground<mesh.count&&Walkable(mesh.areas[ground])?ground:Nearest(mesh,p);
        // Locate can pick a nearby balcony partway through a ride. Stay on
        // the active lift until its landing, provided we are still in its shaft.
        unsigned active=state==State::Route&&routeCount>1?RouteEdge(0):nav::Invalid;
        if(firstLift<linkCount&&(found==nav::Invalid||(active>=firstLift&&active<linkCount))){
            for(unsigned i=firstLift;i<linkCount;++i){
                const auto& e=links[i];const auto& node=nodes[e.from];
                if(node.visit!=generation||node.heap!=nav::Invalid||node.edge!=i)continue;
                if(found!=nav::Invalid&&i!=active)continue;
                Vec a=Center(mesh.areas[e.from]),b=Center(mesh.areas[node.parent]);
                if((p.z-a.z)*(p.z-b.z)>=0||nav::Abs(p.z-b.z)<32)continue;
                Vec delta=p-shaft[i-firstLift];
                Vec axis=b-a,offset=p-(a+axis*((p.z-a.z)/axis.z));
                if(delta.x*delta.x+delta.y*delta.y<=80*80||offset.Dot(offset)<48*48){
                    found=e.from;break;
                }
            }
        }
        if(found!=source){
            // Ignore seam jitter while both floor samples are effectively coincident.
            if(state==State::Route&&source<capacity&&found<capacity&&DistanceSq(mesh.areas[source],p)<=16)return;
            ResetProbe();source=found;
        }
        Refresh(mesh);
    }
    void Refresh(const nav::Mesh& mesh){
        if(source<capacity&&routeSource==source&&(state==State::Route||state==State::AtGoal)){
            Vec move=position-smoothAnchor;
            if(routeCount>1&&move.Dot(move)>48*48){Smooth(mesh);++serial;}
            return;
        }
        if(selected>=0){target=targetArea<mesh.count?Center(mesh.areas[targetArea]):goals[selected].position;targetSet=true;}
        State next=State::DirectionOnly;
        if(source<capacity&&nodes[source].visit==generation&&nodes[source].heap==nav::Invalid){
            routeSource=source;routeCount=routeLadders=routeUnusual=0;routeLength=0;unsigned cursor=source;
            while(cursor!=nav::Invalid&&cursor<capacity&&routeCount<MaxRoute){route[routeCount++]=cursor;unsigned edge=RouteEdge(routeCount-1);
                if(edge<linkCount){if(links[edge].ladder!=nav::Invalid)++routeLadders;if(links[edge].unusual)++routeUnusual;}
                unsigned parent=routeCount==1&&bypass<linkCount?bypassTo:nodes[cursor].parent;
                if(measureLength&&parent<capacity&&edge<linkCount){routeLength+=links[edge].distance;++lengthVisits;}
                cursor=parent;}
            if(cursor!=nav::Invalid){routeCount=0;next=State::DirectionOnly;}
            else {
                const unsigned end=route[routeCount-1];
                if(autoGroups)selected=nodes[end].group;
                target=Center(mesh.areas[end]);Smooth(mesh);
                next=routeCount==1?State::AtGoal:State::Route;
            }
            state=next;++serial;return;
        }
        // A valid but disconnected hint first widens to its own region.
        // Only automatic selection may then try other exits.
        if(!manual&&!building&&source<capacity&&fallback<3&&selected>=0&&
           (vehicleReady?rescueArea!=nav::Invalid:flowGoal>=0||exitGoal>=0||radioGoal>=0||goals[selected].finale)){
            unsigned here=source;
            if(!fallback&&goals[selected].areas>1)fallback=1;
            else if(!vehicleReady&&fallback<2&&flowGoal>=0&&(exitGoal>=0||radioGoal>=0))fallback=2;
            else fallback=3;
            Select(0);
            source=here;
        }
        if(source<capacity&&building)next=State::Searching;
        if(state!=next||routeCount){routeCount=routeLadders=routeUnusual=0;routeSource=nav::Invalid;state=next;++serial;}
    }
    // A closed passage can be a mandatory event. Never remove it from
    // the search graph. Only use a short, settled branch that rejoins the
    // same route and has a clear entrance. Probe at most twice per tick.
    template<class TraceBlocked>
    void CheckPassage(const nav::Mesh& mesh,unsigned now,TraceBlocked blocked){
        if(state!=State::Route||routeCount<2||routeCount>MaxRoute-8||now-probeTime<350)return;
        probeTime=now;
        const auto& a=mesh.areas[source];
        unsigned direct=nodes[source].edge,to=nodes[source].parent;
        if(!Ordinary(direct)||a.flags&Crouch||mesh.areas[to].flags&Crouch)return;
        auto probe=[&](unsigned edge,unsigned dest,float side){
            const auto& b=mesh.areas[dest];unsigned dir=links[edge].direction;
            Vec mid=edge==direct?blockedPoint:Portal(a,b,dir);
            Vec axis{dir==1?1.f:dir==3?-1.f:0.f,dir==2?1.f:dir==0?-1.f:0.f,0};
            Vec end=mid+axis*20+Vec{-axis.y*side,axis.x*side,0};
            Vec start=end-axis*40;
            if(DistanceSq(a,start)>18*18||DistanceSq(b,end)>18*18||
               end.x<b.x1||end.x>b.x2||end.y<b.y1||end.y>b.y2||
               start.x<a.x1||start.x>a.x2||start.y<a.y1||start.y>a.y2)return -1;
            return blocked(start+Vec{0,0,36},end+Vec{0,0,36});
        };
        if(bypass==nav::Invalid){
            Vec move=crossings[0]-blockedPoint;
            if(move.Dot(move)>16*16)blockedSamples=0;
            blockedPoint=crossings[0];
        }
        Vec door=blockedPoint-position;
        if(door.Dot(door)>200*200){blockedSamples=0;return;}
        if(bypass<linkCount||blockedSamples<3){
            int left=probe(direct,to,-10);
            int right=left==1?probe(direct,to,10):left;
            if(left==1&&right==1){
                if(blockedSamples<3)++blockedSamples;
            }else{
                blockedSamples=0;
                if(bypass<linkCount&&right==0){ResetProbe();routeSource=nav::Invalid;Refresh(mesh);}
            }
            return;
        }
        blockedSamples=0;
        unsigned pick=nav::Invalid,dest=nav::Invalid;
        double best=nodes[source].cost.distance+480;
        for(unsigned j=0;j<a.edgeCount&&j<16;++j){
            unsigned b=mesh.edges[a.firstEdge+j];
            if(b>=capacity||b==to||b==source||(mesh.areas[b].flags&Crouch)||nodes[b].visit!=generation||nodes[b].heap!=nav::Invalid)continue;
            unsigned e=incoming[b],limit=32;
            while(e<linkCount&&limit--&&links[e].from!=source)e=links[e].next;
            if(!Ordinary(e)||links[e].from!=source||links[e].distance+nodes[b].cost.distance>=best)continue;
            unsigned at=b;bool joins=false;
            for(unsigned k=0;k<8&&at<capacity&&at!=source;++k){
                for(unsigned s=1;s<routeCount&&s<=8;++s)if(at==route[s])joins=true;
                if(joins||!Ordinary(nodes[at].edge))break;
                at=nodes[at].parent;
            }
            if(joins){pick=e;dest=b;best=links[e].distance+nodes[b].cost.distance;}
        }
        if(pick<linkCount&&probe(pick,dest,-10)==0&&probe(pick,dest,10)==0){
            // A suggestion alone must not move the progress meter.
            float remaining=routeLength;
            bypass=pick;bypassTo=dest;routeSource=nav::Invalid;Refresh(mesh);
            routeLength=remaining;
        }
    }
    bool Less(unsigned a,unsigned b)const{return nodes[a].cost.Before(nodes[b].cost);}
    void HeapSet(unsigned at,unsigned area){queue[at]=area;nodes[area].heap=at;}
    void HeapRaise(unsigned area,unsigned at){
        while(at){unsigned p=(at-1)/2;if(!Less(area,queue[p]))break;HeapSet(at,queue[p]);at=p;}
        HeapSet(at,area);
    }
    unsigned HeapPop(){
        unsigned result=queue[0],last=queue[--tail],at=0;
        if(tail){
            while(at*2+1<tail){unsigned c=at*2+1;if(c+1<tail&&Less(queue[c+1],queue[c]))++c;
                if(!Less(queue[c],last))break;HeapSet(at,queue[c]);at=c;}
            HeapSet(at,last);
        }
        nodes[result].heap=nav::Invalid;return result;
    }
    // Keep implausible transitions as a last resort. Effort only affects
    // search order, never the physical distance used for progress.
    void Step(const nav::Mesh& mesh,unsigned budget=4096){
        if(!building||capacity!=mesh.count)return;
        while(budget--){
            if(seed!=nav::Invalid){unsigned area=seed;auto& n=nodes[area];seed=singleSeed?nav::Invalid:n.goalNext;
                if(seed==nav::Invalid&&autoGroups)seed=NextGroupSeed();
                n.visit=generation;n.parent=n.edge=nav::Invalid;n.cost={};HeapRaise(area,tail++);continue;}
            if(edgeCursor==nav::Invalid){
                if(!tail){building=false;break;}
                head=HeapPop();edgeCursor=incoming[head];continue;
            }
            unsigned edge=edgeCursor;const auto& link=links[edge];edgeCursor=link.next;
            if(link.ladder<mesh.ladderCount&&Restricted(mesh.ladders[link.ladder]))continue;
            auto& n=nodes[link.from];Cost cost=nodes[head].cost;
            cost.unusual+=link.unusual;
            // Keep the penalty modest for player guidance, not a bot avoidance rule.
            cost.distance+=link.effort+nav::Max(link.distance,.01f)*(mesh.areas[head].flags&Crouch?2.f:1.f);
            const bool fresh=n.visit!=generation;
            if(!fresh&&(n.heap==nav::Invalid||!cost.Before(n.cost)))continue;
            n.visit=generation;n.parent=head;n.edge=edge;n.cost=cost;HeapRaise(link.from,fresh?tail++:n.heap);
        }
        Refresh(mesh);
    }
};
}

