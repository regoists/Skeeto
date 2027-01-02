"""Offline fixture for the production Tank rock HUD and settings."""
import _fixture_paths
import tempfile
from pathlib import Path

from test_support.harness import compile_run


SOURCE = r"""
#include <Windows.h>
DWORD tick = 1000;
DWORD TestTick() { return tick; }
#define GetTickCount TestTick
#include "hud/world/skeeto_tank_rock_path.cpp"
#undef GetTickCount
#include "settings/skeeto_settings_registry.cpp"
#include "settings/skeeto_settings_fields.cpp"
#include "test_support/settings_capture.h"
#include "settings/skeeto_tank_rock_path_settings.cpp"
#include <cassert>
#include <limits>

struct Ent {
	unsigned handle = 0;
	short model = 0;
	int effects = 0, thrower = 0, team = 0, zombie = 0;
	unsigned parent = 0;
	float sim = 0;
	Vec origin{}, launch{}, vel{};
};
void Log(const char*, ...) {}
Ent tank, rock, prop;
bool dormant = false, haveTrace = true, removed = false;
bool g_optWorldRockSkeet = false;
int notices = 0, anchored = 0;
float anchorX = 0;
void WorldNoticeSetRockSkeet(const float* world) {
	++notices;
	if (world) { ++anchored; anchorX = world[0]; }
}
int traces = 0, lines = 0, lookups = 0;
enum class Terrain { Near, Empty, Wall, Floor, StartSolid };
Terrain terrain = Terrain::Near;
int lastLineX = 0;
int g_offTeam = offsetof(Ent,team), g_offZombieClass = offsetof(Ent,zombie);
void* g_entlist = &rock;
RecvTable tbl{nullptr, 0, nullptr, "DT_BaseCSGrenadeProjectile"};
RecvTable other{nullptr, 0, nullptr, "DT_MolotovProjectile"};
ClientClass cls{nullptr, nullptr, "CBaseCSGrenadeProjectile", &tbl};
ClientClass nonRock{nullptr, nullptr, "CMolotovProjectile", &other};

const unsigned* __fastcall Ref(void* object, void*) { return &static_cast<Ent*>(object)->handle; }
int __fastcall Model(void*, void*, const char* name) { return std::strstr(name,"concrete") ? 55 : 56; }
void* VGet(void* p, int i) {
	return i == 2 ? (p == &prop ? reinterpret_cast<void*>(Model) : reinterpret_cast<void*>(Ref)) : nullptr;
}
bool IsExec(void* p) { return p != nullptr; }
void* GetIface(const char*, const char*) { return &prop; }
ClientClass* EntClientClass(int i) {
	++lookups;
	return i == 5 ? &cls : i == 7 ? &nonRock : nullptr;
}
int EntHighestIndex() { return 7; }
void* EntGet(int i) { return i == 5 && !removed ? &rock : nullptr; }
bool EntNetDormant(int i) { return i == 5 && dormant; }
void* EntFromHandle(int h) { return (h & 0xfff) == 1 ? &tank : nullptr; }
int FindOffset(RecvTable* t, const char* key) {
	assert(t == &tbl);
	#define FIELD(name, field) if (std::strcmp(key, name) == 0) return offsetof(Ent, field);
	FIELD("m_hThrower", thrower)
	FIELD("m_vecOrigin", origin)
	FIELD("m_vecVelocity", vel)
	FIELD("m_vInitialVelocity", launch)
	FIELD("m_nModelIndex", model)
	FIELD("m_fEffects", effects)
	FIELD("moveparent", parent)
	FIELD("m_flSimulationTime", sim)
	#undef FIELD
	return -1;
}
void* CvarFind(const char*) { return &prop; }
bool CvarReadPair(void*, int*, float* value) { *value = 800.f; return true; }
bool EngTraceLineWorld(const float* from, const float* to, unsigned, TraceResultPod* out) {
	const int step = ++traces;
	out->fraction = 1.f;
	if (terrain == Terrain::Near && step == 3) out->fraction = .5f;
	if (terrain == Terrain::Wall && from[0] < 700.f && to[0] >= 700.f)
		out->fraction = (700.f - from[0]) / (to[0] - from[0]);
	if (terrain == Terrain::Floor && from[2] > 0.f && to[2] <= 0.f)
		out->fraction = from[2] / (from[2] - to[2]);
	if (terrain == Terrain::StartSolid) out->startsolid = true;
	return haveTrace;
}
bool MenuEnsureSurf() { return true; }
bool SurfGetScreenSize(int* w, int* h) { *w = 1920; *h = 1080; return true; }
void SurfColor(int,int,int,int) {}
int contactX=-1;
void SurfFill(int x,int,int end,int){contactX=(x+end)/2;}
void SurfLine(int,int,int x1,int) { ++lines; lastLineX = x1; }
bool EngWorldToScreen(const float* a, float* x, float* y, int, int, float* depth) {
	assert(!depth);
	*x = a[0]; *y = a[2]; return true;
}
void frame(bool visible = true, unsigned map = 1) {
	tick += 50;
	TankRockPathPump(visible, map);
	TankRockPathPaint();
}
int main() {
	assert(!TankRockPathEnabled());
	frame();
	assert(lookups == 0 && traces == 0 && lines == 0);
	SkeetoSettingsLoadLine("world_tank_rock_path=1");
	assert(TankRockPathEnabled());
	FILE* temp = nullptr;
	assert(tmpfile_s(&temp) == 0 && temp);
	assert(WriteRegisteredSettingsForFixture(temp));
	rewind(temp);
	char text[40]{};
	assert(fgets(text, sizeof text, temp) && std::strcmp(text,"world_tank_rock_path=1\n") == 0);
	fclose(temp);

	tank.handle = 0x6001; tank.team = 3; tank.zombie = 8;
	rock.handle = 0x4005; rock.thrower = 0x6001;
	rock.model = 55; rock.sim = 1.f; rock.origin = {10, 11, 12};
	rock.parent = tank.handle; rock.launch = {400,0,0}; rock.vel = rock.launch;
	frame();
	assert(state.tracks[0].index == 0 && lines == 0); // Held rock
	rock.parent = ~0u; rock.launch = {};
	frame();
	assert(state.tracks[0].index == 0); // Not released
	rock.launch = rock.vel;
	rock.model = 57;
	frame();
	assert(state.tracks[0].index == 0); // Unknown model
	rock.model = 56;
	tank.handle = 0x7001;
	frame();
	assert(state.tracks[0].index == 0); // Reused thrower slot
	tank.handle = 0x6001;
	frame();
	assert(state.tracks[0].trailCount == 1 && lines == 0);
	rock.sim += .05f;
	rock.origin = {30,11,11.6f}; rock.vel = {400,0,-16};
	frame();
	assert(state.tracks[0].trailCount == 2 && state.tracks[0].predictedCount == 4);
	assert(traces == 3 && lines == 4 * (5 + 3)); // one solid plus three clipped dashes: outline and core
	rock.sim += .05f;
	rock.origin = {28,11,11.f}; rock.vel = {-700,0,8};
	frame();
	assert(state.tracks[0].predictedCount == 0); // rebound/discontinuity, not a guessed arc
	rock.sim += .05f;
	rock.origin = {-7,11,11.f}; rock.vel = {-700,0,-8};
	haveTrace = false;
	frame();
	assert(state.tracks[0].predictedCount == 1); // trace unavailable: only the observed trail
	const int before = lines;
	tick += kFreshMs;
	frame();
	assert(lines == before); // unchanged packet expires the render
	rock.handle = 0x5005;
	frame();
	assert(state.tracks[0].handle == rock.handle && state.tracks[0].trailCount == 1);
	dormant = true;
	frame();
	assert(state.tracks[0].index == 0);
	dormant = false;
	frame(true,2);
	assert(state.map == 2 && state.tracks[0].trailCount == 1);
	frame(false,2);
	assert(!state.active && state.tracks[0].index == 0);
	SkeetoSettingsResetAll();
	assert(!TankRockPathEnabled());
	frame();
	assert(!state.active);
	assert(!Released(0, {std::numeric_limits<float>::quiet_NaN(),0,0}));
	assert(!Continuous({0,0,0},{5000,0,0},.05f));
	assert(!Continuous({0,0,0},{1,0,0},-.05f));
	assert(!Continuous({0,0,0},{1,0,0},.4f));
	// Start 500 units above the floor. At this velocity both terrain hits are
	// outside the previous 0.6-second window.
	state.gravity = 320.f;
	const Sample incoming{0x4005, {20, 10, 500}, {400, 0, -16}, 1.05f};
	Track seed{};
	seed.time = 1.f;
	seed.updated = tick;
	seed.trail[0] = {0, 10, 500.4f};
	seed.trailCount = 1;
	const auto predict = [&](Terrain next) {
		terrain = next;
		haveTrace = true;
		traces = 0;
		Track path = seed;
		Update(path, incoming, tick);
		return path;
	};
	const auto wall = predict(Terrain::Wall);
	assert(wall.predictedCount > 9 && traces <= 24);
	const Vec atWall = wall.predicted[wall.predictedCount - 1];
	assert(wall.predictedImpact && std::fabs(atWall.x - 700.f) < .01f);
	DrawRockPath(wall.predicted, wall.predictedCount, 1920, 1080, true, wall.predictedImpact);
	assert(lastLineX == 700 && contactX == 700); // The final dash reaches the collision point.
	const auto floor = predict(Terrain::Floor);
	assert(floor.predictedCount > 9 && traces <= 24);
	const Vec atFloor = floor.predicted[floor.predictedCount - 1];
	assert(floor.predictedImpact && std::fabs(atFloor.z) < .01f);
	const auto noHit = predict(Terrain::Empty);
	assert(!noHit.predictedImpact && noHit.predictedCount == 25 && traces == 24);
	lines = 0;
	contactX = -1;
	DrawRockPath(noHit.predicted, noHit.predictedCount, 1920, 1080, true);
	assert(contactX == -1);
	assert(lines == 8 * (5 + 3) + 16 * (3 + 1));
	assert(std::fabs(noHit.predicted[24].x - 1220.f) < .01f); // 3 seconds
	const auto blocked = predict(Terrain::StartSolid);
	assert(!blocked.predictedImpact && blocked.predictedCount == 1 && traces == 1);
	// Rock Skeet only: ready to observe a released rock but never trace its path.
	frame(false, 2);
	g_optWorldRockSkeet = true;
	rock.sim += .05f;
	rock.origin = {12, 11, 12};
	traces = 0;
	frame(true, 3);
	rock.sim += .05f;
	rock.origin = {32, 11, 11.6f}; rock.vel = {400, 0, -16};
	frame(true, 3);
	assert(traces == 0 && state.tracks[0].trailCount > 0);
	removed = true;
	frame(true, 3);
	assert(notices == 0); // A disappearance alone never awards the notice.
	TankRockSkeetQueue();
	frame(true, 3);
	tick += 120;
	frame(true, 3);
	assert(notices == 1 && anchored == 1 && anchorX == 32.f);
	TankRockSkeetQueue();
	frame(true, 3);
	tick += 200;
	frame(true, 3);
	assert(notices == 2 && anchored == 1); // No recent disappearance: crosshair fallback.
	// Two plausible snapshots are ambiguous, so neither may be displayed as the impact.
	state.vanished[0] = {{100, 11, 12}, tick};
	state.vanished[1] = {{200, 11, 12}, tick};
	TankRockSkeetQueue();
	frame(true, 3);
	tick += 120;
	frame(true, 3);
	assert(notices == 3 && anchored == 1);
	TankRockSkeetQueue();
	TankRockSkeetClear();
	tick += 200;
	frame(true, 3);
	assert(notices == 3);
	g_optWorldRockSkeet = false;
	frame(true, 3);
	assert(!state.active);
	puts("PASS Tank rock path: lifecycle, 3-second budget, distant wall and floor");
}
"""


if __name__ == "__main__":
    with tempfile.TemporaryDirectory(prefix="skeeto-rock-path-") as tmp:
        compile_run(SOURCE, Path(tmp))
