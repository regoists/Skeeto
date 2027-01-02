#include "bus/helpers/skeeto_weapon_readout.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_model_lookup.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/engine/skeeto_netvars.h"
#include <cstring>

const char* WeaponEntModelNameDirect(int wepIdx) {
	if (wepIdx <= 0 || wepIdx >= 2048 || g_offModelIndex < 0 || g_offModelIndex > 0x4000) return nullptr;
	void* wep = EntGet(wepIdx);
	if (!EntReadable(wep)) return nullptr;
	int* pm = (int*)((uint8_t*)wep + g_offModelIndex);
	if (!PtrCommitted(pm) || *pm <= 0) return nullptr;
	return ClientModelName(*pm);
}

static bool LocalViewModelIsHuntRifle(void* me) {
	if (!me || !EntReadable(me) || g_offViewModel < 0 || g_offViewModel > 0x4000) return false;
	int* ph = (int*)((uint8_t*)me + g_offViewModel);
	if (!PtrCommitted(ph)) return false;
	const int idx = EntIndexFromHandle(*ph);
	if (idx <= 0 || idx >= 2048) return false;
	return WeaponModelIsHuntRifle(WeaponEntModelNameDirect(idx));
}

static bool WeaponEntIsHuntRifle(int wepIdx) {
	if (wepIdx <= 0 || wepIdx >= 2048) return false;
	if (LocalIsSpectating()) return false;
	const char* cn = EntNetClassName(wepIdx);
	if (WeaponClassIsHuntRifle(cn)) return true;
	if (WeaponModelIsHuntRifle(WeaponEntModelNameDirect(wepIdx))) return true;
	const int local = EngLocal();
	if (local <= 0) return false;
	void* me = EntGet(local);
	if (!EntReadable(me) || g_offActiveWeapon < 0 || g_offActiveWeapon > 0x4000) return false;
	int* ph = (int*)((uint8_t*)me + g_offActiveWeapon);
	if (!PtrCommitted(ph)) return false;
	const int h = *ph;
	const int active = EntIndexFromHandle(h);
	if (active != wepIdx) return false;
	return LocalViewModelIsHuntRifle(me);
}

int WeaponKindAtEntity(int wepIdx, const char* cn) {
	int k = WeaponKindFromClass(cn);
	if ((k == TW_M16 || k == TW_None) && WeaponEntIsHuntRifle(wepIdx)) k = TW_Hunt;
	return k;
}

static bool MeleeStemFromModel(const char* model, char* out, int outN) {
	if (!model || !out || outN < 4) return false;
	const char* slash = strrchr(model, '/');
	if (!slash) slash = strrchr(model, '\\');
	const char* base = slash ? slash + 1 : model;
	if ((base[0] == 'w' || base[0] == 'W' || base[0] == 'v' || base[0] == 'V') && base[1] == '_')
		base += 2;
	int n = 0;
	for (; base[n] && n < outN - 1; ++n) {
		if (base[n] == '.') break;
		char c = base[n];
		if (c >= 'A' && c <= 'Z') c = (char)(c - 'A' + 'a');
		out[n] = c;
	}
	out[n] = 0;
	if (n <= 0) return false;
	if (!_stricmp(out, "knife_t")) strncpy(out, "knife", outN - 1);
	else if (!_stricmp(out, "bat")) strncpy(out, "baseball_bat", outN - 1);
	else if (!_stricmp(out, "golf_club")) strncpy(out, "golfclub", outN - 1);
	else if (!_stricmp(out, "riot_shield")) strncpy(out, "riotshield", outN - 1);
	out[outN - 1] = 0;
	return true;
}

void ReadMeleeStem(int wepIdx, char* out, int outN, bool forDeathEvent) {
	if (!out || outN <= 0) return;
	out[0] = 0;
	if (wepIdx <= 0 || wepIdx >= 2048 || g_offModelIndex < 0 || g_offModelIndex > 0x4000) return;
	void* wep = EntGet(wepIdx);
	if (!EntReadable(wep)) return;
	// Spectators often lack full weapon networkability; death events still need the model stem.
	if (!forDeathEvent && !EntNetworkable(wepIdx)) return;
	int* pm = (int*)((uint8_t*)wep + g_offModelIndex);
	if (!PtrCommitted(pm) || *pm <= 0 || *pm > 8192) return;
	// Inventory consumers (Tab board while spectating) need the stem; paint gates stay elsewhere.
	const char* model = ClientModelName(*pm, true);
	if (!model) return;
	MeleeStemFromModel(model, out, outN);
}

void ReadWeaponAmmo(void* owner, int wepIdx, int kind, int* clip, int* ammo) {
	if (!owner || wepIdx <= 0 || wepIdx >= 2048 || !WeaponUsesPrimaryOrSideSlot(kind) || !clip) return;
	void* wep = EntGet(wepIdx);
	if (!EntReadable(wep) || !EntNetworkable(wepIdx)) return;
	if (g_offClip1 >= 0 && g_offClip1 <= 0x4000) {
		int* pc = (int*)((uint8_t*)wep + g_offClip1);
		if (PtrCommitted(pc) && *pc >= 0 && *pc <= 255)
			*clip = *pc;
	}
	if (!ammo) return;
	// DT_LocalPlayerExclusive only populates the recipient's own m_iAmmo.
	const int localIndex = EngLocal();
	if (localIndex <= 0 || EntGet(localIndex) != owner) return;
	if (g_offAmmoType >= 0 && g_offAmmoType <= 0x4000 && g_offAmmo >= 0 && g_offAmmo <= 0x4000) {
		int* pt = (int*)((uint8_t*)wep + g_offAmmoType);
		if (PtrCommitted(pt)) {
			const int t = *pt;
			if (t >= 0 && t < 32) {
				int* pa = (int*)((uint8_t*)owner + g_offAmmo + t * 4);
				if (PtrCommitted(pa)) {
					const int reserve = *pa;
					if (reserve >= 0 && reserve <= 9999)
						*ammo = reserve;
				}
			}
		}
	}
}

bool WeaponEntHasDualPistols(int index) {
	if (index <= 0 || index >= 2048) return false;
	uint8_t dual = 0;
	return g_offHasDualWeapons >= 0 && EntRead(EntGet(index), g_offHasDualWeapons, &dual) && dual != 0;
}
