#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_engine_sound.h"

extern void* g_engineSound;
static bool g_emitSoundOk = true;
static constexpr int kEmitSoundIdx = 5; // First EmitSound overload (L4D2 hl2sdk).
static constexpr int kVmtEngineSoundEmitAtten = 6;

using LocalEmitSoundFn = void(__thiscall*)(void*, void*, int, int, const char*,
	float, float, int, int, const float*, const float*, void*, bool, float, int);

extern bool g_silentSiSoundsPrepared;

// IRecipientFilter (MSVC vtable[0]=dtor) — local player only.
struct SkRcptFilter {
	virtual ~SkRcptFilter() {}
	virtual bool IsReliable() { return false; }
	virtual bool IsInitMessage() { return false; }
	virtual int GetRecipientCount() { return 1; }
	virtual int GetRecipientIndex(int) {
		const int local = g_engine ? EngLocal() : 1;
		return local > 0 ? local : 1;
	}
};

// EmitSound(CHAN_STATIC family, ATTN_NONE): same SFX bus as gunfire UI, full loudness at 1.0.
// EmitAmbientSound was much quieter (ambient ducking in L4D2 combat).
// SfxEmitBus → skeeto_engine_helpers.h

static void* LocalSfxTarget() {
	if (!g_engineSound || !g_emitSoundOk) return nullptr;
	void** table = nullptr;
	void* target = nullptr;
	if (!skmem::Copy(&table, g_engineSound, sizeof(table)) || !table ||
		!skmem::Copy(&target, table + kEmitSoundIdx, sizeof(target))) return nullptr;
	return target && IsExec(target) ? target : nullptr;
}

// Paint only. A failed readiness check must not disable other SFX consumers.
bool EngLocalSfxAvailable() {
	return LocalSfxTarget() != nullptr;
}

bool EngEmitLocalSfxBus(const char* sample, float vol, SfxEmitBus bus, int pitch) {
	if (!sample || !sample[0] || !g_engineSound) return false;
	auto fn = (LocalEmitSoundFn)LocalSfxTarget();
	if (!fn) {
		g_emitSoundOk = false;
		return false;
	}
	if (vol < 0.f) vol = 0.f;
	if (vol > 1.f) vol = 1.f;
	if (pitch < 1) pitch = 1;
	if (pitch > 255) pitch = 255;

	SkRcptFilter filter;
	// Separate rotating pools so delayed shell/clank SFX cannot stomp kill feedback.
	static unsigned s_rotKill = 0;
	static unsigned s_rotUx = 0;
	int chan = 152; // Dedicated channel outside both rotating pools.
	if (bus == SfxEmitBus::KillFeedback)
		chan = 136 + (int)(s_rotKill++ & 7);
	else if (bus == SfxEmitBus::ClientUx)
		chan = 144 + (int)(s_rotUx++ & 7);

	fn(g_engineSound, &filter,
		-1,   // SOUND_FROM_LOCAL_PLAYER
		chan,
		sample,
		vol,
		0.0f, // ATTN_NONE
		0,
		pitch,
		nullptr, nullptr, nullptr,
		true,
		0.0f,
		-1);
	return true;
}

bool EngEmitLocalSfx(const char* sample, float vol) {
	return EngEmitLocalSfxBus(sample, vol, SfxEmitBus::KillFeedback);
}

int EngEmitLocalSpatialVoice(int entIndex, const char* sample, const float origin[3]) {
	if (!g_silentSiSoundsPrepared || !g_engineSound || !IfaceAlive(g_engineSound)
		|| !sample || !sample[0] || !origin) return -1;
	auto fn = (LocalEmitSoundFn)VGet(g_engineSound, kVmtEngineSoundEmitAtten);
	if (!fn || !IsExec((void*)fn)) return -1;
	SkRcptFilter filter;
	fn(g_engineSound, &filter,
		entIndex,
		6,     // CHAN_STATIC: dedicated channel; CHAN_AUTO can be replaced by entity voice
		sample,
		1.0f,
		0.8f,  // ATTN_NORM: spatial and distance-attenuated, never map-wide
		0,
		100,
		origin, nullptr, nullptr,
		true,
		0.0f,
		-1);
	using GetGuidFn = int(__thiscall*)(void*);
	auto getGuid = (GetGuidFn)VGet(g_engineSound, 14);
	return getGuid && IsExec((void*)getGuid) ? getGuid(g_engineSound) : -1;
}
