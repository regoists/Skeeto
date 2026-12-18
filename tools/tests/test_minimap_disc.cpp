#include "navigation/skeeto_navigation/minimap_ui.h"
#include <cstdio>

using namespace minimap;

// Keep the label geometry test independent of the game's artwork and Surface.
bool supplyradar::MinimapIconSize(unsigned, int, int&, int&) { return false; }

static float Distance(Point p) {
	const float dx = p.x - Center, dy = p.y - Center;
	return Root(dx * dx + dy * dy);
}

static bool RootIsAccurate() {
	for (float x = 0.25f; x < 200000.f; x *= 1.7f) {
		const float r = Root(x), error = r * r - x;
		if ((error < 0 ? -error : error) > x * 1e-4f) return false;
	}
	return Root(0) == 0;
}

static minimap::Display screen;

static bool MaskIsDisc() {
	static unsigned white[DetailedPixels * DetailedPixels];
	for(auto& pixel:white)pixel=Color(255,255,255);
	for(int size : {160,299,320,321,419,420,480,481,640,641,960,1200}){
		View v{};
		screen.Resolve(white,WantsDetailedRaster(size)?DetailedPixels:Pixels,size,v);
		const int side=screen.side,pitch=screen.tiers[screen.Tier(size)];
		if(side!=Limit(size,1,960)||pitch<side)return false;
		int partial=0;
		for(int y=0;y<side;++y)for(int x=0;x<side;++x){
			const float dx=x+.5f-side*.5f,dy=y+.5f-side*.5f;
			const float depth=Rim*side/Pixels-Root(dx*dx+dy*dy);
			const unsigned c=screen.rgba[y*pitch+x],a=c>>24;
			if(depth<-.75f&&c)return false;
			if(depth>.75f&&a!=255)return false;
			if(a&&a<255)++partial;
			if(c!=screen.rgba[y*pitch+side-1-x]||c!=screen.rgba[x*pitch+y])return false;
		}
		if(partial<side*2||screen.rgba[(side/2)*pitch+side/2]!=0xffffffffu)return false;
	}
	return true;
}

static bool DenseIconsKeepTheirAnchors() {
	Scene scene;
	scene.view.Prepare();
	items::Snapshot s;
	s.markers[0]={{0,0,0},items::Kind::Medical,1,0,items::Label::Medical};
	s.markers[1]={{1,0,0},items::Kind::Medical,2,1,items::Label::Medical};
	s.markers[2]={{40,0,0},items::Kind::Ammo,3,1600,items::Label::Ammo};
	s.markers[3]={{500,0,0},items::Kind::Medical,4,250000,items::Label::Medical};
	s.count=4;
	LabelLayout icons;
	icons.Build(scene,s,nullptr,320,14,true);
	if(icons.count!=3||icons.labels[0].copies!=2||icons.labels[1].copies!=1)return false;
	if(icons.labels[0].box.w>=icons.labels[2].box.w)return false;
	for(int i=0;i<icons.count;++i){
		const auto& l=icons.labels[i];
		if(l.box.x+l.box.w/2!=l.anchorX||l.box.y+l.box.h/2!=l.anchorY)return false;
	}
	s.count=1;
	icons.Build(scene,s,nullptr,320,14,true);
	if(icons.count!=1||icons.labels[0].copies!=1||icons.labels[0].box.w!=20)return false;
	s.count=2;
	s.markers[1].position.z=90;
	icons.Build(scene,s,nullptr,320,14,true);
	return icons.count==2&&icons.labels[0].copies==1;
}

static bool ClampStaysInside() {
	const Point samples[] = {{-5000, 30}, {160, -900}, {9000, 9000}, {170, 160}, {Center, Center}};
	for (const Point p : samples) {
		bool clamped = false;
		const Point at = ClampShape(p, 0, TeamRadius, &clamped);
		if (Distance(at) > TeamRadius + .01f) return false;
		if (clamped != (Distance(p) > TeamRadius)) return false;
		// Square: the clamped point is a fixed point of the clamp and stays in the box.
		bool again = false; (void)again;
		const Point sq = ClampShape(p, 1, TeamRadius, &again), sq2 = ClampShape(sq, 1, TeamRadius, &again);
		if (Distance({sq2.x - sq.x + Center, sq2.y - sq.y + Center}) > .01f || sq.x < Center - TeamRadius - .01f || sq.x > Center + TeamRadius + .01f || sq.y < Center - TeamRadius - .01f || sq.y > Center + TeamRadius + .01f) return false;
	}
	return true;
}

