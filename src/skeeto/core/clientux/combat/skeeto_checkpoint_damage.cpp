#include "clientux/combat/skeeto_checkpoint_damage.h"

#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_view.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_player_info.h"
#include "bus/skeeto_feature_gate.h"
#include "bus/skeeto_paint_pawn.h"
#include "clientux/combat/skeeto_attack_attribution.h"
#include "clientux/combat/skeeto_cf_feedback_runtime.h"
#include "clientux/combat/skeeto_client_dmg_num.h"
#include "clientux/combat/skeeto_damage_events_queue.h"
#include "clientux/combat/skeeto_damage_kill_hud.h"
#include "clientux/combat/skeeto_hit_feedback.h"
#include "clientux/combat/skeeto_hit_feedback_runtime_externs.h"
#include "clientux/combat/skeeto_si_health.h"
#include "clientux/listen/skeeto_listen_local.h"
#include "clientux/listen/skeeto_listen_local_externs.h"
#include "clientux/system/skeeto_local_play.h"
#include "hud/satellite/skeeto_hud.h"
#include "settings/skeeto_clientux_settings.h"
#include "shared/skeeto_runtime.h"

#include <cmath>
#include <cstring>

static int g_ckptDmgTankLast = -1;
static int g_ckptDmgWitchLast = -1;
static bool g_ckptDmgHaveSample = false;
static int g_ckptWitchCachedId = 0;
static int g_ckptTankCachedId = 0;

void CheckpointDmgResetSample() {
	g_ckptDmgTankLast = -1;
	g_ckptDmgWitchLast = -1;
	g_ckptDmgHaveSample = false;
}

void CheckpointDmgResetMap() {
	CheckpointDmgResetSample();
	g_ckptWitchCachedId = 0;
	g_ckptTankCachedId = 0;
}

void CheckpointOnTankSpawn(int userId) {
	const int entity = userId > 0 ? EngPlayerForUserID(userId) : 0;
	if (entity > 0) g_ckptTankCachedId = entity;
}

bool CheckpointObserveWitch(int entity) {
	if (entity <= 0) return false;
	g_ckptWitchCachedId = entity;
	return true;
}

int CheckpointWitchKillTarget(void* event) {
	// An explicit zero is not a missing event field.
	return EvInt(event, "witchid", g_ckptWitchCachedId);
}

void CheckpointOnWitchKilled() {
	g_ckptWitchCachedId = 0;
}

bool CheckpointReadHostWitchHealth(int* health, int* maximum) {
	return ListenIsHost() && g_ckptWitchCachedId > 0
		&& ListenReadWitchHealth(g_ckptWitchCachedId, health, maximum);
}

static bool CheckpointDmgWanted() {
	if (g_offCheckpointDamageToTank < 0 && g_offCheckpointDamageToWitch < 0)
		return false;
	return HitModeSiAllowed() || HitModeCiAllowed() || g_optClientDmgNum
		|| DamageKillHudNeedsSpecialDamage() || CfFeedbackWanted();
}

static bool CheckpointTankReadPos(int id, void** outEnt, float* outPos) {
	if (id <= 0 || id > 32) return false;
	if (!g_entlist || g_offTeam < 0 || g_offZombieClass < 0 || g_offLifeState < 0
		|| g_offOrigin < 0 || g_offOrigin > 0x4000)
		return false;
	void* e = EntGet(id);
	if (!EntReadable(e) || !EntNetworkable(id)) return false;
	const int* team = (const int*)((const uint8_t*)e + g_offTeam);
	const int* zc = (const int*)((const uint8_t*)e + g_offZombieClass);
	const uint8_t* life = (const uint8_t*)e + g_offLifeState;
	if (!PtrCommitted(team) || !PtrCommitted(zc) || !PtrCommitted(life)) return false;
	if (*team != 3 || *zc != 8 || *life != 0) return false;
	const float* o = (const float*)((const uint8_t*)e + g_offOrigin);
	if (!PtrCommitted(o)) return false;
	if (outEnt) *outEnt = e;
	if (outPos) { outPos[0] = o[0]; outPos[1] = o[1]; outPos[2] = o[2]; }
	return true;
}

