#include "hud/team/skeeto_survivor_identity.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "clientux/system/skeeto_bot_names.h"
#include "chapstats/skeeto_chapstats_roster.h"

#include "chapstats/skeeto_checkpoint_stats.h"
#include "chapstats/skeeto_idle_kills.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "hud/satellite/skeeto_elim_hud.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "killfeed/skeeto_killfeed_types.h"
#include "bus/engine/skeeto_netvars.h"
#include "chapstats/skeeto_chapstats_model.h"
#include "settings/skeeto_chapstats_settings.h"
#include "bus/skeeto_paint_snapshot.h"
#include "settings/skeeto_elim_hud_settings.h"
#include "tab/skeeto_tab_board.h"
#include "platform/skeeto_player_resource.h"
#include "tab/skeeto_tab_board_state.h"
#include "tab/skeeto_tab_input.h"

#include <cstring>
#include <cwchar>

static void ChapStatsFillIdentity(ChapStatsRec& r, int ent, const PlayerInfo& pi) {
	uint32_t acct = 0;
	memcpy(&acct, pi.pad1 + 36, sizeof(acct)); // player_info_t::friendsID
	r.bot = PlayerInfoIsBot(pi);
	r.acct = r.bot ? 0 : acct;
	char tmp[33]{};
	memcpy(tmp, pi.name, 32);
	tmp[32] = 0;
	r.name[0] = 0;
	if (tmp[0] && MultiByteToWideChar(CP_UTF8, 0, tmp, -1, r.name, 32) <= 0)
		MultiByteToWideChar(CP_ACP, 0, tmp, -1, r.name, 32);
	r.name[31] = 0;
	wcsncpy(r.display, r.name[0] ? r.name : L"?", 47);
	r.display[47] = 0;
	r.fitPx = 0;
	void* e = EntGet(ent);
	if (e && EntReadable(e) && HudReadEntityIntOr(e, g_offTeam, 0) == 2)
		r.survivor = true;
}

ChapStatsRec* ChapStatsRecFor(int uid) {
	if (uid <= 0) return nullptr;
	if (ChapStatsRec* r = ChapStatsFindLiveRecord(uid)) return r;
	const int ent = EngPlayerForUserID(uid);
	if (ent <= 0 || ent > 32) return nullptr;
	PlayerInfo pi{};
	if (!EngPlayerInfo(ent, &pi) || pi.userid != uid) return nullptr;
	ChapStatsRec* r = ChapStatsAllocateLiveRecord(uid);
	if (!r) return nullptr;
	ChapStatsFillIdentity(*r, ent, pi);
	ChapStatsUniqueNames(ChapStatsLiveRecords());
	return r;
}

bool ChapStatsUidIsSurvivor(int uid) {
	if (uid <= 0) return false;
	const int ent = EngPlayerForUserID(uid);
	if (ent <= 0 || ent > 32) return false;
	void* e = EntGet(ent);
	return e && EntReadable(e) && HudReadEntityIntOr(e, g_offTeam, 0) == 2;
}

namespace {
struct IdleBotSample {
	int uid = 0;
	int owner = 0;
	int slot = 0;
};

IdleKillRecord humans[33];
IdleBotSample bots[33];
DWORD lastSample = 0;
bool tracking = false;
bool swapPending = false;

bool LocalKillsWanted() {
	return g_optElim || HudSuitePartEnabled(HudPartKills) || (DamageKillHudWanted() && g_damageKillHud.counter);
}

void CreditLocal(const int* added) {
	int si = 0;
	for (int k = 1; k <= 6; ++k) si += added[k];
	if (!added[0] && !si && !added[7] && !added[8]) return;
	ElimCreditIdleKills(added[0], si, added[7], added[8]);
	DamageKillHudCreditIdle(added[0], si, added[7] + added[8]);
}

int SpecialKills(const int* zk) {
	int si = 0;
	for (int k = 1; k < kCkptZkN; ++k) si += zk[k];
	return si;
}

void StoreChapterKills(ChapStatsRec& r, const int* zk) {
	for (int k = 0; k <= kCsCharger; ++k) r.st[k] = zk[k];
	r.st[kCsWitch] = zk[7];
	r.st[kCsTank] = zk[8];
}

unsigned PlayerAccount(const PlayerInfo& pi) {
	unsigned account;
	memcpy(&account, pi.pad1 + 36, sizeof(account));
	return account;
}
}

void ChapStatsResetIdleKills() {
	if (tracking) {
		for (auto& human : humans) human = {};
		for (auto& bot : bots) bot = {};
	}
	tracking = swapPending = false;
	lastSample = 0;
}

