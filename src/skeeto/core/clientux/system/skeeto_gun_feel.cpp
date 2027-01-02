#include "clientux/system/skeeto_gun_feel.h"
#include "clientux/system/skeeto_audio_modes.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_sound.h"
#include "bus/skeeto_feature_gate.h"
#include "settings/skeeto_hud_visibility.h"
#include <Windows.h>
#include <atomic>
#include <cstring>

GunFeelSettings g_gunFeel{};

// Latest gunfire path seen by S_StartSound. The hook only publishes the name.
// Paint emits the layer. Seqlock avoids a torn path.
static char g_gunFeelNoted[160]{};
static std::atomic<unsigned> g_gunFeelNoteSeq{0};
static std::atomic<DWORD> g_gunFeelNoteAt{0};
static char g_gunFeelTail[160]{};
static DWORD g_gunFeelTailAt = 0;
static int g_gunFeelTailPitch = 100;
static float g_gunFeelTailVol = 0.f;
static DWORD g_gunFeelWaitUntil = 0;
static DWORD g_gunFeelWaitSince = 0;

void GunFeelStop() {
	g_gunFeelWaitUntil = 0;
	g_gunFeelTailAt = 0;
	g_gunFeelTail[0] = 0;
}

void GunFeelPublishSample(const char* sample) {
	const unsigned seq = g_gunFeelNoteSeq.load(std::memory_order_relaxed);
	g_gunFeelNoteSeq.store(seq + 1, std::memory_order_release);
	strncpy(g_gunFeelNoted, sample, sizeof(g_gunFeelNoted) - 1);
	g_gunFeelNoted[sizeof(g_gunFeelNoted) - 1] = 0;
	g_gunFeelNoteAt.store(GetTickCount(), std::memory_order_relaxed);
	g_gunFeelNoteSeq.store(seq + 2, std::memory_order_release);
}

static bool GunFeelCopyNoted(char* out, int cap, DWORD* atOut) {
	if (!out || cap < 2) return false;
	out[0] = 0;
	if (atOut) *atOut = 0;
	for (int attempt = 0; attempt < 2; ++attempt) {
		const unsigned a = g_gunFeelNoteSeq.load(std::memory_order_acquire);
		if (a & 1u) continue;
		const DWORD at = g_gunFeelNoteAt.load(std::memory_order_relaxed);
		strncpy(out, g_gunFeelNoted, cap - 1);
		out[cap - 1] = 0;
		const unsigned b = g_gunFeelNoteSeq.load(std::memory_order_acquire);
		if (a == b && out[0] && at) {
			if (atOut) *atOut = at;
			return true;
		}
	}
	return false;
}

static const char* GunFeelFallbackSample() {
	return "weapons/rifle/gunfire/rifle_fire_1.wav";
}

static void GunFeelEmitLayer(const char* sample) {
	if (!sample || !sample[0] || g_gunFeel.gain <= 0) return;
	static const int kPitch[] = { 168, 45, 78, 210 };
	const int preset = GunFeelSettings::NormalizePreset(g_gunFeel.preset);
	float vol = g_gunFeel.gain / 100.f;
	if (vol > 1.f) vol = 1.f;
	if (g_optGunReverb) vol *= 0.75f;
	EngEmitLocalSfxBus(sample, vol, SfxEmitBus::ClientUx, kPitch[preset]);
	if (preset == 2) {
		strncpy(g_gunFeelTail, sample, sizeof(g_gunFeelTail) - 1);
		g_gunFeelTail[sizeof(g_gunFeelTail) - 1] = 0;
		g_gunFeelTailPitch = 58;
		g_gunFeelTailVol = vol * 0.55f;
		g_gunFeelTailAt = GetTickCount() + 90;
	}
}

void GunFeelPump() {
	if (!g_optGunFeel || g_optClientDspLock || g_optPauseSampling || !SkeetoFeaturesOn()
		|| !EngInGame() || EngDrawingLoading()) {
		GunFeelStop();
		return;
	}
	const DWORD now = GetTickCount();
	if (g_gunFeelTailAt && (LONG)(now - g_gunFeelTailAt) >= 0) {
		char tail[160]{};
		strncpy(tail, g_gunFeelTail, sizeof(tail) - 1);
		const int pitch = g_gunFeelTailPitch;
		const float vol = g_gunFeelTailVol;
		g_gunFeelTailAt = 0;
		g_gunFeelTail[0] = 0;
		if (tail[0] && vol > 0.f)
			EngEmitLocalSfxBus(tail, vol, SfxEmitBus::ClientUx, pitch);
	}
	if (!g_gunFeelWaitUntil) return;
	char noted[160]{};
	DWORD at = 0;
	if (GunFeelCopyNoted(noted, (int)sizeof(noted), &at)
		&& (LONG)(at - g_gunFeelWaitSince) >= 0
		&& (LONG)(now - at) <= 120) {
		g_gunFeelWaitUntil = 0;
		GunFeelEmitLayer(noted);
		return;
	}
	if ((LONG)(now - g_gunFeelWaitUntil) >= 0) {
		g_gunFeelWaitUntil = 0;
		GunFeelEmitLayer(GunFeelFallbackSample());
	}
}

void GunFeelOnLocalShot() {
	if (!g_optGunFeel || g_optClientDspLock || g_optPauseSampling || g_gunFeel.gain <= 0) return;
	if (!SkeetoFeaturesOn() || !EngInGame() || EngDrawingLoading()) return;
	char noted[160]{};
	DWORD at = 0;
	const DWORD now = GetTickCount();
	if (GunFeelCopyNoted(noted, (int)sizeof(noted), &at) && (LONG)(now - at) >= 0 && (LONG)(now - at) <= 120) {
		g_gunFeelWaitUntil = 0;
		GunFeelEmitLayer(noted);
		return;
	}
	g_gunFeelWaitSince = now;
	g_gunFeelWaitUntil = now + 120;
}