// Checkpoint totals do not name which Tank was hit. With several alive: HP-bar
// lock → recent nearby impact → aim cone (min score) → prior cache. Never the
// lowest entity index just because it appears first.
static int CheckpointFindAliveTank(void** outEnt, float* outPos) {
	if (outEnt) *outEnt = nullptr;
	int ids[8]{};
	void* ents[8]{};
	float poss[8][3]{};
	int n = 0;
	for (int i = 1; i <= 32 && n < 8; ++i) {
		if (!CheckpointTankReadPos(i, &ents[n], poss[n])) continue;
		ids[n++] = i;
	}
	if (n <= 0) {
		g_ckptTankCachedId = 0;
		return 0;
	}
	int pick = 0;
	if (n > 1) {
		// Prefer the tracked bar, then a still-valid local hit on the same pawn.
		const DWORD now = GetTickCount();
		bool chose = false;
		for (int i = 0; i < n; ++i) {
			const TankFocus focus = SiHealthTankFocus(ids[i], ents[i], now);
			if (focus == TankFocus::None) continue;
			pick = i;
			chose = true;
			if (focus == TankFocus::HealthBar) break;
		}
		if (!chose && g_haveImpactPos) {
			const DWORD gunAt = g_lastLocalGunImpactAt.load(std::memory_order_relaxed);
			if (gunAt && now - gunAt < 500u) {
				constexpr float kMaxDist2 = 180.f * 180.f;
				float best = kMaxDist2;
				for (int i = 0; i < n; ++i) {
					const float dx = poss[i][0] - g_lastImpactPos[0];
					const float dy = poss[i][1] - g_lastImpactPos[1];
					const float dz = poss[i][2] + 40.f - g_lastImpactPos[2];
					const float d2 = dx * dx + dy * dy + dz * dz;
					if (d2 < best) { best = d2; pick = i; chose = true; }
				}
			}
		}
		if (!chose) {
			float eye[3]{};
			float forward[3]{};
			// ~35° cone — do not force-pick a Tank behind / beside the crosshair.
			float bestScore = 0.82f;
			if (LocalEyePos(eye)) {
				float angles[3]{};
				EngGetViewAngles(angles);
				AngleVectors(angles[0], angles[1], forward);
				for (int i = 0; i < n; ++i) {
					const float dx = poss[i][0] - eye[0];
					const float dy = poss[i][1] - eye[1];
					const float dz = poss[i][2] + 40.f - eye[2];
					const float len = sqrtf(dx * dx + dy * dy + dz * dz);
					if (len <= 1.f) continue;
					const float score = (dx * forward[0] + dy * forward[1] + dz * forward[2]) / len;
					if (score > bestScore) {
						bestScore = score;
						pick = i;
						chose = true;
					}
				}
			}
		}
		if (!chose) {
			for (int i = 0; i < n; ++i) {
				if (ids[i] == g_ckptTankCachedId) { pick = i; break; }
			}
		}
	}
	g_ckptTankCachedId = ids[pick];
	if (outEnt) *outEnt = ents[pick];
	if (outPos) {
		outPos[0] = poss[pick][0];
		outPos[1] = poss[pick][1];
		outPos[2] = poss[pick][2];
	}
	return ids[pick];
}

// O(1)/O(8): cached Trace id, then g_witchId slots. Never scan EntHighestIndex here.
static bool CheckpointWitchReadPos(int id, float (&outPos)[3]) {
	if (id <= 0 || id >= 2048) return false;
	if (!IsWitchClass(EntNetClassName(id))) return false;
	void* e = EntGet(id);
	if (!EntReadable(e)) return false;
	if (g_offLifeStateCommon >= 0 && g_offLifeStateCommon <= 0x4000) {
		const uint8_t* life = (const uint8_t*)e + g_offLifeStateCommon;
		if (!PtrCommitted(life) || *life != 0) return false;
	}
	const int orgOff = (g_offOriginCommon >= 0 && g_offOriginCommon <= 0x4000)
		? g_offOriginCommon : g_offOrigin;
	if (orgOff < 0 || orgOff > 0x4000) return false;
	const float* o = (const float*)((const uint8_t*)e + orgOff);
	if (!PtrCommitted(o)) return false;
	memcpy(outPos, o, sizeof(outPos));
	return true;
}

static int CheckpointFindWitchTarget(float (&outPos)[3]) {
	if (!g_entlist) return 0;

	if (CheckpointWitchReadPos(g_ckptWitchCachedId, outPos))
		return g_ckptWitchCachedId;

	float eye[3]{};
	float forward[3]{};
	const bool haveAim = LocalEyePos(eye);
	if (haveAim) {
		float angles[3]{};
		EngGetViewAngles(angles);
		AngleVectors(angles[0], angles[1], forward);
	}

	int bestId = 0;
	float bestScore = -1e30f;
	for (int i = 0; i < 8; ++i) {
		const int id = g_witchId[i];
		float pos[3]{};
		if (!CheckpointWitchReadPos(id, pos)) continue;
		float score = 0.f;
		if (haveAim) {
			const float dx = pos[0] - eye[0], dy = pos[1] - eye[1], dz = pos[2] + 40.f - eye[2];
			const float len = sqrtf(dx * dx + dy * dy + dz * dz);
			if (len > 1.f)
				score = (dx * forward[0] + dy * forward[1] + dz * forward[2]) / len;
		}
		if (!bestId || score > bestScore) {
			bestId = id;
			memcpy(outPos, pos, sizeof(outPos));
			bestScore = score;
		}
	}
	g_ckptWitchCachedId = bestId;
	return bestId;
}

