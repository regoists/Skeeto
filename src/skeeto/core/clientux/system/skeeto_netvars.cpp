#include "clientux/system/skeeto_netvars.h"
#include "clientux/system/skeeto_netvars_bus_externs.h"
#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/skeeto_host.h"
#include "clientux/combat/skeeto_si_health.h"
#include "clientux/system/skeeto_laser_round.h"
#include "clientux/combat/skeeto_throw_notice.h"
#include "clientux/combat/skeeto_stagger_hud.h"
#include <cstring>

void SkeetoResolveNetvars() {
	void* bc = GetIface("client.dll", "VClient016");
	if (!bc) return;
	using Fn = ClientClass*(__thiscall*)(void*);
	SiHealthProxyResolveBegin();
	for (auto* cc = ((Fn)VGet(bc, 7))(bc); cc; cc = cc->next) {
		if (!cc->name || !cc->table) continue;
		if (!strcmp(cc->name, "CBaseUpgradeItem")) LaserRoundSetUpgradeClass(cc);
		if (!strcmp(cc->name, "CBaseEntity")) {
			g_offThrowCollisionGroup = FindOffset(cc->table, "m_CollisionGroup");
			LaserRoundResolveModelProxy(cc->table);
		}
		ThrowNoticeOnClientClass(cc);
		if (g_offThrowTime < 0 && (!strcmp(cc->name, "CMolotov")
			|| !strcmp(cc->name, "CPipeBomb") || !strcmp(cc->name, "CVomitJar"))) {
			const int offset = FindOffset(cc->table, "m_fThrowTime");
			if (offset >= 0 && offset <= 0x4000) g_offThrowTime = offset;
		}
		if (g_offClip1 < 0) {
			int c = FindOffset(cc->table, "m_iClip1");
			if (c >= 0 && c <= 0x1000) g_offClip1 = c;
		}
		if (g_offUpgradeBitVec < 0) {
			int o = FindOffset(cc->table, "m_upgradeBitVec");
			if (o >= 0 && o <= 0x4000) g_offUpgradeBitVec = o;
		}
		if (g_offUpgradedAmmo < 0) {
			int o = FindOffset(cc->table, "m_nUpgradedPrimaryAmmoLoaded");
			if (o >= 0 && o <= 0x4000) g_offUpgradedAmmo = o;
		}
		if (g_offHasDualWeapons < 0) {
			int o = FindOffset(cc->table, "m_hasDualWeapons");
			if (o >= 0 && o <= 0x4000) g_offHasDualWeapons = o;
		}
		if (g_offAmmoType < 0) {
			int c = FindOffset(cc->table, "m_iPrimaryAmmoType");
			if (c >= 0 && c <= 0x1000) g_offAmmoType = c;
		}
		if (!strcmp(cc->name, "CBasePlayer") || !strcmp(cc->name, "CTerrorPlayer")) {
			if (g_offFlags < 0) g_offFlags = FindOffset(cc->table, "m_fFlags");
			if (g_offOrigin < 0) g_offOrigin = FindOffset(cc->table, "m_vecOrigin");
			if (g_offViewOffset < 0) g_offViewOffset = FindOffset(cc->table, "m_vecViewOffset[0]");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offZombieClass < 0)
				g_offZombieClass = FindOffset(cc->table, "m_zombieClass");
			if (!strcmp(cc->name, "CTerrorPlayer")) {
				if (g_offTankLookAtPlayer < 0)
					g_offTankLookAtPlayer = FindOffset(cc->table, "m_lookatPlayer");
				if (g_offTankEyeAngles < 0) {
					g_offTankEyeAngles = FindOffset(cc->table, "m_angEyeAngles[0]");
					if (g_offTankEyeAngles < 0)
						g_offTankEyeAngles = FindOffset(cc->table, "m_angEyeAngles");
				}
				if (g_offTankAngRotation < 0)
					g_offTankAngRotation = FindOffset(cc->table, "m_angRotation");
				if (g_offCheckpointDamageToTank < 0)
					g_offCheckpointDamageToTank = FindOffset(cc->table, "m_checkpointDamageToTank");
				if (g_offCheckpointDamageToWitch < 0)
					g_offCheckpointDamageToWitch = FindOffset(cc->table, "m_checkpointDamageToWitch");
				if (g_offCkptZombieKills < 0) {
					g_offCkptZombieKills = FindOffset(cc->table, "m_checkpointZombieKills[0]");
					if (g_offCkptZombieKills < 0)
						g_offCkptZombieKills = FindOffset(cc->table, "m_checkpointZombieKills");
				}
				if (g_offCkptHeadshots < 0)
					g_offCkptHeadshots = FindOffset(cc->table, "m_checkpointHeadshots");
				if (g_offCkptIncaps < 0)
					g_offCkptIncaps = FindOffset(cc->table, "m_checkpointIncaps");
				if (g_offCkptDeaths < 0)
					g_offCkptDeaths = FindOffset(cc->table, "m_checkpointDeaths");
				if (g_offCkptReviveOther < 0)
					g_offCkptReviveOther = FindOffset(cc->table, "m_checkpointReviveOtherCount");
				if (g_offCkptSurvivorDamage < 0)
					g_offCkptSurvivorDamage = FindOffset(cc->table, "m_checkpointSurvivorDamage");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offIsGhost < 0)
				g_offIsGhost = FindOffset(cc->table, "m_isGhost");
			if (!strcmp(cc->name, "CTerrorPlayer")) {
				g_offClientAddonBits = FindOffset(cc->table, "m_iAddonBits");
				g_offClientAddonWeapons = FindOffset(cc->table, "m_AddonModelWeaponIDs");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offIsAttemptingToPounce < 0)
				g_offIsAttemptingToPounce = FindOffset(cc->table, "m_isAttemptingToPounce");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offCustomAbility < 0)
				g_offCustomAbility = FindOffset(cc->table, "m_customAbility");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offNetGestureActivity < 0) {
				g_offNetGestureActivity = FindOffset(cc->table, "m_NetGestureActivity");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offNetGestureStartTime < 0) {
				g_offNetGestureStartTime = FindOffset(cc->table, "m_NetGestureStartTime");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offNetGestureSequence < 0) {
				g_offNetGestureSequence = FindOffset(cc->table, "m_NetGestureSequence");
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offIsIncapacitated < 0)
				g_offIsIncapacitated = FindOffset(cc->table, "m_isIncapacitated");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offActiveWeapon < 0)
				g_offActiveWeapon = FindOffset(cc->table, "m_hActiveWeapon");
			if (!strcmp(cc->name,"CTerrorPlayer")) {
				if (g_offTpsMountedGun<0) g_offTpsMountedGun=FindOffset(cc->table,"m_usingMountedGun");
				if (g_offTpsMountedWeapon<0) g_offTpsMountedWeapon=FindOffset(cc->table,"m_usingMountedWeapon");
				if (g_offTpsWaterLevel<0) g_offTpsWaterLevel=FindOffset(cc->table,"m_nWaterLevel");
			}
			if (g_offViewModel < 0) {
				g_offViewModel = FindOffset(cc->table, "m_hViewModel[0]");
				if (g_offViewModel < 0)
					g_offViewModel = FindOffset(cc->table, "m_hViewModel");
			}
			if (g_offAbsVelocity < 0)
				g_offAbsVelocity = FindOffset(cc->table, "m_vecVelocity[0]");
			if (g_offHideHUD < 0)
				g_offHideHUD = FindOffset(cc->table, "m_iHideHUD");
			if (g_offSurvivorCharacter < 0)
				g_offSurvivorCharacter = FindOffset(cc->table, "m_survivorCharacter");
			if (g_offMaxHealth < 0)
				g_offMaxHealth = FindOffset(cc->table, "m_iMaxHealth");
			if (g_offMyWeapons < 0) {
				g_offMyWeapons = FindOffset(cc->table, "m_hMyWeapons[0]");
				if (g_offMyWeapons < 0)
					g_offMyWeapons = FindOffset(cc->table, "m_hMyWeapons");
			}
			if (g_offAmmo < 0) {
				g_offAmmo = FindOffset(cc->table, "m_iAmmo[0]");
				if (g_offAmmo < 0)
					g_offAmmo = FindOffset(cc->table, "m_iAmmo");
			}
			if (g_offHanging < 0)
				g_offHanging = FindOffset(cc->table, "m_isHangingFromLedge");
			if (g_offReviveCount < 0)
				g_offReviveCount = FindOffset(cc->table, "m_currentReviveCount");
			if (g_offThirdStrike < 0)
				g_offThirdStrike = FindOffset(cc->table, "m_bIsOnThirdStrike");
			if (g_offHoldSemiButtons < 0)
				g_offHoldSemiButtons = FindOffset(cc->table, "m_nButtons");
			if (g_offTongueOwner < 0)
				g_offTongueOwner = FindOffset(cc->table, "m_tongueOwner");
			if (g_offPounceAttacker < 0)
				g_offPounceAttacker = FindOffset(cc->table, "m_pounceAttacker");
			if (g_offJockeyAttacker < 0)
				g_offJockeyAttacker = FindOffset(cc->table, "m_jockeyAttacker");
			if (g_offCarryAttacker < 0)
				g_offCarryAttacker = FindOffset(cc->table, "m_carryAttacker");
			if (g_offPummelAttacker < 0)
				g_offPummelAttacker = FindOffset(cc->table, "m_pummelAttacker");
			if (g_offHangingTongue < 0)
				g_offHangingTongue = FindOffset(cc->table, "m_isHangingFromTongue");
			if (g_offReviveOwner < 0)
				g_offReviveOwner = FindOffset(cc->table, "m_reviveOwner");
			if (g_offProgStart < 0)
				g_offProgStart = FindOffset(cc->table, "m_flProgressBarStartTime");
			if (g_offProgDur < 0)
				g_offProgDur = FindOffset(cc->table, "m_flProgressBarDuration");
			if (g_offHealthBuffer < 0)
				g_offHealthBuffer = FindOffset(cc->table, "m_healthBuffer");
			if (g_offHealthBufferTime < 0)
				g_offHealthBufferTime = FindOffset(cc->table, "m_healthBufferTime");
			if (g_offClientIntensity < 0)
				g_offClientIntensity = FindOffset(cc->table, "m_clientIntensity");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offAdrenalineActive < 0)
				g_offAdrenalineActive = FindOffset(cc->table, "m_bAdrenalineActive");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offShovePenalty < 0)
				g_offShovePenalty = FindOffset(cc->table, "m_iShovePenalty");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offNextShoveTime < 0)
				g_offNextShoveTime = FindOffset(cc->table, "m_flNextShoveTime");
			if (g_offNextAttack < 0
				&& (!strcmp(cc->name, "CTerrorPlayer") || !strcmp(cc->name, "CBaseCombatCharacter")
					|| !strcmp(cc->name, "CBasePlayer"))) {
				int o = FindOffset(cc->table, "m_flNextAttack");
				if (o >= 0 && o <= 0x4000) g_offNextAttack = o;
			}
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offStaggerTimer < 0)
				g_offStaggerTimer = FindOffset(cc->table, "m_staggerTimer");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offStaggerStart < 0)
				g_offStaggerStart = FindOffset(cc->table, "m_staggerStart");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offStaggerDist < 0)
				g_offStaggerDist = FindOffset(cc->table, "m_staggerDist");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offAnimSequence < 0)
				g_offAnimSequence = FindOffset(cc->table, "m_nSequence");
			if (!strcmp(cc->name, "CTerrorPlayer") && g_offAnimCycle < 0)
				g_offAnimCycle = FindOffset(cc->table, "m_flCycle");
			// ONLY hook player HP — never Infected/Witch (shotgun would storm this proxy).
			SiHealthHookRecvTable(cc->table, cc->name);
			if (g_offHealth < 0) g_offHealth = FindOffset(cc->table, "m_iHealth");
			if (g_offLifeState < 0) g_offLifeState = FindOffset(cc->table, "m_lifeState");
			if (g_offObserverMode < 0) g_offObserverMode = FindOffset(cc->table, "m_iObserverMode");
		}
		if (!strcmp(cc->name, "CBaseEntity") || !strcmp(cc->name, "CBasePlayer") || !strcmp(cc->name, "CTerrorPlayer")) {
			if (g_offTeam < 0) g_offTeam = FindOffset(cc->table, "m_iTeamNum");
			if (g_offHealth < 0) g_offHealth = FindOffset(cc->table, "m_iHealth");
			if (g_offLifeState < 0) g_offLifeState = FindOffset(cc->table, "m_lifeState");
			if (g_offAbsVelocity < 0) g_offAbsVelocity = FindOffset(cc->table, "m_vecVelocity[0]");
			if (g_offEffects < 0) g_offEffects = FindOffset(cc->table, "m_fEffects");
			if (g_offRenderMode < 0) g_offRenderMode = FindOffset(cc->table, "m_nRenderMode");
			if (g_offClrRender < 0) g_offClrRender = FindOffset(cc->table, "m_clrRender");
			if (g_offOwnerEntity < 0) g_offOwnerEntity = FindOffset(cc->table, "m_hOwnerEntity");
			if (g_offModelIndex < 0) g_offModelIndex = FindOffset(cc->table, "m_nModelIndex");
		}
		if (!strcmp(cc->name, "CTerrorWeapon") || !strcmp(cc->name, "CBaseCombatWeapon")
			|| !strcmp(cc->name, "CWeaponCSBase") || !strcmp(cc->name, "CPistol")) {
			if (g_offWeaponOwner < 0) g_offWeaponOwner = FindOffset(cc->table, "m_hOwner");
			if (g_offClip1 < 0) g_offClip1 = FindOffset(cc->table, "m_iClip1");
			if (g_offAmmoType < 0) g_offAmmoType = FindOffset(cc->table, "m_iPrimaryAmmoType");
			if (g_offNextPrimaryAttack < 0) {
				int o = FindOffset(cc->table, "m_flNextPrimaryAttack");
				if (o >= 0 && o <= 0x2000) g_offNextPrimaryAttack = o;
			}
			if (g_offNextSecondaryAttack < 0) {
				int o = FindOffset(cc->table, "m_flNextSecondaryAttack");
				if (o >= 0 && o <= 0x2000) g_offNextSecondaryAttack = o;
			}
			if (g_offPlaybackRate < 0) {
				int o = FindOffset(cc->table, "m_flPlaybackRate");
				if (o >= 0 && o <= 0x2000) g_offPlaybackRate = o;
			}
			if (g_offInReload < 0) {
				int o = FindOffset(cc->table, "m_bInReload");
				if (o < 0) o = FindOffset(cc->table, "m_fInReload");
				if (o >= 0 && o <= 0x2000) g_offInReload = o;
			}
		}
		if (!strcmp(cc->name, "CWeaponSpawn")) {
			if (g_offWeaponID < 0) g_offWeaponID = FindOffset(cc->table, "m_weaponID");
		}
		if (!strcmp(cc->name, "CLunge") && g_offIsLunging < 0)
			g_offIsLunging = FindOffset(cc->table, "m_isLunging");
		// 砍舌提示 HUD：CTongue（DT_AbilityTongue）三属性；m_potentialTarget 是表顶层 EHANDLE，不在 local 子表。
		if (g_offTonguePotentialTarget < 0 && (!strcmp(cc->name, "CTongue")
			|| (cc->table->name && !strcmp(cc->table->name, "DT_AbilityTongue")))) {
			g_offTonguePotentialTarget = FindOffset(cc->table, "m_potentialTarget");
			g_offTongueStateNv = FindOffset(cc->table, "m_tongueState");
			g_offTongueTipPos = FindOffset(cc->table, "m_tipPosition");
		}
		if (!strcmp(cc->name, "CPredictedViewModel") || !strcmp(cc->name, "CBaseViewModel")
			|| !strcmp(cc->name, "CTerrorViewModel") || !strcmp(cc->name, "CBaseAnimating")) {
			if (g_offAnimSequence < 0)
				g_offAnimSequence = FindOffset(cc->table, "m_nSequence");
			if (g_offAnimCycle < 0)
				g_offAnimCycle = FindOffset(cc->table, "m_flCycle");
			if (g_offPlaybackRate < 0) {
				int o = FindOffset(cc->table, "m_flPlaybackRate");
				if (o >= 0 && o <= 0x2000) g_offPlaybackRate = o;
			}
			if (g_offModelScale < 0) {
				int o = FindOffset(cc->table, "m_flModelScale");
				if (o >= 0 && o <= 0x2000) g_offModelScale = o;
			}
		}
		if (!strcmp(cc->name, "Infected") || !strcmp(cc->name, "Witch")) {
			int hpOff = FindOffset(cc->table, "m_iHealth");
			int orgOff = FindOffset(cc->table, "m_vecOrigin");
			int lifeOff = FindOffset(cc->table, "m_lifeState");
			Log("class %s m_iHealth off=%d m_vecOrigin off=%d m_lifeState off=%d hasProxyProp=%d",
				cc->name, hpOff, orgOff, lifeOff, FindRecvProp(cc->table, "m_iHealth") ? 1 : 0);
			if (orgOff >= 0 && orgOff <= 0x4000 && g_offOriginCommon < 0)
				g_offOriginCommon = orgOff;
			if (hpOff >= 0 && hpOff <= 0x4000 && g_offHealthCommon < 0)
				g_offHealthCommon = hpOff;
			// Always prefer Infected's own lifeState — player offset is wrong on CI and blocked all hits.
			if (lifeOff >= 0 && lifeOff <= 0x4000)
				g_offLifeStateCommon = lifeOff;
			if (!strcmp(cc->name, "Witch")) {
				if (g_offWitchRage < 0) {
					const int o = FindOffset(cc->table, "m_rage");
					if (o >= 0 && o <= 0x4000) g_offWitchRage = o;
				}
				if (g_offWitchWanderRage < 0) {
					const int o = FindOffset(cc->table, "m_wanderRage");
					if (o >= 0 && o <= 0x4000) g_offWitchWanderRage = o;
				}
			}
		}
	}
	Log("throw preview collision-group netvar=%d", g_offThrowCollisionGroup);
	Log("health proxy hooks total=%d lifeState=%d lifeStateCI=%d hpCommon=%d",
		SiHealthProxyHookCount(), g_offLifeState, g_offLifeStateCommon, g_offHealthCommon);
	Log("ckpt-dmg tank=%d witch=%d", g_offCheckpointDamageToTank, g_offCheckpointDamageToWitch);
	Log("witch netvars rage=%d wander=%d", g_offWitchRage, g_offWitchWanderRage);
	Log("ckpt-ledger zk=%d hs=%d incap=%d death=%d revive=%d ff=%d",
		g_offCkptZombieKills, g_offCkptHeadshots, g_offCkptIncaps, g_offCkptDeaths,
		g_offCkptReviveOther, g_offCkptSurvivorDamage);
	Log("skeet action netvars customAbility=%d hunterPounce=%d lunge=%d",
		g_offCustomAbility, g_offIsAttemptingToPounce, g_offIsLunging);
	Log("teamhud cap tongue=%d pounce=%d jockey=%d carry=%d pummel=%d hangT=%d revive=%d prog=%d/%d adrenActive=%d",
		g_offTongueOwner, g_offPounceAttacker, g_offJockeyAttacker, g_offCarryAttacker,
		g_offPummelAttacker, g_offHangingTongue, g_offReviveOwner, g_offProgStart, g_offProgDur,
		g_offAdrenalineActive);
	StaggerHudResolveActivityFn();
	Log("staggerhud netvars timer=%d start=%d dist=%d sequence=%d cycle=%d",
		g_offStaggerTimer, g_offStaggerStart, g_offStaggerDist, g_offAnimSequence, g_offAnimCycle);
}



