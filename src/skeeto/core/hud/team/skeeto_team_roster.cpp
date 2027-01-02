#include "hud/team/skeeto_team_roster.h"
#include "hud/team/skeeto_team_card_layout.h"
#include "hud/team/skeeto_idle_swap_hud.h"
#include "hud/ammo/skeeto_weapon_capacity.h"
#include "hud/suites/skeeto_hud_suites.h"
#include "hud/satellite/skeeto_hud.h"
#include "hud/team/skeeto_team_world_hud.h"
#include "bus/skeeto_world_state.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "menu/shell/skeeto_menu_page_ids.h"
#include "settings/skeeto_cap_hud_settings.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "bus/engine/skeeto_netvars.h"
#include "hud/world/skeeto_world_notice.h"
#include "clientux/system/skeeto_corpse_common.h"
#include "hud/team/skeeto_survivor_glow.h"
#include "hud/satellite/skeeto_revive_hud.h"
#include "menu/shell/skeeto_menu_hud_preview.h"
#include "bus/skeeto_paint_pawn.h"
#include "bus/helpers/skeeto_model_lookup.h"
#include "bus/helpers/skeeto_memread.h"
#include "platform/skeeto_player_resource.h"
#include "tab/skeeto_tab_avatar.h"
#include "clientux/system/skeeto_bot_names.h"
#include "shared/ui_ids/common.generated.h"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <cwchar>

// Gather and reset below are the only writers; other units see const views.
static TeamHudSlot s_teamHudSlots[kTeamHudMax]{}, s_teamHudLocal{};
const TeamHudSlot (&g_teamHudSlots)[kTeamHudMax] = s_teamHudSlots;
const TeamHudSlot& g_teamHudLocal = s_teamHudLocal;

static DWORD g_teamHudGatherPaintAt = 0;

static bool TeamHudNeedsEntities(bool includeGlow) {
	return NativeWorldNamesWanted() || TeamWorldNamesWanted() || HudSuitesWanted() || HudWantsDraw(g_teamCards.enabled, kMenuPageTeamHealth)
		|| (!g_worldHudRealism && HudWantsDraw(g_optTeamWorldHud, kMenuPageWorldHud))
		|| (!g_worldHudRealism && HudWantsDraw(g_optWorldBlackWhite, kMenuPageWorldHud))
		|| (includeGlow && !g_worldHudRealism && SurvivorGlowWanted())
		|| g_optMateLastLife || g_optMateLowHp
		|| HudWantsDraw(g_optWorldActionProgress, kMenuPageWorldHud)
		|| HudWantsDraw(g_capHudSettings.enabled, 23)
		|| HudWantsDraw(g_optReviveHud, 24) || HudWantsDraw(g_optCustomDirectorHud, 17);
}

bool TeamHudEntityPaintWanted() {
	return !IdleSwapHudQuietActive() && TeamHudNeedsEntities(true);
}

bool TeamHudRosterFresh() {
	return g_teamHudGatherPaintAt && GetTickCount() - g_teamHudGatherPaintAt <= 300u;
}

// A player slot alone cannot identify its occupant after idle/takeover.
struct TeamHudNameCacheEntry {
	int userid;
	wchar_t name[24];
};
static TeamHudNameCacheEntry g_teamHudNameCache[kTeamHudMax + 1]{};
static int g_teamHudNameCacheN = 0;

static TeamHudNameCacheEntry* TeamHudNameCacheFind(int userid, bool create) {
	if (userid <= 0) return nullptr;
	for (int i = 0; i < g_teamHudNameCacheN; ++i)
		if (g_teamHudNameCache[i].userid == userid) return &g_teamHudNameCache[i];
	if (!create || g_teamHudNameCacheN >= _countof(g_teamHudNameCache)) return nullptr;
	auto& entry = g_teamHudNameCache[g_teamHudNameCacheN++];
	entry.userid = userid;
	return &entry;
}

static bool TeamHudIdleOwnerName(int botEnt, int botUid, int& owner, wchar_t (&name)[24]) {
	PlayerInfo human{};
	owner = TabPrIdleOwner(botEnt, botUid, &human);
	if (!owner) return false;
	// Convert the full bounded player name before truncating the display label.
	wchar_t fullName[sizeof(human.name)]{};
	if (MultiByteToWideChar(CP_UTF8, 0, human.name, -1, fullName, _countof(fullName)) <= 0)
		return false;
	wcsncpy_s(name, _countof(name), fullName, _TRUNCATE);
	return name[0] != 0;
}