static View MakeView(bool rotate, float yaw, int style, int shape = 0) {
	View v;
	v.shape = shape;
	v.player = {100, 200, 0};
	v.yaw = yaw;
	v.range = 1200;
	v.rotate = rotate;
	v.style = style;
	v.Prepare();
	return v;
}

static bool NorthBadgeInsideTicks() {
	for (int shape = 0; shape < 2; ++shape)
		for (int rotate = 0; rotate < 2; ++rotate)
			for (float yaw = -180; yaw <= 180; yaw += 15) {
				View v = MakeView(rotate != 0, yaw, 0, shape);
				for (float scale = 2.f / 3; scale <= 2.f; scale += .25f) {
					v.markerScale = scale;
					const Point n = NorthPoint(v);
					const float b = NorthBadge(scale) + 1;
					for (int k = 0; k < 8; ++k) {
						const float ox = k < 4 ? (k == 0 ? b : k == 1 ? -b : 0) : (k & 1 ? .707f : -.707f) * b, oy = k < 4 ? (k == 2 ? b : k == 3 ? -b : 0) : (k & 2 ? .707f : -.707f) * b;
						bool out = false;
						ClampShape({n.x + ox, n.y + oy}, shape, TickOuter, &out);
						if (out) return false;
					}
				}
			}
	return true;
}

static Raster raster;

static bool EdgeBearingsAndNorthClearance() {
	for (int shape = 0; shape < 2; ++shape) {
		View v = MakeView(false, 0, 0, shape);
		bool edge = false;
		const Point p = TeamPoint(v, v.player + Vec{6000, 3000, 0}, &edge);
		if (!edge || nav::Abs((Center - p.y) * 2 - (p.x - Center)) > .01f) return false;
		const Vec nearby = v.player + Vec{100, 100, 0};
		const Point actual = TeamPoint(v, nearby, &edge), expected = v.Project(nearby.x, nearby.y);
		if (edge || actual.x != expected.x || actual.y != expected.y) return false;
		guidance::Navigator n;
		n.selected = 0;
		n.goals[0].position = v.player + Vec{0, 6000, 0};
		for (float k : {2.f/3, 1.f, 2.f}) {
			v.markerScale = k;
			const Point north = NorthPoint(v), goal = TargetPoint(v, n, &edge);
			if (!edge || goal.y - north.y < NorthBadge(k) + 18*k) return false;
			const Point teammate = TeamPoint(v, n.Target(), &edge);
			if (!edge || teammate.y - north.y < NorthBadge(k) + 11*k) return false;
		}
	}
	return true;
}

static bool ShortRouteJoinsKeepTheirFill() {
	nav::Area areas[8]{};
	guidance::Node nodes[8]{};
	guidance::BackLink links[7]{};
	for (unsigned i=0; i<8; ++i) {
		areas[i].x1=float(i)*2;
		areas[i].x2=areas[i].x1+2;
		areas[i].y1=-8; areas[i].y2=8;
		nodes[i].edge=i;
		if(i<7)links[i].direction=1;
	}
	nav::Mesh mesh;
	mesh.areas=areas; mesh.count=8;
	guidance::Navigator n;
	n.selected=0; n.goalCount=1; n.nodes=nodes; n.links=links; n.linkCount=7;
	n.state=guidance::State::Route; n.routeCount=8;
	for(unsigned i=0;i<8;++i)n.route[i]=i;
	n.goals[0].position={100,0,0};
	View v{}; v.rotate=false; v.range=152; v.Prepare();
	for(auto& pixel:raster.rgba)pixel=Color(0,0,0);
	raster.Navigation(mesh,v,n);
	const unsigned fill=raster.rgba[160*Pixels+190];
	if ((fill&255)>=((fill>>8)&255) || ((fill>>8)&255)<128) return false;
	for(int x=161;x<178;++x)if(raster.rgba[160*Pixels+x]!=fill)return false;
	return true;
}

