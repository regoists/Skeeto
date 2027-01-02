// The Python runner inserts the production subscribers. Only external effects are sinks.
#include <Windows.h>
#include <cstdlib>
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <string>

struct Death {
	const char* victim;
	int attacker = 101, userid = 102, attackerEnt = 1;
	bool melee = false, hs = false;
	int hitGroup = 0;
};
static int EvInt(void* ev, const char* key, int fallback = 0) {
	const auto& d = *static_cast<Death*>(ev);
	if (!strcmp(key, "attacker")) return d.attacker;
	if (!strcmp(key, "attackerentid")) return d.attackerEnt;
	if (!strcmp(key, "userid")) return d.userid;
	if (!strcmp(key, "hitgroup")) return d.hitGroup;
	return fallback;
}
static const char* EvStr(void* ev, const char* key) {
	return !strcmp(key, "victimname") ? static_cast<Death*>(ev)->victim : "weapon";
}
static bool EvBool(void* ev, const char*) { return static_cast<Death*>(ev)->hs; }
static float EvFloat(void*, const char* key) { return float(key[7] - 'w'); }
static bool EventWeaponIsMelee(void* ev) { return static_cast<Death*>(ev)->melee; }
static int EngLocal() { return 1; }
static int EngPlayerForUserID(int id) { return id > 100 && id <= 164 ? id - 100 : 0; }
static int g_localUserId = 101;
static void RefreshLocalUserId() {}
static void Log(const char*, ...) {}
static DWORD nowMs = 1000;
#define GetTickCount() nowMs

static bool g_optClientNoCorpseSi = true, g_optClientNoCorpseCi;
#include "settings/skeeto_elim_hud_settings.h"
static ElimHudSettings testElim{true};
const ElimHudSettings& g_elimHud = testElim;
static bool g_optKillFx = true, g_optWorldLevel = true;
static bool g_optWorldMeleeSkeet = true, g_optWorldSkeet = true;
static bool g_optParry = true, g_optParrySkeet = true, g_optParryMeleeSkeet = true, g_optParryLevel = true;
static bool checkpoint, suite, airborneHit, charge, tracking = true;
static std::atomic_int g_elimSi{}, g_elimTank{}, g_elimHsPool{}, g_elimHs{};
static std::atomic_int g_elimSiMelee{}, g_elimMeleeSkeet{}, g_elimSkeet{};
static bool CkptZombieKillsReady() { return checkpoint; }
enum { HudPartKills };
static bool HudSuitePartEnabled(int) { return suite; }
static bool DissAnyWanted() { return false; }
static bool AttackAirborneTrackingWanted() { return tracking; }
static bool AttackChargerTrackingWanted() { return tracking; }
static bool AttackChargeWindow(int) { return charge; }

