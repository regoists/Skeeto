#include "navigation/skeeto_navigation/nav_incremental.h"
#include "navigation/skeeto_navigation/guidance.h"
#include <cstdio>
#include "navigation/skeeto_navigation/controls.h"
#include "navigation/skeeto_navigation/items.h"
static_assert(controls::ExtraSupplyCount==6);
static_assert(items::Mask(items::KindForLabel(items::Label::GasCan))!=items::Mask(items::KindForLabel(items::Label::Fireworks)));
static_assert(items::Mask(items::KindForLabel(items::Label::ExplosiveAmmo))!=items::Mask(items::KindForLabel(items::Label::IncendiaryAmmo)));
#include <vector>

static void Put8(std::vector<unsigned char>& out, unsigned value) {
	out.push_back((unsigned char)value);
}

static void Put16(std::vector<unsigned char>& out, unsigned value) {
	Put8(out, value);
	Put8(out, value >> 8);
}

static void Put32(std::vector<unsigned char>& out, unsigned value) {
	Put16(out, value);
	Put16(out, value >> 16);
}

static void PutFloat(std::vector<unsigned char>& out, float value) {
	unsigned bits = 0;
	memcpy(&bits, &value, sizeof(bits));
	Put32(out, bits);
}

static std::vector<unsigned char> MakeNav(unsigned connections) {
	std::vector<unsigned char> bytes;
	Put32(bytes, 0xfeedface);
	Put32(bytes, 16);
	Put32(bytes, 14);
	Put32(bytes, 0);
	Put8(bytes, 0);
	Put16(bytes, 0);
	Put8(bytes, 0);
	Put8(bytes, 0);
	Put16(bytes, 0);
	Put32(bytes, 1);
	Put32(bytes, 1);
	Put32(bytes, 0);
	for (int i = 0; i < 8; ++i) PutFloat(bytes, i == 3 || i == 4 ? 100.f : 0.f);
	for (int direction = 0; direction < 4; ++direction) {
		const unsigned count = direction == 0 ? connections : 0;
		Put32(bytes, count);
		for (unsigned i = 0; i < count; ++i) Put32(bytes, 1);
	}
	Put8(bytes, 0);  // hiding spots
	Put32(bytes, 0); // encounters
	Put16(bytes, 0); // place and ladder flags
	Put32(bytes, 0); // ladder refs, up
	Put32(bytes, 0); // ladder refs, down
	for (int i = 0; i < 24; ++i) Put8(bytes, 0);
	Put32(bytes, 0); // spawn attributes
	Put16(bytes, 0);
	Put32(bytes, 0); // visible areas
	Put32(bytes, 0); // subversion 11+ unknown area data
	Put32(bytes, 0); // ladder count
	return bytes;
}

static bool ParserRespectsEdgeBudget() {
	const unsigned budget = 32;
	auto bytes = MakeNav(2048);
	nav::Mesh mesh;
	nav::ParseJob parser;
	if (parser.Begin(mesh, bytes.data(), (unsigned)bytes.size()) != nav::ParseJob::Result::Working)
		return false;
	parser.Step(256, budget);
	const bool bounded = mesh.edgeCount <= budget;
	auto result = nav::ParseJob::Result::Working;
	for (unsigned steps = 0; steps < 1000 && result == nav::ParseJob::Result::Working; ++steps)
		result = parser.Step(256, budget);
	bool parsed = result == nav::ParseJob::Result::Ready && mesh.count == 1 && mesh.edgeCount == 2048;
	for (unsigned i = 0; parsed && i < mesh.edgeCount; ++i) parsed = mesh.edges[i] == 0;
	parser.Cancel();
	mesh.Clear();
	return bounded && parsed;
}