// Paint / game thread. O(1) when options off; two int reads on local survivor when on.
// Positive local deltas drive Tank/Witch hit FX and damage numbers (own hits only).
void CheckpointDamagePaintPump() {
	if (!CheckpointDmgWanted() || !g_run.load(std::memory_order_relaxed) || !SkeetoFeaturesOn()
		|| !FeedbackLocalSurvivorActive() || !g_engine || !EngInGame()) {
		if (g_ckptDmgHaveSample) CheckpointDmgResetSample();
		return;
	}
	const int local = g_paintPawn.index.load(std::memory_order_relaxed);
	if (local <= 0) { CheckpointDmgResetSample(); return; }
	void* me = EntGet(local);
	if (!EntReadable(me)) { CheckpointDmgResetSample(); return; }
	WitchHpApplyPending();

	int tankDmg = -1, witchDmg = -1;
	if (g_offCheckpointDamageToTank >= 0 && g_offCheckpointDamageToTank <= 0x4000) {
		int* p = (int*)((uint8_t*)me + g_offCheckpointDamageToTank);
		if (!PtrCommitted(p)) return;
		tankDmg = *p;
		if (tankDmg < 0 || tankDmg > 1000000) return;
	}
	if (g_offCheckpointDamageToWitch >= 0 && g_offCheckpointDamageToWitch <= 0x4000) {
		int* p = (int*)((uint8_t*)me + g_offCheckpointDamageToWitch);
		if (!PtrCommitted(p)) return;
		witchDmg = *p;
		if (witchDmg < 0 || witchDmg > 1000000) return;
	}

	if (!g_ckptDmgHaveSample) {
		g_ckptDmgTankLast = tankDmg;
		g_ckptDmgWitchLast = witchDmg;
		g_ckptDmgHaveSample = true;
		return;
	}
	// Reuse the HP-attribution timestamps: bullet_impact and melee/chainsaw
	// sampling, never weapon_fire. Only gate Hit FX; always advance totals below.
	const bool bossHitAllowed = !(HitModeSiAllowed() || HitModeCiAllowed())
		|| HitFeedbackBossActiveAttack(GetTickCount());

	if (tankDmg >= 0 && g_ckptDmgTankLast >= 0 && tankDmg > g_ckptDmgTankLast
		&& !ListenDamageSourceAvailable(ListenDamageSource::Tank)) {
		const int delta = tankDmg - g_ckptDmgTankLast;
		void* tankEnt = nullptr;
		float pos[3]{};
		const int tankId = CheckpointFindAliveTank(&tankEnt, pos);
		if (CfFeedbackWanted()) CfFeedbackEnqueue(1, tankId > 0 ? CfFeedbackSiTarget(tankId) : 1500000000, delta, 1, 0, 1);
		if (tankId > 0) {
			if ((g_optClientDmgNum || DamageKillHudNeedsSpecialDamage()))
				ClientUxDmgOnSi(tankEnt, tankId, delta);
			if (bossHitAllowed && (HitModeSiAllowed() || HitModeCiAllowed()))
				HitFeedbackSiHit(pos[0], pos[1], pos[2] + 40.f, tankId);
			if (HitFeedbackTakeDetectionLog()) {
				Log("ckpt-tank dmg=%d id=%d total=%d hit_allowed=%d active_only=%d",
					delta, tankId, tankDmg, bossHitAllowed ? 1 : 0, g_optBossHitActiveOnly ? 1 : 0);
			}
		}
	}
	if (witchDmg >= 0 && g_ckptDmgWitchLast >= 0 && witchDmg > g_ckptDmgWitchLast
		&& !ListenDamageSourceAvailable(ListenDamageSource::Witch)) {
		const int delta = witchDmg - g_ckptDmgWitchLast;
		float pos[3]{};
		const int witchId = CheckpointFindWitchTarget(pos);
		if (CfFeedbackWanted()) CfFeedbackEnqueue(1, CfFeedbackWitchTarget(witchId), delta, 1, 0, 2);
		if (witchId > 0) {
			ClientUxDmgOnWitchEnt(witchId, pos, delta);
			if (bossHitAllowed && (HitModeSiAllowed() || HitModeCiAllowed()))
				HitFeedbackCi("hit", true, false, true, pos[0], pos[1], pos[2] + 40.f);
			if (HitFeedbackTakeDetectionLog()) {
				Log("ckpt-witch dmg=%d id=%d total=%d hit_allowed=%d active_only=%d",
					delta, witchId, witchDmg, bossHitAllowed ? 1 : 0, g_optBossHitActiveOnly ? 1 : 0);
			}
		} else {
			// No cached Witch id: place FX at recent local impact or eye. Never scan entlist.
			float posFb[3]{};
			bool havePos = false;
			if (g_haveImpactPos) {
				posFb[0] = g_lastImpactPos[0];
				posFb[1] = g_lastImpactPos[1];
				posFb[2] = g_lastImpactPos[2];
				havePos = true;
			} else if (LocalEyePos(posFb)) {
				posFb[2] += 8.f;
				havePos = true;
			}
			if (havePos) {
				ClientUxDmgOnWitchEnt(0, posFb, delta);
				if (bossHitAllowed && (HitModeSiAllowed() || HitModeCiAllowed()))
					HitFeedbackCi("hit", true, false, true, posFb[0], posFb[1], posFb[2] + 40.f);
			}
		}
	}

	// Chapter/reset can drop totals; resync without firing.
	if (tankDmg >= 0) g_ckptDmgTankLast = tankDmg;
	if (witchDmg >= 0) g_ckptDmgWitchLast = witchDmg;
}