static std::string trace;
static void Note(const char* msg) { trace += msg; trace += ' '; }
static struct { bool enabled = true; } g_chapStatsSettings;
static void ChapStatsOnEvent(const char*, void*) { Note(airborneHit ? "chapter-air" : "chapter"); }
static void CorpseMarkNoteDeath() { Note("mark"); }
static void WorldNoticeOnTankKilled(void*) { Note("tank"); }
static void WorldNoticeOnTankSlayer(void*) { Note("slayer"); }
static void StaggerHudOnPlayerDeath(void*) { Note("stagger"); }
static void KillFeedOnPlayerDeath(void*) { Note(airborneHit ? "feed-air" : "feed"); }
static void TabBoardOnPlayerDeath(void*) { Note(airborneHit ? "tab-air" : "tab"); }
static void ClientUxOnCorpsePlayerDeath(void*, const char*, bool own) { Note(own ? "own" : "other"); }
static void WorldNoticeOnPinKill(void*) { Note("pin"); }
static void ChapStatsIdleDeath(int slot, int uid, const char*) {
	assert(slot == 3 && uid == 103);
	Note("idle");
}
static void EnqueueSpecialDeath(int userid) { assert(userid == 102); Note("queued"); }
static void KillStreakHudOnSpecialDeath(const char*) { Note("streak"); }
static bool VictimWasAirborne(int, bool) { return airborneHit; }
static bool ConsumeAirborneKill(int ent, bool jockey) {
	assert(ent == 2);
	Note(jockey ? "jockey" : "hunter");
	bool was = airborneHit;
	airborneHit = false;
	return was;
}
static void ElimPersistMarkChanged() { Note("save"); }
enum class DamageKillTier { Special, Boss };
static bool DamageKillHudWanted() { return true; }
static void DamageKillHudOnKill(DamageKillTier tier, int ent, const float* p, bool hs) {
	if (!p) {
		assert(ent == 2 && tier == DamageKillTier::Boss && !hs);
		Note("boss-final");
		return;
	}
	assert(ent == 2 && p[0] == 1 && p[1] == 2 && p[2] == 3);
	Note(tier == DamageKillTier::Boss ? "boss" : hs ? "special-hs" : "special");
}
#include "hud/world/skeeto_world_notice_state.h"
// NOTICE TYPES
static bool g_optWorldMeleeCrown=true, g_optWorldCrown=true, g_optWorldTongueCut=true;
static WorldCrownNotice g_worldCrownNotice{};
static WorldInfectedNoticeState g_worldTongueCutNotice{};
static DWORD SkeetoAnimationMs() { return nowMs; }
static WorldInfectedNoticeState g_worldMeleeSkeetNotice{}, g_worldSkeetNotice{}, g_worldLevelNotice{};
static bool WorldNoticeSnapshotInfected(WorldInfectedNoticeState* out, int ent, float x, float y, float z) {
	assert(ent == 2 && x == 1 && y == 2 && z == 3);
	out->world[2] = z;
	out->time = {nowMs, 2000u};
	Note(out == &g_worldMeleeSkeetNotice ? "blade" : out == &g_worldSkeetNotice ? "air" : "break");
	return true;
}
static void HitFeedbackOnKill(void*, bool special) { assert(special); Note("feedback"); }
static void ScriptExtrasOnLocalKill(const char*, bool, bool air, bool level, bool jumpClass) {
	assert(!air || jumpClass);
	Note(air ? "parry-air" : level ? "parry-level" : "parry");
}
static void FireFX(const char* name, float x, float y, float z) {
	assert(x == 1 && y == 2 && z == 3);
	Note(name);
}

static void TankRockNoticeClearUser(int uid) { assert(uid == 102); Note("rock"); }
static void BossDmgBoardOnTankKilled(int uid) { assert(uid == 102); Note("board"); }

// PRODUCTION

static void Check(Death death, const char* expected) {
	trace.clear();
	DispatchPlayerDeath(&death);
	if (trace != expected) {
		fprintf(stderr, "%s expected [%s], got [%s]\n", death.victim, expected, trace.c_str());
		exit(1);
	}
}

