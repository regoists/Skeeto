#include "hud/team/skeeto_survivor_identity.h"
#include "bus/skeeto_world_state.h"
#include "bus/helpers/skeeto_player_info.h"
#include "shared/skeeto_runtime.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_model_lookup.h"
#include "bus/helpers/skeeto_memread.h"
#include "hud/satellite/skeeto_elim_persist.h"
#include <cstring>

namespace {
struct Character {
	const char* name;
	const wchar_t* label;
	const char* model;
};
constexpr Character kCharacters[kTeamHudCharMax] = {
	{"Nick",     L"Nick",     "survivor_gambler"},
	{"Rochelle", L"Rochelle", "survivor_producer"},
	{"Coach",    L"Coach",    "survivor_coach"},
	{"Ellis",    L"Ellis",    "survivor_mechanic"},
	{"Bill",     L"Bill",     "survivor_namvet"},
	{"Zoey",     L"Zoey",     "survivor_teenangst"},
	{"Francis",  L"Francis",  "survivor_biker"},
	{"Louis",    L"Louis",    "survivor_manager"},
};

int g_teamHudSetCached = 0; // 0 unknown, 1 L4D1, 2 L4D2
char g_teamHudSetMap[64]{};
bool g_teamHudSetLogged = false;
bool g_teamHudNameVoted = false;
}

const wchar_t* TeamHudCharName(int ch) {
	return ch >= 0 && ch < kTeamHudCharMax ? kCharacters[ch].label : L"?";
}

void ResetSurvivorCast() {
	g_teamHudSetCached = 0;
	g_teamHudSetMap[0] = 0;
	g_teamHudSetLogged = false;
	g_teamHudNameVoted = false;
}

static bool TeamHudStrHasI(const char* hay, const char* needle) {
	if (!hay || !needle || !needle[0]) return false;
	for (const char* p = hay; *p; ++p) {
		const char* a = p;
		const char* b = needle;
		while (*a && *b) {
			char ca = *a, cb = *b;
			if (ca >= 'A' && ca <= 'Z') ca = (char)(ca - 'A' + 'a');
			if (cb >= 'A' && cb <= 'Z') cb = (char)(cb - 'A' + 'a');
			if (ca != cb) break;
			++a;
			++b;
		}
		if (!*b) return true;
	}
	return false;
}

static int TeamHudOfficialSet(const char* map) {
	if (!map || !map[0]) return 0;
	const char* slash = strrchr(map, '/');
	if (!slash) slash = strrchr(map, '\\');
	const char* base = slash ? slash + 1 : map;
	if (TeamHudStrHasI(base, "l4d1")) return 1;
	if ((base[0] == 'c' || base[0] == 'C') && base[1] >= '1' && base[1] <= '9') {
		int camp = 0;
		int i = 1;
		while (base[i] >= '0' && base[i] <= '9') {
			camp = camp * 10 + (base[i] - '0');
			++i;
		}
		if (base[i] == 'm' || base[i] == 'M') {
			if (camp == 7 || camp == 8 || camp == 9 || camp == 10
				|| camp == 11 || camp == 12 || camp == 14)
				return 1;
			if (camp >= 1 && camp <= 13)
				return 2;
		}
	}
	if (TeamHudStrHasI(base, "l4d2")) return 2;
	return 0;
}

static int TeamHudQuerySurvivorSet() {
	if (!g_lastChapterMap[0])
		return g_teamHudSetCached;
	if (g_teamHudSetMap[0] && _stricmp(g_teamHudSetMap, g_lastChapterMap) == 0)
		return g_teamHudSetCached;
	strncpy(g_teamHudSetMap, g_lastChapterMap, 63);
	g_teamHudSetMap[63] = 0;
	g_teamHudSetCached = TeamHudOfficialSet(g_lastChapterMap);
	return g_teamHudSetCached;
}

static int DefaultBotCharacter(const PlayerInfo* player) {
	if (!player || !PlayerInfoIsBot(*player)) return -1;
	for (int i = 0; i < kTeamHudCharMax; ++i)
		if (!_stricmp(player->name, kCharacters[i].name)) return i;
	return -1;
}

static int TeamHudFaceFromProp(int prop, bool l4d1Slots) {
	if (prop >= 4 && prop <= 7) return prop;
	if (prop < 0 || prop > 3) return -1;
	if (!l4d1Slots) return prop;
	// L4D1 set 0–3 is Bill/Zoey/Louis/Francis. L4D2 slots 4–7 are Bill/Zoey/Francis/Louis.
	static const int kL4d1ToSlot[4] = { 4, 5, 7, 6 };
	return kL4d1ToSlot[prop];
}