static bool GraphPreparationRespectsEdgeBudget() {
	const unsigned budget = 32;
	nav::Mesh mesh;
	mesh.areas = (nav::Area*)HeapAlloc(GetProcessHeap(), HEAP_ZERO_MEMORY, 2 * sizeof(nav::Area));
	mesh.edges = (unsigned*)HeapAlloc(GetProcessHeap(), 0, 2048 * sizeof(unsigned));
	if (!mesh.areas || !mesh.edges) {
		mesh.Clear();
		return false;
	}
	mesh.count = 2;
	mesh.edgeCount = mesh.edgeCapacity = 2048;
	mesh.areas[0] = nav::Area{ 1, 0, 0, 0, 0, 0, 100, 100, 0, 0, 0, 0, 2048 };
	mesh.areas[1] = nav::Area{ 2, 0, 0, 100, 0, 0, 200, 100, 0, 0, 0, 2048, 0 };
	for (unsigned i = 0; i < mesh.edgeCount; ++i) mesh.edges[i] = 1;
	guidance::Navigator navigator;
	if (!navigator.BeginPrepare(mesh, Vec{})) {
		navigator.Clear();
		mesh.Clear();
		return false;
	}
	navigator.PrepareStep(mesh, budget);
	const bool bounded = navigator.linkCount <= budget;
	for (unsigned steps = 0; steps < 1000 && !navigator.prepared; ++steps)
		navigator.PrepareStep(mesh, budget);
	const bool prepared = navigator.prepared && navigator.linkCount == mesh.edgeCount;
	navigator.Clear();
	mesh.Clear();
	return bounded && prepared;
}

// Mesh borrows these fixture arrays; Navigator owns only its prepared graph.
struct RoutingFixture {
	nav::Area areas[6]{};
	unsigned edges[4]{1, 2, 3, 3};
	nav::Ladder ladders[2]{};
	nav::LadderLink ladderLinks[2]{{0, 3, 0, 0}, {4, 3, 1, 1}};
	nav::Mesh mesh;
	guidance::Navigator navigator;
	RoutingFixture() {
		areas[0] = {1, 0, guidance::PlayerStart | guidance::Checkpoint, 0, 0, 0, 100, 100, 0, 0, 0, 0, 1};
		areas[1] = {2, 0, 0, 100, 0, 48, 200, 100, 48, 48, 48, 1, 1};
		areas[2] = {3, 0, 0, 100, 100, 96, 200, 200, 96, 96, 96, 2, 1};
		areas[3] = {4, 0, guidance::Checkpoint, 0, 100, 128, 100, 200, 128, 128, 128, 3, 0};
		areas[4] = {5, 0, 0, 300, 0, 400, 400, 100, 400, 400, 400, 3, 0};
		areas[5] = {6, 0, 0, 600, 0, 800, 700, 100, 800, 800, 800, 3, 0};
		ladders[0] = {10, 32, {50, 100, 128}, {50, 100, 0}, 128, 0, {}, 0};
		ladders[1] = {11, 32, {350, 50, 400}, {50, 150, 128}, 420, 0, {}, 0};
		mesh.areas = areas; mesh.count = 6; mesh.edges = edges; mesh.edgeCount = mesh.edgeCapacity = 3;
		mesh.ladders = ladders; mesh.ladderCount = 2; mesh.ladderLinks = ladderLinks; mesh.ladderLinkCount = 2;
	}
	~RoutingFixture() { navigator.Clear(); }
	bool Prepare() {
		if (!navigator.BeginPrepare(mesh, {-1000, -1000, 0})) return false;
		for (unsigned i = 0; i < 500 && !navigator.prepared; ++i) navigator.PrepareStep(mesh, 1);
		if (!navigator.prepared) return false;
		navigator.Select(navigator.nodes[3].group + 1); return true;
	}
	bool Finish() {
		for (unsigned i = 0; i < 500 && navigator.building; ++i) {
			const unsigned before = navigator.tail;
			navigator.Step(mesh, 1);
			if (navigator.tail > navigator.capacity || navigator.tail > before + 1) return false;
		}
		return !navigator.building;
	}
};

