#include "shared/skeeto_weapon_kind.h"
#include <cctype>
#include <cstring>

static bool ClassContains(const char* cn, const char* s) {
	return strstr(cn, s) != nullptr;
}

static bool ContainsIgnoringCase(const char* cn, const char* needle) {
	if (!cn || !needle || !needle[0]) return false;
	for (const char* p = cn; *p; ++p) {
		const char* a = p;
		const char* b = needle;
		while (*a && *b) {
			char ca = (char)tolower((unsigned char)*a);
			char cb = (char)tolower((unsigned char)*b);
			if (ca != cb) break;
			++a;
			++b;
		}
		if (!*b) return true;
	}
	return false;
}

bool WeaponClassIsHuntRifle(const char* cn) {
	// Covers HuntingRifle and sniper_hunting regardless of case.
	return ContainsIgnoringCase(cn, "hunting");
}

int WeaponKindFromClass(const char* cn) {
	if (!cn || !cn[0]) return TW_None;
	if (WeaponClassIsHuntRifle(cn)) return TW_Hunt;
	if (ClassContains(cn, "Molotov") || ClassContains(cn, "molotov")) return TW_Molly;
	if (ClassContains(cn, "PipeBomb") || ClassContains(cn, "Pipebomb") || ClassContains(cn, "pipe_bomb")
		|| ClassContains(cn, "pipebomb") || ClassContains(cn, "Pipe_bomb"))
		return TW_Pipe;
	if (ClassContains(cn, "Vomit") || ClassContains(cn, "vomitjar") || ClassContains(cn, "VomitJar")
		|| ClassContains(cn, "Bile") || ClassContains(cn, "bile_flask"))
		return TW_Bile;
	if (ClassContains(cn, "Defib") || ClassContains(cn, "defibrillator")) return TW_Defib;
	if (ClassContains(cn, "FirstAid") || ClassContains(cn, "first_aid") || ClassContains(cn, "Medkit")
		|| ClassContains(cn, "MedKit"))
		return TW_Kit;
	if (ClassContains(cn, "Incendiary") || ClassContains(cn, "upgradepack_incendiary")) return TW_Inc;
	if (ClassContains(cn, "Explosive") || ClassContains(cn, "upgradepack_explosive")) return TW_Exp;
	if (ClassContains(cn, "Adrenaline") || ClassContains(cn, "adrenaline")) return TW_Adren;
	if (ClassContains(cn, "PainPills") || ClassContains(cn, "pain_pills") || ClassContains(cn, "Pain_pills")
		|| ClassContains(cn, "Pills"))
		return TW_Pills;
	if (ClassContains(cn, "AK47") || ClassContains(cn, "Ak47")) return TW_Ak;
	if (ClassContains(cn, "SG552") || ClassContains(cn, "Sg552")) return TW_Sg;
	if (ClassContains(cn, "Desert") || ClassContains(cn, "SCAR") || ClassContains(cn, "Scar")) return TW_Scar;
	if (ClassContains(cn, "M60") || ClassContains(cn, "m60")) return TW_M60;
	if (ClassContains(cn, "GrenadeLauncher") || ClassContains(cn, "grenade_launcher")) return TW_GL;
	if (ClassContains(cn, "Sniper_AWP") || ClassContains(cn, "AWP") || ClassContains(cn, "awp")) return TW_Awp;
	if (ClassContains(cn, "Scout") || ClassContains(cn, "scout")) return TW_Scout;
	if (ClassContains(cn, "Military") || ClassContains(cn, "sniper_military")) return TW_Mil;
	if (ClassContains(cn, "MP5") || ClassContains(cn, "Mp5") || ClassContains(cn, "mp5")) return TW_Mp5;
	if (ClassContains(cn, "Silenced") || ClassContains(cn, "smg_silenced")) return TW_SmgS;
	if (ClassContains(cn, "Spas") || ClassContains(cn, "SPAS") || ClassContains(cn, "shotgun_spas")) return TW_Spas;
	if (ClassContains(cn, "Chrome") || ClassContains(cn, "shotgun_chrome")) return TW_Chrome;
	if (ClassContains(cn, "AutoShotgun") || ClassContains(cn, "autoshotgun") || ClassContains(cn, "Autoshotgun")) return TW_Auto;
	if (ClassContains(cn, "Pump") || ClassContains(cn, "pumpshotgun")) return TW_Pump;
	if (ClassContains(cn, "Magnum") || ClassContains(cn, "Pistol_Magnum") || ClassContains(cn, "pistol_magnum")) return TW_Magnum;
	if (ClassContains(cn, "Chainsaw") || ClassContains(cn, "chainsaw")) return TW_Saw;
	if (ClassContains(cn, "Melee") || ClassContains(cn, "melee")) return TW_Melee;
	if (ClassContains(cn, "SubMachine") || ClassContains(cn, "SMG") || ClassContains(cn, "Smg") || ClassContains(cn, "smg")) return TW_Smg;
	if (ClassContains(cn, "Rifle") || ClassContains(cn, "rifle") || ClassContains(cn, "M16") || ClassContains(cn, "m16"))
		return TW_M16;
	if (ClassContains(cn, "Pistol") || ClassContains(cn, "pistol")) return TW_Pistol;
	if (ClassContains(cn, "GasCan") || ClassContains(cn, "Gnome") || ClassContains(cn, "Cola")
		|| ClassContains(cn, "Firework") || ClassContains(cn, "Oxygen") || ClassContains(cn, "Propane"))
		return TW_Carry;
	return TW_None;
}