static bool ComposeHonoursMask() {
	nav::Mesh mesh;
	const Vec teammates[] = {{100, 200 + 5000, 0}, {100 + 200, 200, 0}};
	for (int shape = 0; shape < 2; ++shape)
	for (int style = 0; style < 4; ++style)
		for (int rotate = 0; rotate < 2; ++rotate) {
			const View v = MakeView(rotate != 0, 37, style, shape);
			raster.Build(mesh, v, teammates, 2);
			screen.Resolve(raster.rgba,Pixels,Pixels,v);
			for(int y=0;y<Pixels;++y)for(int x=0;x<Pixels;++x){
				const unsigned pixel=screen.rgba[y*Pixels+x];
				bool outside=false;
				ClampShape({x+.5f,y+.5f},shape,Rim+1,&outside);
				if(outside&&pixel)return false;
				ClampShape({x+.5f,y+.5f},shape,Rim-1,&outside);
				if(!outside&&(pixel>>24)!=255)return false;
			}
		}
	return true;
}

static bool LabelsStayInsideDisc() {
	Scene scene;
	scene.view = MakeView(true, 90, 0);
	items::Snapshot snapshot;
	const float range = scene.view.range;
	int entity = 1;
	for (float dx = -range * 1.3f; dx <= range * 1.3f; dx += range / 5)
		for (float dy = -range * 1.3f; dy <= range * 1.3f; dy += range / 5) {
			if (snapshot.count >= items::Capacity) break;
			snapshot.markers[snapshot.count++] = {{scene.view.player.x + dx, scene.view.player.y + dy, 0}, items::Kind::Medical, entity++, dx * dx + dy * dy, items::Label::Medical};
		}
	static LabelLayout layout;
	const int sizes[] = {180, 260, 480};
	const bool modes[] = {false, true};
	for (int shape = 0; shape < 2; ++shape) {
		scene.view.shape = shape;
		for (bool icons : modes) for (int size : sizes) {
			layout.Clear();
			layout.Build(scene, snapshot, nullptr, size, 14, icons);
			for (int i = 0; i < layout.count; ++i) {
				const auto& label = layout.labels[i];
				const Box bounds = icons ? Box{label.anchorX, label.anchorY, 1, 1} : label.box;
				if (!InsideShape(bounds, size, shape, TickOuter - 2)) return false;
			}
			if (!layout.count || !layout.outside) return false;
		}
	}
	return true;
}

static bool StrokeCoverage() {
	const unsigned background = 0x34000000u;
	const unsigned white = Color(255, 255, 255);
	for (auto& pixel : raster.rgba) pixel = background;
	raster.Line({-10000, -10000}, {10000, 10000}, white);
	if (raster.rgba[80 * Pixels + 80] != (background | 0xffffffu)) return false;
	const unsigned edge = raster.rgba[80 * Pixels + 81];
	if (edge == background || edge == (background | 0xffffffu)) return false;
	if (edge != raster.rgba[81 * Pixels + 80] || raster.rgba[80 * Pixels + 82] != background) return false;
	raster.Dot({160.5f, 100.5f}, white, 3);
	if (raster.rgba[100 * Pixels + 160] != (background | 0xffffffu)) return false;
	const unsigned corner = raster.rgba[102 * Pixels + 163];
	if (corner == background || corner == (background | 0xffffffu)) return false;
	for (unsigned pixel : raster.rgba) if ((pixel >> 24) != (background >> 24)) return false;
	return raster.rgba[0] == background;
}