static bool GroundRouteWinsAndRequiredLadderSurvives() {
	RoutingFixture f;
	if (!f.Prepare()) return false;
	auto& n = f.navigator; n.measureLength = true;
	n.Begin(f.mesh, {50, 50, 0});
	if (!f.Finish() || n.state != guidance::State::Route || n.routeLadders || n.routeUnusual || n.routeCount != 4) return false;
	if (n.route[0] != 0 || n.route[1] != 1 || n.route[2] != 2 || n.route[3] != 3 || n.routeLength <= 0) return false;
	// After the ground search has finished, moving to a ladder-only component
	// must resume search once, not permanently report "no path".
	n.Begin(f.mesh, {350, 50, 400});
	if (!f.Finish() || n.state != guidance::State::Route || n.routeLadders != 1 || n.routeCount != 2) return false;
	n.Begin(f.mesh, {50, 50, 0});
	if (n.state != guidance::State::Route || n.routeLadders || n.routeCount != 4) return false;
	n.Begin(f.mesh, {650, 50, 800});
	if (!f.Finish() || n.state != guidance::State::DirectionOnly || n.routeCount) return false;
	const unsigned generation = n.generation;
	for (unsigned i = 0; i < 20; ++i) { n.Begin(f.mesh, {650, 50, 800}); if (n.building || n.generation != generation) return false; }
	n.Select(1); n.Begin(f.mesh, {50, 50, 0});
	return f.Finish() && n.state == guidance::State::AtGoal && n.routeCount == 1 && !n.routeLadders;
}

static bool ValidLadderBeforeExtremeRise() {
	RoutingFixture f;
	f.areas[0].spawn = guidance::PlayerStart; // Keep the direct edge outside checkpoint grouping.
	f.areas[0].firstEdge = 3; // Direct 128-unit rise is the existing unusual edge.
	f.mesh.edgeCount = f.mesh.edgeCapacity = 4;
	if (!f.Prepare()) return false;
	f.navigator.Begin(f.mesh, {50, 50, 0});
	if(!f.Finish()||f.navigator.routeLadders!=1||f.navigator.routeUnusual)return false;
	Vec brush{50,100,64};
	f.navigator.SetGoalHints(f.mesh,nullptr,nullptr,nullptr,nullptr,0,&brush,1);
	f.navigator.Select(0);f.navigator.Begin(f.mesh,{50,50,0},0);
	return f.Finish() && f.navigator.state == guidance::State::Route &&
		f.navigator.routeLadders == 0 && f.navigator.routeUnusual == 1;
}

static bool RequiredLadderWorksFromFirstLocation() {
	RoutingFixture f;
	if (!f.Prepare()) return false;
	f.navigator.Begin(f.mesh, {350, 50, 400});
	return f.Finish() && f.navigator.state == guidance::State::Route &&
		f.navigator.routeLadders == 1 && f.navigator.routeCount == 2;
}

static_assert(items::DefaultLabel(items::Kind::GasCan)==items::Label::GasCan);
static_assert(items::DefaultLabel(items::Kind::IncendiaryAmmo)==items::Label::IncendiaryAmmo);

static bool RouteCostUsesDistanceNotEdgeOrder() {
	RoutingFixture f;
	f.mesh.count=4; f.mesh.ladderLinkCount=0;
	f.areas[0]={1,0,guidance::PlayerStart,0,0,0,100,100,0,0,0,0,2};
	f.areas[1]={2,0,0,100,0,0,200,100,0,0,0,2,1};
	f.areas[2]={3,0,0,100,-500,0,200,100,0,0,0,3,1};
	f.areas[3]={4,0,guidance::Checkpoint,200,0,0,300,100,0,0,0,4,0};
	f.edges[0]=1; f.edges[1]=2; f.edges[2]=3; f.edges[3]=3;
	f.mesh.edgeCount=f.mesh.edgeCapacity=4;
	if(!f.Prepare())return false;
	f.navigator.Begin(f.mesh,{50,50,0});
	return f.Finish()&&f.navigator.routeCount==3&&f.navigator.route[1]==1;
}