int WeaponKindFromEvent(const char* weapon) {
	if (!weapon || !weapon[0]) return TW_None;
	char buf[64];
	int n = 0;
	for (; weapon[n] && n < (int)sizeof(buf) - 1; ++n)
		buf[n] = (char)tolower((unsigned char)weapon[n]);
	buf[n] = 0;
	// Same priority as WeaponKindFromClass; death strings are usually lowercase.
	if (strstr(buf, "hunting_rifle") || strstr(buf, "sniper_hunting") || strstr(buf, "huntingrifle"))
		return TW_Hunt;
	if (strstr(buf, "molotov")) return TW_Molly;
	if (strstr(buf, "pipe_bomb") || strstr(buf, "pipebomb")) return TW_Pipe;
	if (strstr(buf, "vomitjar") || strstr(buf, "bile")) return TW_Bile;
	if (strstr(buf, "defib")) return TW_Defib;
	if (strstr(buf, "first_aid") || strstr(buf, "medkit")) return TW_Kit;
	if (strstr(buf, "upgradepack_incendiary") || strstr(buf, "incendiary")) return TW_Inc;
	if (strstr(buf, "upgradepack_explosive") || (strstr(buf, "explosive") && strstr(buf, "upgrade")))
		return TW_Exp;
	if (strstr(buf, "adrenaline")) return TW_Adren;
	if (strstr(buf, "pain_pills") || strstr(buf, "painpills")) return TW_Pills;
	if (strstr(buf, "ak47")) return TW_Ak;
	if (strstr(buf, "sg552")) return TW_Sg;
	if (strstr(buf, "rifle_desert") || strstr(buf, "desert_rifle") || strstr(buf, "scar")) return TW_Scar;
	if (strstr(buf, "m60")) return TW_M60;
	if (strstr(buf, "grenade_launcher")) return TW_GL;
	if (strstr(buf, "awp")) return TW_Awp;
	if (strstr(buf, "scout")) return TW_Scout;
	if (strstr(buf, "sniper_military") || strstr(buf, "military")) return TW_Mil;
	if (strstr(buf, "mp5")) return TW_Mp5;
	if (strstr(buf, "smg_silenced") || strstr(buf, "silenced")) return TW_SmgS;
	if (strstr(buf, "shotgun_spas") || strstr(buf, "spas")) return TW_Spas;
	if (strstr(buf, "shotgun_chrome") || strstr(buf, "chrome")) return TW_Chrome;
	if (strstr(buf, "autoshotgun")) return TW_Auto;
	if (strstr(buf, "pumpshotgun") || strstr(buf, "pump")) return TW_Pump;
	if (strstr(buf, "magnum")) return TW_Magnum;
	if (strstr(buf, "chainsaw")) return TW_Saw;
	if (strstr(buf, "melee") || strstr(buf, "fireaxe") || strstr(buf, "katana")
		|| strstr(buf, "machete") || strstr(buf, "crowbar") || strstr(buf, "guitar")
		|| strstr(buf, "baseball_bat") || strstr(buf, "cricket_bat") || strstr(buf, "tonfa")
		|| strstr(buf, "frying_pan") || strstr(buf, "knife") || strstr(buf, "golfclub")
		|| strstr(buf, "pitchfork") || strstr(buf, "shovel"))
		return TW_Melee;
	if (strstr(buf, "smg")) return TW_Smg;
	if (strstr(buf, "rifle") || strstr(buf, "m16")) return TW_M16;
	if (strstr(buf, "pistol") || strstr(buf, "dual_pistols")) return TW_Pistol;
	return TW_None;
}

bool WeaponModelIsHuntRifle(const char* model) {
	if (!model || !model[0]) return false;
	return ContainsIgnoringCase(model, "huntingrifle")
		|| ContainsIgnoringCase(model, "hunting_rifle")
		|| ContainsIgnoringCase(model, "sniper_hunting")
		|| ContainsIgnoringCase(model, "mini14")
		|| ContainsIgnoringCase(model, "w_sniper_mini");
}