static void TeamHudApplyName(TeamHudSlot& s, int entIdx, int role, bool showIdleOwner, const PlayerInfo* sampled) {
	wchar_t playerName[24]{};
	PlayerInfo fallback;
	if (!sampled) {
		fallback = {};
		if (EngPlayerInfo(entIdx, &fallback)) sampled = &fallback;
	}
	if (sampled && sampled->userid > 0) s.userid = sampled->userid;
	s.idleOwnerUid = 0;
	if (sampled && showIdleOwner && PlayerInfoIsBot(*sampled)
		&& TeamHudIdleOwnerName(entIdx, sampled->userid, s.idleOwnerUid, playerName)) {
		swprintf_s(s.name, 24, UiText(UiId::Text_07846cc7, L"闲置：%.19s"), playerName);
		return;
	}
	// Use the actual resolved role, never the fallback Nick portrait.
	if (sampled && BotNameCopyForRole(role, *sampled, s.name, _countof(s.name))) return;
	if (sampled && sampled->name[0]) {
		wchar_t full[sizeof(sampled->name)]{};
		if (MultiByteToWideChar(CP_UTF8, 0, sampled->name, -1, full, _countof(full)) > 0) {
			wcsncpy_s(s.name, full, _TRUNCATE);
			if (auto* entry = TeamHudNameCacheFind(s.userid, true))
				wcscpy_s(entry->name, s.name);
			return;
		}
	}
	const auto* cached = TeamHudNameCacheFind(s.userid, false);
	wcsncpy_s(s.name, cached ? cached->name : TeamHudCharName(s.character), _TRUNCATE);
}

void TeamHudResetSurvivorSetCache() {
	ResetSurvivorCast();
	ResetClientModelNames();
	g_teamHudNameCacheN = 0;
}

void TeamHudResetRuntimeState() {
	WeaponCapacityReset();
	g_teamHudGatherPaintAt = 0;
	ResetSurvivorGear();
	memset(s_teamHudSlots, 0, sizeof(s_teamHudSlots));
	s_teamHudLocal = {};
}

static bool TeamHudReadBool(void* e, int off) {
	uint8_t value;
	return EntRead(e, off, &value) && value != 0;
}

static bool TeamHudEntGhostObs(void* e) {
	if (!EntReadable(e)) return true;
	int mode, hp;
	uint8_t life;
	if (!EntRead(e, g_offObserverMode, &mode) || !mode) return false;
	if (TeamHudReadBool(e, g_offIsIncapacitated)) return false;
	if (EntRead(e, g_offLifeState, &life) && !life) return false;
	return !EntRead(e, g_offHealth, &hp) || hp <= 0;
}

static int TeamHudEntPriority(void* e, int entIdx) {
	if (!EntReadable(e)) return -100000;
	int mode, hp;
	uint8_t life;
	int score = -entIdx;
	if (EntRead(e, g_offLifeState, &life) && !life) score += 200;
	if (EntRead(e, g_offHealth, &hp) && hp > 0) score += 100;
	if (TeamHudReadBool(e, g_offIsIncapacitated)) score += 80;
	if (EntRead(e, g_offObserverMode, &mode) && mode) score -= 120;
	return score;
}

static int TeamHudDedupRecs(SurvivorIdentity* rows, int count) {
	// A player may still have a survivor pawn while their idle bot holds the body.
	// Establish the complete set of confirmed bot owners before filtering either row.
	int owners[kTeamHudMax + 1];
	int ownerCount = 0;
	for (int i = 0; i < count; ++i) {
		const auto* player = rows[i].player;
		if (!player || !PlayerInfoIsBot(*player) || player->userid <= 0) continue;
		const int uid = TabPrIdleOwner(rows[i].ent, player->userid);
		if (uid > 0) owners[ownerCount++] = uid;
	}

	int kept = 0;
	for (int i = 0; i < count; ++i) {
		const auto& row = rows[i];
		const int uid = row.player ? row.player->userid : 0;
		if (std::find(owners, owners + ownerCount, uid) != owners + ownerCount) continue;
		int dest = kept;
		if (uid > 0) {
			for (int j = 0; j < kept; ++j) {
				if (rows[j].player && rows[j].player->userid == uid) {
					dest = j;
					break;
				}
			}
		}
		if (dest == kept) ++kept;
		else if (TeamHudEntPriority(row.pawn, row.ent) <= TeamHudEntPriority(rows[dest].pawn, rows[dest].ent))
			continue;
		if (dest != i) rows[dest] = row;
	}
	return kept;
}