int main() {
	airborneHit = true;
	Check({"Hunter"}, "chapter-air mark tank slayer stagger feed-air own pin queued streak hunter save special air feedback parry-air skeet tab ");
	assert(g_elimSi == 1 && g_elimSkeet == 1 && g_elimHsPool == 1 && !g_elimHs);
	// Same victim immediately again, now with only a hitgroup-derived headshot.
	Check({"Hunter",101,102,1,false,false,1}, "chapter mark tank slayer stagger feed own pin queued streak hunter save special-hs feedback parry crit_text tab ");
	assert(g_elimSkeet == 1 && g_elimHs == 1);
	airborneHit = true;
	Check({"Jockey",101,102,1,true,true}, "chapter-air mark tank slayer stagger feed-air own pin queued streak jockey save special-hs blade feedback parry-air headshot_skeet tab ");
	assert(g_elimMeleeSkeet == 1 && g_elimSiMelee == 1 && g_elimHsPool == 2);
	assert(g_worldMeleeSkeetNotice.world[2] == -19);
	charge = true;
	Check({"Charger",101,102,1,true}, "chapter mark tank slayer stagger feed own pin queued streak save special break feedback parry-level level tab ");
	assert(g_worldLevelNotice.world[2] == -15);

	// The remote path keeps local hit history, including during bot/idle attribution.
	airborneHit = true;
	Check({"Hunter",103,102,3}, "chapter-air mark tank slayer stagger feed-air other pin idle tab-air ");
	Check({"Hunter",102,102,2}, "chapter-air mark tank slayer stagger feed-air other pin tab-air ");
	Check({"Infected"}, "chapter-air mark tank slayer stagger feed-air own tab-air ");
	assert(airborneHit && g_elimSi == 4);
	// No userid but attackerentid names the local player. Parry has its own fallback gate.
	tracking = g_optKillFx = testElim.enabled = g_chapStatsSettings.enabled = false;
	Check({"Hunter",0}, "mark tank slayer stagger feed-air own pin queued streak special feedback parry-air tab-air ");
	assert(airborneHit && g_elimSi == 4);
	// A contradictory entity hint can qualify feedback, but corpse ownership prefers userid.
	tracking = true;
	suite = true;
	Check({"Hunter",103}, "mark tank slayer stagger feed-air other pin queued streak hunter save special air feedback parry-air tab ");
	assert(!airborneHit && g_elimSi == 5 && g_elimSkeet == 2);

	testElim.tankMode = 1;
	Check({"Tank",103,102,3}, "mark tank slayer stagger feed other pin idle save tab ");
	Death finalTank{"Tank"};
	trace.clear();
	DispatchTankKill(&finalTank);
	assert(trace == "rock boss-final board " && g_elimTank == 1);
	finalTank.attacker=103; finalTank.attackerEnt=3;
	trace.clear();
	DispatchTankKill(&finalTank);
	assert(trace == "rock board " && g_elimTank == 1);
	nowMs += 3000;
	Check({"Tank"}, "mark tank slayer stagger feed own pin queued streak save boss feedback parry tab ");
	assert(g_elimTank == 1);
	++nowMs;
	Check({"Tank"}, "mark tank slayer stagger feed own pin queued streak save boss feedback parry tab ");
	assert(g_elimTank == 2 && g_elimSi == 7);
	ElimTankDedupClear();
	checkpoint = true;
	Check({"Tank"}, "mark tank slayer stagger feed own pin queued streak save boss feedback parry tab ");
	assert(g_elimTank == 2 && g_elimSi == 7 && ElimTankEventIsDup(102, ElimTankSource::TankKilled));
	ElimTankDedupClear();
	trace.clear();
	DispatchTankKill(&finalTank);
	assert(trace == "rock board save " && g_elimTank == 3);
	Check({"Tank",103,102,3}, "mark tank slayer stagger feed other pin idle tab ");
	assert(g_elimTank == 3);
	// Two id-less Tanks can generate two player events before either final notification.
	for (int i=0; i<2; ++i) assert(!ElimTankEventIsDup(0, ElimTankSource::PlayerDeath));
	for (int i=0; i<2; ++i) assert(ElimTankEventIsDup(0, ElimTankSource::TankKilled));
	assert(!ElimTankEventIsDup(0, ElimTankSource::TankKilled));

	// Parry also consumes an otherwise hidden Charger charge window.
	suite = tracking = false;
	Check({"Charger",101,102,1,true}, "mark tank slayer stagger feed own pin queued streak special feedback parry-level tab ");
	Check({"hunter"}, "mark tank slayer stagger feed own pin streak feedback parry tab ");
	for (const char* si : {"Smoker", "Boomer", "Spitter"})
		Check({si}, "mark tank slayer stagger feed own pin queued streak special feedback parry tab ");

	// Disabling one badge cancels its pending marker while leaving the others intact.
	assert(g_worldMeleeSkeetNotice.time.duration && g_worldSkeetNotice.time.duration && g_worldLevelNotice.time.duration);
	WorldNoticeToggleSkeet();
	assert(!g_worldSkeetNotice.time.duration && g_worldMeleeSkeetNotice.time.duration && g_worldLevelNotice.time.duration);
	tracking = airborneHit = true;
	Check({"Hunter"}, "mark tank slayer stagger feed-air own pin queued streak hunter special feedback parry-air tab ");
	assert(!g_worldSkeetNotice.time.duration);
	WorldNoticeToggleMeleeSkeet(); WorldNoticeToggleLevel();
	assert(!g_worldMeleeSkeetNotice.time.duration && !g_worldLevelNotice.time.duration);
	const float point[3]{1,2,3};
	WorldNoticeOnLevel(2, point);
	assert(!g_worldLevelNotice.time.duration);
	WorldNoticeOnTongueCut(2, point);
	assert(g_worldTongueCutNotice.world[2] == 31);
	WorldNoticeOnCrown(false, true, 1, 2, 43);
	assert(g_worldCrownNotice.kind == 3 && g_worldCrownNotice.time.born == nowMs && g_worldCrownNotice.time.duration == 2200u && g_worldCrownNotice.world[2] == 55);
	WorldNoticeToggleMeleeCrown();
	assert(g_worldCrownNotice.kind == 3);
	WorldNoticeToggleCrown();
	assert(!g_worldCrownNotice.kind && !g_worldCrownNotice.time.duration);
	WorldNoticeToggleMeleeCrown(); WorldNoticeOnCrown(true, false, 1, 2, 43);
	assert(g_worldCrownNotice.kind == 1);
	WorldNoticeToggleMeleeCrown(); assert(!g_worldCrownNotice.kind);
}