void ChapStatsOnSwap(int playerUid, int botUid, bool takeover) {
	// Replacement alone (including an ordinary team change) cannot start credit.
	swapPending = true;
	if (!tracking || !takeover) return;
	for (auto& record : humans) {
		if (record.bound && record.uid == playerUid && record.bot == botUid)
			record.returning = true;
	}
}

void ChapStatsIdleDeath(int slot, int uid, const char* victim) {
	// No entity lookups from the event. Paint rechecks the complete pair
	// before consuming these counts, including on servers with stale counters.
	if (!tracking || uid <= 0) return;
	if (slot < 1 || slot > 32 || bots[slot].uid != uid) {
		// The engine may already have released the bot on a same-frame swap.
		if (slot > 0) return;
		for (slot = 1; slot <= 32 && bots[slot].uid != uid; ++slot) {}
		if (slot > 32) return;
	}
	auto& owner = humans[bots[slot].slot];
	if (!owner.bound || owner.uid != bots[slot].owner || owner.bot != uid) return;
	const int kind = KillFeedVicKind(victim);
	if (kind < kKfVicHunter || kind > kKfVicTank) return;
	constexpr int checkpointIndex[] = {0, 3, 1, 2, 4, 5, 6, 8};
	++owner.events[checkpointIndex[kind]];
	lastSample = 0; // Consume on the next Paint, even just before a takeover.
}

// Paint at 2 Hz, plus a refresh on a control change. Only idle humans need
// two checkpoint samples. A local-only HUD has no roster work during play.
void ChapStatsCkptPaintPump() {
	const bool ckpt = CkptZombieKillsReady();
	const bool wantChap = ckpt && g_chapStatsSettings.enabled;
	const bool wantTab = ckpt && TabBoardEnabled();
	const int local = g_dbgLocalEnt.load(std::memory_order_relaxed);
	const bool returning = local > 0 && local <= 32 && humans[local].returning;
	const bool wantLocal = (returning || g_dbgLocalTeam.load(std::memory_order_relaxed) == 1) && LocalKillsWanted();
	if (!wantChap && !wantTab && !wantLocal) {
		if (tracking) ChapStatsResetIdleKills();
		return;
	}
	if (!g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !g_engine || !EngInGame()) return;
	const DWORD now = GetTickCount();
	if (!swapPending && lastSample && now - lastSample < 500u) return;
	swapPending = false;
	tracking = true;
	lastSample = now;
	bool observed[33]{};
	for (int i = 1; i <= 32; ++i) {
		bots[i] = {};
		void* e = EntGet(i);
		if (!EntReadable(e)) continue;
		PlayerInfo pi{};
		if (!EngPlayerInfo(i, &pi) || pi.userid <= 0) continue;
		if (g_offTeam >= 0 && g_offTeam <= 0x4000) {
			const int* team = (const int*)((const uint8_t*)e + g_offTeam);
			if (!PtrCommitted(team) || *team != 2) continue;
		}
		const bool bot = PlayerInfoIsBot(pi);
		PlayerInfo owner{};
		const int hu = bot ? TabPrIdleOwner(i, pi.userid, &owner) : 0;
		const int he = hu > 0 ? EngPlayerForUserID(hu) : 0;
		if (!wantChap && !wantTab && he != local && !(returning && i == local)) continue;
		int zk[kCkptZkN]{};
		if (ckpt && !CkptReadZombieKills(e, zk)) continue;
		if (hu > 0) {
			if (he <= 0 || he > 32) continue;
			int human[kCkptZkN]{};
			void* spectator = EntGet(he);
			if (ckpt && (!EntReadable(spectator) || !CkptReadZombieKills(spectator, human))) continue;
			// TAB reconciles its own events against the two raw checkpoints.
			// Feeding it the chapter total would credit idle kills twice.
			if (wantTab)
				TabBoardSampleCheckpointKills(hu, human[0], SpecialKills(human), pi.userid, zk[0], SpecialKills(zk));
			if (!wantChap && !(wantLocal && he == local)) continue;
			auto& record = humans[he];
			record.Identify(hu, PlayerAccount(owner));
			int added[kCkptZkN]{};
			record.Observe(pi.userid, human, zk, added);
			bots[i] = {pi.userid, hu, he};
			observed[he] = true;
			if (he == local) CreditLocal(added);
			if (wantChap) {
				if (auto* player = ChapStatsRecFor(hu)) {
					player->survivor = true; // Idle players are on the spectator team.
					StoreChapterKills(*player, record.total);
				}
				if (auto* r = ChapStatsRecFor(pi.userid)) {
					// Keep the bot's raw counters, but never add them to the owner's row.
					StoreChapterKills(*r, zk);
					r->survivor = false;
					r->idleOwner = hu;
					r->idleAccount = record.account;
					ChapStatsApplyCheckpointFields(*r, e);
				}
			}
			continue;
		}
		if (wantTab) TabBoardSampleCheckpointKills(pi.userid, zk[0], SpecialKills(zk));
		if (!wantChap && !(wantLocal && i == local)) continue;
		const int* counts = zk;
		if (!bot) {
			auto& record = humans[i];
			record.Identify(pi.userid, PlayerAccount(pi));
			int added[kCkptZkN]{};
			record.Playing(zk, added);
			if (i == local && returning) CreditLocal(added);
			counts = record.total;
		}
		if (wantChap) {
			if (auto* r = ChapStatsRecFor(pi.userid)) {
				StoreChapterKills(*r, counts);
				r->survivor = true;
				r->idleOwner = 0;
				ChapStatsApplyCheckpointFields(*r, e);
			}
		}
	}
	for (int i = 1; i <= 32; ++i)
		if (!observed[i]) humans[i].bound = false;
}