static bool TeamHudEntQualifies(int ent, PlayerInfo& scratch, SurvivorIdentity& row) {
	void* pawn = EntGet(ent);
	int team = 0;
	// A survivor may retain the previous infected class after a team change.
	if (!EntRead(pawn, g_offTeam, &team) || team != 2 || TeamHudEntGhostObs(pawn)) {
		ForgetSurvivorGear(ent);
		return false;
	}
	scratch = {};
	const bool havePlayer = EngPlayerInfo(ent, &scratch);
	if ((!havePlayer || !scratch.name[0]) && !ClientUxIsPlayerPawnClass(EntNetClassName(ent)))
		return false;
	int raw = -1;
	EntRead(pawn, g_offSurvivorCharacter, &raw);
	const auto* player = havePlayer ? &scratch : nullptr;
	row = {pawn, ent, TeamHudResolveAvatarProp(pawn, raw, player), player};
	return true;
}

SurvivorProgress ReadSurvivorProgress(void* pawn) {
	float start, duration;
	if (!EntRead(pawn, g_offProgStart, &start) || !EntRead(pawn, g_offProgDur, &duration)) return {};
	if (!(duration >= 0.2f && duration <= 30.f)) return {};
	const float elapsed = EngLastTimeStamp() - start;
	if (!std::isfinite(elapsed)) return {};
	// The server may leave the duration set. Only the timed action expires here.
	if (elapsed > duration + .12f) return {1.f, -1.f};
	const float fraction = std::clamp(elapsed / duration, 0.f, 1.f);
	return {fraction, duration * (1.f - fraction)};
}

static void TeamHudFillTag(int ent, int* uid, wchar_t* name, int nameN) {
	if (uid) *uid = 0;
	if (name && nameN > 0) name[0] = 0;
	if (ent <= 0) return;
	PlayerInfo pi{};
	if (!EngPlayerInfo(ent, &pi)) return;
	if (uid && pi.userid > 0) *uid = pi.userid;
	if (BotNameCopyDisplay(ent, pi, name, nameN)) return;
	if (name && nameN > 0 && pi.name[0]) {
		MultiByteToWideChar(CP_UTF8, 0, pi.name, -1, name, nameN);
		name[nameN - 1] = 0;
	}
}

// A heal can leave a decaying buffer behind. Only the part that fits above
// solid health belongs in the HUD snapshot shared by the suites, team and TAB.
static void TeamHudSampleHealthBuffer(TeamHudSlot& s, void* e) {
	int maximum;
	s.maxHp = EntRead(e, g_offMaxHealth, &maximum) && maximum > 0 && maximum <= 1000 ? maximum : 0;
	s.tempHp = ClientReadTempHealth(e, s.hp);
	if (s.maxHp > 0) {
		if (s.hp >= s.maxHp) s.tempHp = 0;
		else if (s.hp >= 0 && s.tempHp > s.maxHp - s.hp) s.tempHp = s.maxHp - s.hp;
	} else {
		// An unknown maximum is not evidence of a 100 HP server limit.
		const int total = s.hp + s.tempHp;
		s.maxHp = total > 100 && total <= 1000 ? total : 100;
	}
}

// The first live controller wins. A hanging tongue may outlive the smoker's entity.
static void SampleCaptor(TeamHudSlot& slot, void* pawn) {
	const struct { int offset, kind; } attackers[] = {
		{g_offPummelAttacker, kTeamCapChargerPummel},
		{g_offCarryAttacker, kTeamCapCharger},
		{g_offPounceAttacker, kTeamCapHunter},
		{g_offJockeyAttacker, kTeamCapJockey},
		{g_offTongueOwner, kTeamCapSmoker},
	};
	for (const auto& attack : attackers) {
		const int index = EntReadHandleIndex(pawn, attack.offset);
		if (index <= 0 || !EntNetworkable(index) || !EntReadable(EntGet(index))) continue;
		slot.cap = attack.kind;
		slot.capAtk = index;
		return;
	}
	if (TeamHudReadBool(pawn, g_offHangingTongue)) slot.cap = kTeamCapSmoker;
}