static bool TerrainContoursBlend() {
	nav::Area floor{1, 0, 0, -250, -170, 0, 450, 530, 0, 0, 0};
	nav::Mesh mesh;
	mesh.areas = &floor;
	mesh.count = 1;
	for (int style = 0; style < 4; ++style) {
		const View view = MakeView(true, 37, style);
		raster.BuildTerrain(mesh, view);
		if (raster.activeAreas != 1 || raster.budgetExceeded) return false;
		const unsigned clear = raster.rgba[0];
		const unsigned inside = raster.rgba[160 * Pixels + 160];
		// Check the real terrain samples, before markers and the display mask.
		if (style==SurveyStyle && ((inside&255)<220 || (inside&255)<=(clear&255))) return false;
		if (style==BloomStyle && ((inside&255)<200 || (inside&255)<=((inside>>16)&255))) return false;
		if (inside == clear || raster.terrain[160 * Pixels + 160] != inside) return false;
		int softened = 0;
		for (int i = 0; i < Pixels * Pixels; ++i) {
			if ((raster.terrain[i] >> 24) != 255) return false;
			if (!raster.coverage[i] && raster.rgba[i] == clear && raster.terrain[i] != clear) ++softened;
		}
		if (!softened || raster.terrain[0] != clear) return false;
		raster.Compose(mesh, view);
		screen.Resolve(raster.rgba,Pixels,Pixels,view);
		if (screen.rgba[0] != 0) return false;
	}
	return true;
}

static bool HigherResolutionPreservesProjection() {
	static RasterAt<DetailedPixels> detailed;
	if (WantsDetailedRaster(300) || WantsDetailedRaster(Pixels)
		|| !WantsDetailedRaster(Pixels + 1) || !WantsDetailedRaster(600)) return false;
	nav::Area area{1, 0, 0, -250, -170, 0, 450, 530, 0, 0, 0};
	nav::Mesh mesh;
	mesh.areas = &area;
	mesh.count = 1;
	for (int shape = 0; shape < 2; ++shape)
	for (int style = 0; style < 4; ++style) {
		const View view = MakeView(true, 37, style, shape);
		raster.Build(mesh, view);
		detailed.Build(mesh, view);
		screen.Resolve(detailed.rgba,DetailedPixels,DetailedPixels,view);
		for(int i=0;i<DetailedPixels*DetailedPixels;++i){
			const int x=i%DetailedPixels,y=i/DetailedPixels;
			const unsigned a=screen.rgba[i]>>24;
			if(a!=(screen.rgba[(DetailedPixels-1-y)*DetailedPixels+x]>>24))return false;
		}
		if (detailed.activeAreas != raster.activeAreas || detailed.budgetExceeded) return false;
		const int center = DetailedPixels / 2;
		if (detailed.coverage[center * DetailedPixels + center] != 2 || screen.rgba[0]) return false;
		// Real extra terrain samples while retaining about the same logical area.
		if (detailed.pixelWork < raster.pixelWork * 21 / 10
			|| detailed.pixelWork > raster.pixelWork * 24 / 10) return false;
	}
	return true;
}

template<int Size>
static bool DetailConnectivity() {
	static RasterAt<Size> map;
	View view{};
	for(int y=30;y<43;++y)for(int x=30;x<43;++x)map.coverage[y*Size+x]=2;
	// Two corner-touching voids are separate four-connected holes.
	map.coverage[33*Size+33]=map.coverage[34*Size+34]=0;
	// This inward notch is connected to the exterior by a horizontal run.
	for(int x=30;x<33;++x)map.coverage[36*Size+x]=0;
	// Offset adjacent runs form one small island. The center island is kept.
	map.coverage[100*Size+100]=map.coverage[100*Size+101]=map.coverage[101*Size+101]=2;
	map.coverage[(Size/2)*Size+Size/2]=2;
	map.ClassifyDetail(view);
	return map.softenedHoles==2 && map.softenedIslands==1
		&& map.detail[33*Size+33]==2 && map.detail[34*Size+34]==2
		&& map.detail[36*Size+32]==1 && map.detail[100*Size+100]==3
		&& map.detail[101*Size+101]==3 && map.detail[(Size/2)*Size+Size/2]==1;
}