// Paint thread, bounded 1..32: presence, survivor flag, character and names.
void ChapStatsRefreshPlayers() {
	ChapStatsSet& s = ChapStatsLiveRecords();
	if (s.n < 0 || s.n > kCsRecMax) s.n = 0;
	for (int i = 0; i < s.n; ++i) s.rec[i].present = false;
	if (!g_entlist) return;
	for (int i = 1; i <= 32; ++i) {
		void* e = EntGet(i);
		if (!e || !EntReadable(e)) continue;
		PlayerInfo pi{};
		if (!EngPlayerInfo(i, &pi) || !pi.name[0] || pi.userid <= 0) continue;
		const int team = HudReadEntityIntOr(e, g_offTeam, 0);
		ChapStatsRec* r = nullptr;
		for (int k = 0; k < s.n; ++k)
			if (s.rec[k].userid == pi.userid) { r = &s.rec[k]; break; }
		if (!r) {
			if (team != 2) continue; // only survivors get an empty row
			r = ChapStatsRecFor(pi.userid);
			if (!r) continue;
			// RecFor already filled identity; refresh again so a late friendsID
			// that arrived between EngPlayerForUserID and this pass is kept.
			ChapStatsFillIdentity(*r, i, pi);
		} else {
			uint32_t acct = 0;
			memcpy(&acct, pi.pad1 + 36, sizeof(acct));
			if (!PlayerInfoIsBot(pi) && r->acct && acct && r->acct != acct) {
				// Same userid, different account: never carry numbers over.
				const int uid = r->userid;
				memset(r, 0, sizeof(*r));
				r->userid = uid;
				r->ch = -1;
			}
			ChapStatsFillIdentity(*r, i, pi);
		}
		r->present = true;
		if (team == 2) {
			if (r->idleOwner && PlayerInfoIsBot(pi)
				&& TabPrIdleOwner(i, pi.userid) == r->idleOwner) {
				r->survivor = false; // Shown under the human, never fold into a namesake.
				continue;
			}
			r->idleOwner = 0;
			r->survivor = true;
			const int raw = HudReadEntityIntOr(e, g_offSurvivorCharacter, -1);
			int prop = TeamHudResolveAvatarProp(e, raw, &pi);
			// Only a currently resolved survivor can change the displayed name.
			// The prior portrait may survive a missing sample, not a new identity.
			if (prop < 0 || prop > 7) prop = r->ch;
			else BotNameCopyForRole(prop, pi, r->name, _countof(r->name));
			r->ch = prop;
		}
	}
	ChapStatsUniqueNames(s);
}

static bool CkptReadIntField(void* e, int off, int* out) {
	if (!e || !out || off < 0 || off > 0x4000) return false;
	int* p = (int*)((uint8_t*)e + off);
	if (!PtrCommitted(p)) return false;
	*out = *p;
	return *out >= 0 && *out <= 1000000;
}

void ChapStatsApplyCheckpointFields(ChapStatsRec& record, void* e) {
	int v = 0;
	if (CkptReadIntField(e, g_offCkptHeadshots, &v) && v > record.st[kCsHs])
		record.st[kCsHs] = v;
	if (CkptReadIntField(e, g_offCkptIncaps, &v)) record.st[kCsIncap] = v;
	if (CkptReadIntField(e, g_offCkptDeaths, &v)) record.st[kCsDeath] = v;
	if (CkptReadIntField(e, g_offCkptReviveOther, &v)) record.st[kCsRevive] = v;
	if (CkptReadIntField(e, g_offCheckpointDamageToTank, &v)) record.st[kCsTankDmg] = v;
	if (CkptReadIntField(e, g_offCheckpointDamageToWitch, &v)) record.st[kCsWitchDmg] = v;
}