void SampleSurvivorStatus(TeamHudSlot& s, const SurvivorIdentity& who, bool isLocal, SurvivorName name) {
	void* e = who.pawn;
	const int entIdx = who.ent;
	const int faceCh = who.character;
	const PlayerInfo* sampled = who.player;
	s = {};
	// Health is mandatory. A missing sample is never evidence that the player died.
	if (!EntReadable(e) || entIdx <= 0 || entIdx >= 2048 || !EntRead(e, g_offHealth, &s.hp)) return;
	s.present = true;
	s.ent = entIdx;
	s.sampledPawn = e;
	s.isLocal = isLocal;
	s.character = (faceCh >= 0 && faceCh < kTeamHudCharMax) ? faceCh : 0;
	s.revive = -1.f;
	TeamHudSampleHealthBuffer(s, e);
	s.incap = TeamHudReadBool(e, g_offIsIncapacitated);
	s.hanging = TeamHudReadBool(e, g_offHanging);
	s.third = TeamHudReadBool(e, g_offThirdStrike);
	SampleCaptor(s, e);
	const auto progress = ReadSurvivorProgress(e);
	s.actionProgress = progress.TimedFraction();
	s.actionRemain = progress.remaining;
	const int ownerIdx = EntReadHandleIndex(e, g_offReviveOwner);
	if (ownerIdx > 0 && ownerIdx < 2048 && EntNetworkable(ownerIdx)) {
		s.reviveBy = ownerIdx;
		float revive = progress.fraction;
		if (revive < 0.f) {
			void* owner = EntGet(ownerIdx);
			if (owner != e && EntReadable(owner))
				revive = ReadSurvivorProgress(owner).fraction;
		}
		s.revive = revive >= 0.f ? revive : 2.f;
	}
	int intensity;
	if (EntRead(e, g_offClientIntensity, &intensity))
		s.intensity = std::clamp(intensity, 0, 100);
	s.dead = !s.incap && (s.hp <= 0 || TeamHudReadBool(e, g_offLifeState));
	if (s.dead) {
		// m_healthBuffer can retain its last networked value after lifeState flips.
		// A dead card must never carry that stale temporary health into bar paint.
		s.hp = 0;
		s.tempHp = 0;
		s.cap = kTeamCapNone;
		s.capAtk = 0;
		s.revive = -1.f;
		s.actionProgress = -1.f;
		s.actionRemain = 0.f;
		s.reviveBy = 0;
		s.hanging = false;
		s.intensity = 0;
	}
	TeamHudApplyName(s, entIdx, faceCh, name == SurvivorName::IdleOwner, sampled);
	if (g_optHudSteamAvatars && sampled)
		s.steamAccount = TabAvatarPlayerAccount(*sampled);
	if (s.cap && s.capAtk > 0)
		TeamHudFillTag(s.capAtk, &s.capAtkUserId, s.capAtkName, 24);
	if (s.revive >= 0.f && s.reviveBy > 0)
		TeamHudFillTag(s.reviveBy, &s.reviveByUserId, s.reviveByName, 24);
}

bool TeamHudSteamAvatarsWanted() {
	return g_optHudSteamAvatars && !HudCustomHidden() && !IdleSwapHudQuietActive()
		&& (HudSuitesWanted() || HudWantsDraw(g_teamCards.enabled, kMenuPageTeamHealth) || HudWantsDraw(g_optCustomDirectorHud, 17)
			|| HudWantsDraw(g_capHudSettings.enabled, 23));
}

int TeamHudSteamAvatarAccounts(uint32_t* accounts, int capacity) {
	int count = 0;
	const auto collect = [&](const TeamHudSlot& slot) {
		if (slot.present && slot.steamAccount && count < capacity)
			accounts[count++] = slot.steamAccount;
	};
	collect(g_teamHudLocal);
	for (const auto& slot : g_teamHudSlots) collect(slot);
	return count;
}