static bool WalkableTerrainKeepsItsHeightContinuity() {
	nav::Area areas[] = {
		{1,0,0,-100,-80,0,0,80,0,0,0,0,1},
		{2,0,0,0,-80,0,320,80,145,145,0,1,3},
		{3,0x1000,0,320,-80,158,430,80,190,190,158,4,1},
		{4,0,0,430,-80,205,530,80,205,205,205},
		{5,0,0,40,100,210,310,250,210,210,210},
		{6,0,0,100,-75,280,170,75,280,280,280},
	};
	unsigned edges[]{1,0,2,5,3};
	nav::Mesh mesh;mesh.areas=areas;mesh.count=_countof(areas);mesh.edges=edges;mesh.edgeCount=_countof(edges);
	View v{};v.player={-60,0,0};v.rotate=false;v.range=720;v.Prepare();
	nav::FloorTracker floor;
	v.ground=floor.Update(mesh,v.player);
	v.groundArea=floor.area;
	auto level=[&](float x,float y){const auto p=v.Project(x,y);return raster.coverage[int(p.y)*Pixels+int(p.x)];};
	raster.BuildTerrain(mesh,v);
	if (floor.area!=0||level(270,0)!=2||level(400,0)!=2||level(490,0)!=2||level(150,180)!=1) return false;
	if (raster.WalkConnected(5)) return false; // overlapping stacked platform, even with a bad NAV link
	// The navigation overlay also reaches the upper ramp before the player moves.
	guidance::Navigator route;
	guidance::Node nodes[4]{};
	guidance::BackLink links[3]{};
	for(unsigned i=0;i<3;++i){nodes[i].edge=i;links[i].direction=1;}
	route.links=links;route.linkCount=3;
	route.nodes=nodes;route.selected=0;route.goalCount=1;route.state=guidance::State::Route;
	route.goals[0].position={495,0,205};
	route.route[0]=0;route.route[1]=1;route.route[2]=2;route.route[3]=3;route.routeCount=4;
	const Point upperRamp=v.Project(295,0);
	const int at=int(upperRamp.y)*Pixels+int(upperRamp.x);
	raster.Compose(mesh,v);
	const unsigned terrainOnly=raster.rgba[at];
	raster.Compose(mesh,v,nullptr,0,&route);
	if (raster.rgba[at]==terrainOnly) return false;
	v.band=224;
	raster.BuildTerrain(mesh,v);
	return level(150,180)==2; // the explicit window can still widen unrelated floor visibility
}

int main() {
	if(!DenseIconsKeepTheirAnchors())return 14;
	if (!WalkableTerrainKeepsItsHeightContinuity()) return 11;
	if (!EdgeBearingsAndNorthClearance()) { std::fprintf(stderr, "Edge bearing or north clearance lost\n"); return 12; }
	if (!ShortRouteJoinsKeepTheirFill()) { std::fprintf(stderr, "Route joins broke up\n"); return 13; }
	if (!RootIsAccurate()) { std::fprintf(stderr, "Root lost precision\n"); return 1; }
	if (!MaskIsDisc()) { std::fprintf(stderr, "Disc mask leaks outside the rim\n"); return 2; }
	if (!ClampStaysInside()) { std::fprintf(stderr, "Disc clamp left the radius\n"); return 3; }
	if (!NorthBadgeInsideTicks()) { std::fprintf(stderr, "North badge crosses the tick ring\n"); return 4; }
	if (!ComposeHonoursMask()) { std::fprintf(stderr, "Compose wrote outside the disc\n"); return 5; }
	if (!LabelsStayInsideDisc()) { std::fprintf(stderr, "Supply labels left the disc\n"); return 6; }
	if (!StrokeCoverage()) { std::fprintf(stderr, "Minimap stroke coverage or opacity changed unexpectedly\n"); return 7; }
	if (!TerrainContoursBlend()) { std::fprintf(stderr, "Minimap terrain contour or coverage changed unexpectedly\n"); return 8; }
	if (!HigherResolutionPreservesProjection()) { std::fprintf(stderr, "480px minimap projection or mask changed unexpectedly\n"); return 9; }
	if (!DetailConnectivity<Pixels>() || !DetailConnectivity<DetailedPixels>()) { std::fprintf(stderr, "Minimap terrain connectivity changed unexpectedly\n"); return 10; }
	std::puts("Minimap silhouette, labels, strokes and 320/480px terrain projection passed");
	return 0;
}
