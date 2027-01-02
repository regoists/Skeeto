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

// Paint invalidates the session without waiting for in-flight sound hooks.
// Zero keeps the hook off until an explicit enable or the next playable Paint.
struct GunFeelSample {
	char name[160];
	DWORD at;
	unsigned session;
};

static_assert(std::atomic<unsigned>::is_always_lock_free);
static std::atomic<unsigned> g_captureSession{0};
static std::atomic_flag g_sampleBusy = ATOMIC_FLAG_INIT;
static GunFeelSample g_note{};
static char g_gunFeelTail[160]{};
static DWORD g_gunFeelTailAt = 0;
static float g_gunFeelTailVol = 0.f;
static DWORD g_gunFeelWaitUntil = 0;
static DWORD g_gunFeelWaitSince = 0;

void GunFeelStart() {
	static unsigned next = 0;
	if (++next == 0) ++next;
	g_captureSession.store(next, std::memory_order_release);
}

void GunFeelStop() {
	g_captureSession.store(0, std::memory_order_release);
	g_gunFeelWaitUntil = 0;
	g_gunFeelTailAt = 0;
	g_gunFeelTail[0] = 0;
}

unsigned GunFeelCaptureSession() {
	return g_captureSession.load(std::memory_order_acquire);
}

// Never wait in either callback. A busy reader can retry on the next Paint
// within the existing 120 ms window. A competing publisher skips this sample.
void GunFeelPublishSample(unsigned session, const char* sample) {
	GunFeelSample note;
	strncpy(note.name, sample, sizeof(note.name) - 1);
	note.name[sizeof(note.name) - 1] = 0;
	note.at = GetTickCount();
	note.session = session;
	if (g_sampleBusy.test_and_set(std::memory_order_acquire)) return;
	if (session == GunFeelCaptureSession()) g_note = note;
	g_sampleBusy.clear(std::memory_order_release);
}

static bool GunFeelCopyNoted(GunFeelSample& note) {
	if (g_sampleBusy.test_and_set(std::memory_order_acquire)) return false;
	note = g_note;
	g_sampleBusy.clear(std::memory_order_release);
	return note.at && note.session && note.session == GunFeelCaptureSession();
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
		g_gunFeelTailVol = vol * 0.55f;
		g_gunFeelTailAt = GetTickCount() + 90;
	}
}

void GunFeelPump() {
	if (!g_optGunFeel || g_optClientDspLock || g_hudVisibility.pauseSampling || !SkeetoFeaturesOn()
		|| !EngInGame() || EngDrawingLoading()) {
		GunFeelStop();
		return;
	}
	if (!GunFeelCaptureSession()) GunFeelStart();
	const DWORD now = GetTickCount();
	if (g_gunFeelTailAt && (LONG)(now - g_gunFeelTailAt) >= 0) {
		char tail[160]{};
		strncpy(tail, g_gunFeelTail, sizeof(tail) - 1);
		const float vol = g_gunFeelTailVol;
		g_gunFeelTailAt = 0;
		g_gunFeelTail[0] = 0;
		if (tail[0] && vol > 0.f)
			EngEmitLocalSfxBus(tail, vol, SfxEmitBus::ClientUx, 58);
	}
	if (!g_gunFeelWaitUntil) return;
	GunFeelSample note;
	if (GunFeelCopyNoted(note)
		&& (LONG)(note.at - g_gunFeelWaitSince) >= 0
		&& (LONG)(now - note.at) <= 120) {
		g_gunFeelWaitUntil = 0;
		GunFeelEmitLayer(note.name);
		return;
	}
	if ((LONG)(now - g_gunFeelWaitUntil) >= 0) {
		g_gunFeelWaitUntil = 0;
		GunFeelEmitLayer(GunFeelFallbackSample());
	}
}

void GunFeelOnLocalShot() {
	if (!g_optGunFeel || g_optClientDspLock || g_hudVisibility.pauseSampling || g_gunFeel.gain <= 0) return;
	if (!SkeetoFeaturesOn() || !EngInGame() || EngDrawingLoading()) return;
	GunFeelSample note;
	const DWORD now = GetTickCount();
	if (GunFeelCopyNoted(note) && (LONG)(now - note.at) >= 0 && (LONG)(now - note.at) <= 120) {
		g_gunFeelWaitUntil = 0;
		GunFeelEmitLayer(note.name);
		return;
	}
	g_gunFeelWaitSince = now;
	g_gunFeelWaitUntil = now + 120;
}