void TeamHudGather(bool suiteProgress) {
	if (IdleSwapHudQuietActive())
		return;
	if (g_hudPostMissionQuiet)
		return;
	if (!g_engine || !EngInGame() || EngDrawingLoading())
		return;
	const DWORD nowTick = GetTickCount();
	// Glow alone still uses the old low-frequency gather cadence.
	const bool fastHud = TeamHudNeedsEntities(false);
	const bool preciseProgress = suiteProgress || HudWantsDraw(g_optWorldActionProgress, kMenuPageWorldHud)
		|| HudWantsDraw(g_optReviveHud, 24);
	// HP/status does not need 20 Hz entity/weapon traversal. 10 Hz remains visually
	// responsive while halving the fixed player-slot and inventory read cost. Keep
	// interaction/revive progress at the old 20 Hz so its timing remains precise.
	const bool observing = LocalIsSpectating();
	const DWORD gatherGap = observing ? 200u
		: (preciseProgress ? 50u : (fastHud ? 100u : 250u));
	if (g_teamHudGatherPaintAt && (nowTick - g_teamHudGatherPaintAt) < gatherGap)
		return;
	g_teamHudGatherPaintAt = nowTick;
	for (int i = 0; i < kTeamHudMax; ++i)
		s_teamHudSlots[i].present = false;
	s_teamHudLocal = {};
	if (!g_entlist) return;
	const int local = EngLocal();

	// Keep slot order and reserve the local card independently of the teammate limit.
	// Reuse storage, never previous observations. Only successful reads supply a
	// PlayerInfo pointer and those references never leave this gather.
	static PlayerInfo players[kTeamHudMax + 1];
	SurvivorIdentity rows[kTeamHudMax + 1];
	int count = 0, others = 0, lastOther = 0;
	for (int i = 1; i <= 32; ++i) {
		if (i != local && others == kTeamHudMax) continue;
		if (!TeamHudEntQualifies(i, players[count], rows[count])) continue;
		if (i != local) {
			lastOther = i;
			++others;
		}
		++count;
	}
	count = TeamHudDedupRecs(rows, count);
	ResolveSurvivorCast(rows, count);

	// Snapshot display demand once per gather. Status-only widgets need no inventory.
	const bool suites = HudSuitesWanted();
	const bool cards = suites || HudWantsDraw(g_teamCards.enabled, kMenuPageTeamHealth);
	const int idleUid = g_paintPawn.team.load(std::memory_order_relaxed) == 1 ? g_localUserId : 0;
	auto gatherCard = [&](TeamHudSlot& slot, const SurvivorIdentity& who, bool self) {
		SampleSurvivorStatus(slot, who, self, SurvivorName::IdleOwner);
		if (!slot.present || slot.dead) {
			ForgetSurvivorGear(who.ent);
		} else if (!observing && cards) {
			ReadSurvivorGear(who.pawn, who.ent, slot.userid, slot.gear, self && suites ? 100u : 250u);
		} else if (suites && idleUid > 0 && slot.idleOwnerUid == idleUid) {
			// Only our confirmed idle body can supply inventory while watching.
			ReadSurvivorGear(who.pawn, who.ent, slot.userid, slot.gear, 200u);
		}
	};

	int teammateSlot = 0;
	for (int i = 0; i < count; ++i) {
		const bool isLocal = rows[i].ent == local;
		auto& slot = isLocal ? s_teamHudLocal : s_teamHudSlots[teammateSlot++];
		gatherCard(slot, rows[i], isLocal);
	}

	// An idle player's bot may be past the normal 16-survivor sample. Only
	// inspect the remaining bot slots when the regular gather missed our body.
	if (others < kTeamHudMax || idleUid <= 0 || !cards || TeamHudIdleBody(idleUid)) return;
	for (int i = lastOther + 1; i <= 32; ++i) {
		const char* cls = EntNetClassName(i);
		if (!cls || strcmp(cls, "SurvivorBot")) continue;
		SurvivorIdentity extra;
		// The regular rows have all been published; their scratch space is free.
		if (!TeamHudEntQualifies(i, players[0], extra)) continue;
		TeamHudSlot bot;
		gatherCard(bot, extra, false);
		if (bot.idleOwnerUid == idleUid) {
			s_teamHudSlots[(std::min)(teammateSlot, kTeamHudMax - 1)] = bot;
			break;
		}
	}
}