static int TeamHudPropFromModel(void* e, bool forTab, bool stockOnly) {
	// m_nModelIndex is a short. A wider read also picks up render FX and mode.
	short index = 0;
	if (!EntRead(e, g_offModelIndex, &index)) return -1;
	const char* model = ClientModelName(index, forTab);
	char buf[80];
	// Preserve the bounded prefix match for long custom model paths.
	skmem::CopyCStr(buf, sizeof(buf), model);
	if (!buf[0]) return -1;
	for (char* p = buf; *p; ++p) {
		if (*p >= 'A' && *p <= 'Z') *p = (char)(*p - 'A' + 'a');
		if (*p == '\\') *p = '/';
	}
	for (int i = 0; i < kTeamHudCharMax; ++i) {
		const auto* token = kCharacters[i].model;
		const char* match = strstr(buf, token);
		if (!match) continue;
		if (!stockOnly) return i;
		constexpr char prefix[] = "models/survivors/";
		if (match == buf + sizeof(prefix) - 1 && !strncmp(buf, prefix, sizeof(prefix) - 1)
			&& !strcmp(match + strlen(token), ".mdl")) return i;
	}
	return -1;
}

static int TeamHudResolveCharacter(void* e, int rawProp, const PlayerInfo* playerInfo, bool forTab) {
	// CSM can change the displayed survivor without updating the L4D1 character ID.
	// Only TAB prefers an exact stock model over that ID. Keep portrait and MOD identity.
	const bool explicitId = rawProp >= 4 && rawProp <= 7;
	if (explicitId && !forTab) return rawProp;
	const int fromModel = TeamHudPropFromModel(e, forTab, explicitId);
	if (fromModel >= 0) return fromModel;
	if (explicitId) return rawProp;

	// Only exact default BOT names are identity evidence. Human nicknames and
	// customized BOT names must not select a portrait by substring matching.
	const int fromBot = DefaultBotCharacter(playerInfo);
	if (fromBot >= 0) return fromBot;

	// Only the unresolved raw 0..3 fallback is generation-dependent. Known
	// L4D1 BOT portraits in the same team must not disable this local fallback.
	return TeamHudFaceFromProp(rawProp, TeamHudQuerySurvivorSet() == 1);
}

int TeamHudResolveAvatarProp(void* e, int rawProp, const PlayerInfo* playerInfo) {
	return TeamHudResolveCharacter(e, rawProp, playerInfo, false);
}

int TeamHudTabCharacter(void* e, const PlayerInfo& playerInfo) {
	int rawProp = -1;
	EntRead(e, g_offSurvivorCharacter, &rawProp);
	return TeamHudResolveCharacter(e, rawProp, &playerInfo, true);
}

void ResolveSurvivorCast(SurvivorIdentity* rows, int nRec) {
	const int set = TeamHudQuerySurvivorSet();
	// Retain the custom-map fallback using this gather's cached BOT information.
	// It applies only to unresolved raw indices, never to confirmed portraits.
	if (set == 0 && !g_teamHudNameVoted) {
		int n1 = 0, n2 = 0;
		for (int i = 0; i < nRec; ++i) {
			const int role = DefaultBotCharacter(rows[i].player);
			if (role >= 4) ++n1;
			else if (role >= 0) ++n2;
		}
		if (n1 >= 2 && n2 == 0) {
			g_teamHudSetCached = 1;
			g_teamHudNameVoted = true;
		} else if (n2 >= 2 && n1 == 0) {
			g_teamHudSetCached = 2;
			g_teamHudNameVoted = true;
		}
	}
	if (!g_teamHudSetLogged) {
		g_teamHudSetLogged = true;
		Log("teamhud set=%d portraits=canonical n=%d map=%s", g_teamHudSetCached, nRec,
			g_teamHudSetMap[0] ? g_teamHudSetMap : "?");
	}

	// On the first vote for L4D1, refresh unresolved slots in the same sample.
	if (set != 0 || g_teamHudSetCached != 1) return;
	for (int i = 0; i < nRec; ++i) {
		auto& row = rows[i];
		int rawProp = -1;
		EntRead(row.pawn, g_offSurvivorCharacter, &rawProp);
		row.character = TeamHudResolveAvatarProp(row.pawn, rawProp, row.player);
	}
}