static bool GridAndPortalUseEngineGeometry() {
	nav::Area areas[]{
		{1,0,0,-300,-20,0,10,20,0,0,0},
		{2,0,0,10,-20,0,300,20,0,0,0},
		{3,0,0,-40,-20,16,40,20,16,16,16},
		{4,0,0,-2000,-2000,-40,2000,2000,-40,-40,-40},
		{5,0,0,30000,0,0,30200,100,0,0,0}
	};
	nav::Mesh m;m.areas=areas;m.count=_countof(areas);
	if(m.grid.Step(areas,m.count,2)||m.grid.at!=2)return false;
	while(!m.grid.ready&&!m.grid.failed)m.grid.Step(areas,m.count,2);
	unsigned seen=0,count=0;
	m.grid.Query(areas,m.count,-40,-5,30,5,[&](unsigned i){seen|=1u<<i;++count;});
	float z;unsigned area;
	bool floor=nav::FindGround(m,{0,0,0},z,&area)&&area==0&&z==0;
	bool upstairs=nav::FindGround(m,{0,0,18},z,&area)&&area==2&&z==16;
	auto p=guidance::Portal(areas[0],areas[1],1);
	m.grid.Clear();
	return seen==15&&count==4&&floor&&upstairs&&p.x==10&&p.y==0;
}

static bool ExplicitExitAndFinaleStageWin() {
	RoutingFixture f;
	f.areas[0].spawn=guidance::PlayerStart;
	f.areas[1].spawn=guidance::Checkpoint;
	f.areas[2].spawn=guidance::Finale;
	f.areas[4].spawn=guidance::Rescue;
	if(!f.Prepare())return false;
	auto& n=f.navigator;
	n.Select(0);
	n.Begin(f.mesh,{50,50,0},0);
	if(!f.Finish()||n.selected!=n.nodes[1].group||n.state!=guidance::State::Route)return false;
	const auto generation=n.generation;
	n.Select(0);
	if(n.generation!=generation)return false;
	Vec exit{150,50,48},radio{150,150,96};
	n.SetGoalHints(f.mesh,&exit,&radio,nullptr);n.Select(0);
	if(n.targetArea!=1)return false;
	n.vehicleReady=true;n.Select(0);
	return n.selected>=0&&n.goals[n.selected].rescue;
}

static bool AutoSkipsUnreachableAndHonorsManual() {
	RoutingFixture f;
	f.areas[1].spawn=guidance::Checkpoint;
	f.areas[0].edgeCount=0; // only the ladder to area 3 remains
	if(!f.Prepare())return false;
	auto& n=f.navigator;
	n.Select(0);n.Begin(f.mesh,{50,50,0},0);
	if(!f.Finish()||n.state!=guidance::State::Route||n.selected!=n.nodes[3].group)return false;
	n.Select(n.nodes[1].group+1);n.Begin(f.mesh,{50,50,0},0);
	if(!f.Finish()||n.selected!=n.nodes[1].group||n.state!=guidance::State::DirectionOnly)return false;
	n.Select(0);n.Begin(f.mesh,{50,50,0},0);
	return f.Finish()&&n.selected==n.nodes[3].group;
}

static bool NoRescueDoesNotLeadBackToTheRadio() {
	RoutingFixture f;f.areas[3].spawn=guidance::Finale;
	if(!f.Prepare())return false;
	auto& n=f.navigator;n.vehicleReady=false;n.Select(0);
	if(n.selected<0||!n.goals[n.selected].finale)return false;
	n.vehicleReady=true;n.Select(0);
	return n.selected<0&&n.state==guidance::State::NoRescue;
}

static bool VehicleChoiceIgnoresAnIsolatedRescueRegion() {
	RoutingFixture f;
	f.areas[1].spawn=f.areas[2].spawn=f.areas[4].spawn=guidance::Rescue;
	f.mesh.ladderLinkCount=0;
	if(!f.Prepare())return false;
	auto& n=f.navigator;n.vehicleReady=true;n.Select(0);
	return n.rescueArea==1&&n.targetArea==1&&n.goals[n.selected].rescue;
}

static bool ExplicitExitWinsOverMidMapEntryAnchor() {
	RoutingFixture f;
	f.areas[0].spawn=0;
	auto& n=f.navigator;
	Vec exit{50,150,128};
	if(!n.BeginPrepare(f.mesh,exit))return false;
	while(n.preparePhase)n.PrepareStep(f.mesh);
	if(n.startGoal<0)return false;
	n.SetGoalHints(f.mesh,&exit,nullptr,nullptr);n.Select(0);
	return n.selected==n.startGoal&&n.targetArea==3;
}

static bool LateLiftAndOrdinaryFlow() {
	RoutingFixture f;
	f.mesh.ladderLinkCount=0;f.areas[0].edgeCount=0;
	f.areas[0].flags=f.areas[3].flags=guidance::Elevator;
	if(!f.Prepare())return false;
	auto& n=f.navigator;
	n.Begin(f.mesh,{50,50,0},0);
	if(!f.Finish()||n.routeCount)return false;
	n.ConnectLift(f.mesh,{50,100,0},{50,100,128},{50,100,0},nullptr,0);
	n.Select(0);n.Begin(f.mesh,{50,50,0},0);
	if(!f.Finish()||n.routeCount!=2||!n.links[n.RouteEdge(0)].lift)return false;
	RoutingFixture r;
	if(!r.Prepare())return false;
	Vec flow{150,50,48};
	auto& v=r.navigator;v.SetGoalHints(r.mesh,nullptr,nullptr,&flow);
	v.Select(0);v.Begin(r.mesh,{50,50,0},0);
	return r.Finish()&&v.routeCount==2&&v.route[1]==1;
}

static bool AutoRecoversFromIsolatedExit() {
	RoutingFixture f;
	f.areas[1].spawn=guidance::Checkpoint;f.areas[0].edgeCount=0;
	if(!f.Prepare())return false;
	auto& n=f.navigator;Vec exit=guidance::Center(f.areas[1]);
	n.SetGoalHints(f.mesh,&exit,nullptr,nullptr);n.Select(0);
	n.Begin(f.mesh,{50,50,0},0);
	if(!f.Finish()||n.routeCount!=2||n.selected!=n.nodes[3].group)return false;
	auto generation=n.generation;
	n.Select(0);n.Begin(f.mesh,{50,50,0},0);
	return generation==n.generation&&!n.building;
}

static bool CorridorAndTemporaryBlock() {
	RoutingFixture f;
	f.mesh.ladderLinkCount=0;f.mesh.count=4;
	for(auto& a:f.areas)a.z1=a.z2=a.zNE=a.zSW=0;
	f.areas[0].dirEnd[1]=1;f.areas[0].dirEnd[2]=2;
	f.areas[0].edgeCount=2;f.areas[0].spawn=guidance::PlayerStart;
	f.edges[0]=1;f.edges[1]=3;f.edges[2]=2;f.edges[3]=2;
	f.areas[1].firstEdge=2;f.areas[1].dirEnd[2]=1;
	f.areas[2].edgeCount=0;f.areas[2].spawn=guidance::Checkpoint;
	f.areas[3].firstEdge=3;f.areas[3].edgeCount=1;f.areas[3].dirEnd[1]=1;f.areas[3].spawn=0;
	f.mesh.edgeCount=f.mesh.edgeCapacity=4;
	if(!f.Prepare())return false;
	auto& n=f.navigator;n.Select(0);n.Begin(f.mesh,{50,50,0},0);
	if(!f.Finish()||n.routeCount!=3)return false;
	const auto first=n.route[1],generation=n.generation;
	unsigned rays=0;
	auto wall=[&](Vec a,Vec b){++rays;return int(first==1?b.x>a.x:b.y>a.y);};
	for(unsigned t=400;t<=1600;t+=400){
		rays=0;n.CheckPassage(f.mesh,t,wall);
		if(rays>2||(t<1600&&first!=n.route[1]))return false;
	}
	if(n.routeCount!=3||n.route[1]==first||n.route[2]!=2||generation!=n.generation)return false;
	n.CheckPassage(f.mesh,2000,[](Vec,Vec){return 0;});
	if(n.route[1]!=first||n.bypass!=nav::Invalid)return false;
	// A straight corridor with two unequal portals.
	RoutingFixture r;r.mesh.ladderLinkCount=0;
	for(unsigned i=0;i<4;++i){
		auto& a=r.areas[i];a.x1=100.f*i;a.x2=a.x1+100;a.y1=0;a.y2=100;
		a.z1=a.z2=a.zNE=a.zSW=0;a.dirEnd[1]=1;
	}
	if(!r.Prepare())return false;
	r.navigator.Begin(r.mesh,{50,20,0},0);
	if(!r.Finish()||r.navigator.routeCount!=4)return false;
	Vec p=r.navigator.Crossing(r.mesh,0);
	return p.x==100&&p.y>=12&&p.y<40;
}

int main() {
	if(!LateLiftAndOrdinaryFlow())return 21;
	if(!AutoRecoversFromIsolatedExit())return 22;
	if(!CorridorAndTemporaryBlock())return 23;
	if(!AutoSkipsUnreachableAndHonorsManual())return 13;
	const controls::Settings defaults{};
	const auto& style=controls::specs[controls::StyleIndex];
	if (defaults.style!=2 || style.minimum!=0 || style.maximum!=3) {
		std::fprintf(stderr, "Minimap style default or range changed\n"); return 14;
	}
	if (defaults.refreshFps != 10 || controls::specs[controls::RefreshIndex].maximum != 120) {
		std::fprintf(stderr, "NAV refresh default/range changed unexpectedly\n"); return 6;
	}
	if (!ParserRespectsEdgeBudget()) {
		std::fprintf(stderr, "NAV parser exceeded one-step edge budget\n");
		return 1;
	}
	if (!GraphPreparationRespectsEdgeBudget()) {
		std::fprintf(stderr, "NAV graph preparation exceeded one-step edge budget\n");
		return 2;
	}
	if (!GroundRouteWinsAndRequiredLadderSurvives()) {
		std::fprintf(stderr, "NAV must prefer ground detours, retain required ladders and resume without repeated search\n"); return 3;
	}
	if (!ValidLadderBeforeExtremeRise()) {
		std::fprintf(stderr, "NAV must avoid extreme rises and exclude infected ladders\n"); return 4;
	}
	if (!RequiredLadderWorksFromFirstLocation()) {
		std::fprintf(stderr, "NAV must retain necessary ladders at the initial location\n"); return 5;
	}
	if (!RouteCostUsesDistanceNotEdgeOrder()) {std::fprintf(stderr,"NAV chose a longer equal-hop route\n");return 7;}
	if(!GridAndPortalUseEngineGeometry())return 8;
	if(!ExplicitExitAndFinaleStageWin())return 9;
	if(!VehicleChoiceIgnoresAnIsolatedRescueRegion())return 10;
	if(!ExplicitExitWinsOverMidMapEntryAnchor())return 12;
	if(!NoRescueDoesNotLeadBackToTheRadio())return 11;
	std::puts("NAV budgets, routing, areas, exits and finale stages passed");
	return 0;
}
