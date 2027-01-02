#include "hud/world/skeeto_si_head_mark.h"
#include "bus/engine/skeeto_sequence_activity.h"
#include "clientux/system/skeeto_local_play.h"
#include "bus/engine/skeeto_netvars.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_recv_table.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_engine_view.h"
#include "bus/helpers/skeeto_engine_trace.h"
#include "shared/skeeto_trace_types.h"

#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <algorithm>
#include <memory>

namespace {
constexpr int kMaxBones = 128;
constexpr int kHitboxStride = 68;
constexpr int kHitboxSetStride = 12;
constexpr int kHitgroupHead = 1;
constexpr int kBoneUsedByHitbox = 0x00000100;
constexpr int kStudioId = 0x54534449;
constexpr int kOffStudioLength = 76;
constexpr int kOffStudioBones = 156;
constexpr int kOffStudioBoneIndex = 160;
constexpr int kOffStudioHitboxSets = 172;
constexpr int kOffStudioHitboxSetIndex = 176;
constexpr int kBoneStride = 216;
constexpr int kVmtGetClientRenderable = 5;
constexpr int kVmtRenderableUnknown = 0;
constexpr int kVmtSetupBones = 13;
// Retail C_BaseAnimating::SetupBones copies this renderable cache when the caller buffer is large enough.
constexpr int kRenderableBoneCache = 0x8F4;
constexpr int kRenderableBoneCount = 0x900;
constexpr int kMaxHeadshotMarks = 4;

// Retail x86 client GetClientRenderable / C_BaseAnimating::SetupBones shapes.
// A mismatch means this build is not the verified call path, so the mark stays hidden.
constexpr uint8_t kGetRenderableBytes[] = { 0x85, 0xC9, 0x74, 0x04, 0x8D, 0x41, 0x04, 0xC3 };
constexpr uint8_t kSetupBonesBytes[] = {
	0x53, 0x8B, 0xDC, 0x83, 0xEC, 0x08, 0x83, 0xE4, 0xF0, 0x83, 0xC4, 0x04, 0x55, 0x8B, 0x6B, 0x04
};
constexpr uint8_t kRenderableUnknownBytes[] = { 0x8D, 0x41, 0xFC, 0xC3 };

struct HitboxSetOff {
	const void* table = nullptr;
	int off = -1;
};

float g_bones[kMaxBones][12]{};
int g_boneCopied = 0;
HitboxSetOff g_hitboxSetOff[8]{};
int g_witchMarkId[8]{};
int g_witchScanCursor = 33;
std::atomic<int> g_witchSpawnHint[4]{};
std::atomic<unsigned> g_witchSpawnSeq{0};
int g_offMoveParent = -1;
int g_offControlVictim[5] = { -1, -1, -1, -1, -1 };
bool g_controlOffReady = false;

bool Finite3(const float* v) {
	return v && v[0] == v[0] && v[1] == v[1] && v[2] == v[2];
}

bool MatchBytes(const void* fn, const uint8_t* want, int n) {
	uint8_t got[16]{};
	if (!fn || n <= 0 || n > (int)sizeof(got) || !IsExec(const_cast<void*>(fn))) return false;
	return skmem::Copy(got, fn, (size_t)n) && std::memcmp(got, want, (size_t)n) == 0;
}

int HitboxSetOffset(int ent) {
	ClientClass* cc = EntClientClass(ent);
	if (!cc || !cc->table) return -1;
	for (HitboxSetOff& slot : g_hitboxSetOff) {
		if (slot.table == cc->table) return slot.off;
	}
	const int off = FindOffset(cc->table, "m_nHitboxSet");
	for (HitboxSetOff& slot : g_hitboxSetOff) {
		if (!slot.table) {
			slot.table = cc->table;
			slot.off = (off >= 0 && off <= skmem::kEntFieldMaxOff) ? off : -1;
			return slot.off;
		}
	}
	return (off >= 0 && off <= skmem::kEntFieldMaxOff) ? off : -1;
}

bool ReadStudio(void* entity, const uint8_t*& hdr, int& length, int& bones, int& sets, int& setIndex) {
	hdr = nullptr;
	const int hdrOff = sequence_activity::StudioHeaderOffset();
	if (hdrOff < 0x100 || hdrOff > skmem::kEntFieldMaxOff) return false;
	// entity+off is CStudioHdr*; its first field is the studiohdr_t*.
	const uint8_t* studioObj = nullptr;
	if (!EntRead(entity, hdrOff, &studioObj) || !studioObj) return false;
	const uint8_t* raw = nullptr;
	if (!skmem::Copy(&raw, studioObj, sizeof(raw)) || !raw) return false;
	uint8_t prefix[180]{};
	if (!skmem::Copy(prefix, raw, sizeof(prefix))) return false;
	int id = 0, version = 0;
	std::memcpy(&id, prefix, 4);
	std::memcpy(&version, prefix + 4, 4);
	std::memcpy(&length, prefix + kOffStudioLength, 4);
	std::memcpy(&bones, prefix + kOffStudioBones, 4);
	std::memcpy(&sets, prefix + kOffStudioHitboxSets, 4);
	std::memcpy(&setIndex, prefix + kOffStudioHitboxSetIndex, 4);
	if (id != kStudioId || (version != 48 && version != 49)) return false;
	if (length < (int)sizeof(prefix) || length > 2 * 1024 * 1024) return false;
	if (bones <= 0 || bones > kMaxBones || sets <= 0 || sets > 8 || setIndex < 0) return false;
	if (setIndex + sets * kHitboxSetStride > length) return false;
	hdr = raw;
	return true;
}

bool CopyBoneCache(void* renderable) {
	int count = 0;
	const uint8_t* base = nullptr;
	if (!renderable
		|| !skmem::Copy(&count, (const uint8_t*)renderable + kRenderableBoneCount, sizeof(count))
		|| !skmem::Copy(&base, (const uint8_t*)renderable + kRenderableBoneCache, sizeof(base)))
		return false;
	if (count <= 0 || count > kMaxBones || !base) return false;
	std::memset(g_bones, 0, sizeof(g_bones));
	if (!skmem::Copy(g_bones, base, (size_t)count * sizeof(g_bones[0]))) return false;
	g_boneCopied = count;
	return true;
}

bool SetupEntityBones(void* entity, float time) {
	g_boneCopied = 0;
	void* getRenderable = VGet(entity, kVmtGetClientRenderable);
	if (!MatchBytes(getRenderable, kGetRenderableBytes, (int)sizeof(kGetRenderableBytes))) return false;
	void* renderable = nullptr;
	__try {
		renderable = ((void*(__thiscall*)(void*))getRenderable)(entity);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	if (!renderable) return false;
	void* unknown = VGet(renderable, kVmtRenderableUnknown);
	void* setup = VGet(renderable, kVmtSetupBones);
	if (!MatchBytes(unknown, kRenderableUnknownBytes, (int)sizeof(kRenderableUnknownBytes))) return false;
	const bool setupReady = MatchBytes(setup, kSetupBonesBytes, (int)sizeof(kSetupBonesBytes));
	void* owner = nullptr;
	__try {
		owner = ((void*(__thiscall*)(void*))unknown)(renderable);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		return false;
	}
	if (owner != entity) return false;
	// The drawn model already stores bone-to-world matrices on the renderable.
	// Paint only needs those matrices; rebuilding them here can fail and hide the mark.
	if (CopyBoneCache(renderable)) return true;
	if (!setupReady) return false;
	bool ok = false;
	__try {
		std::memset(g_bones, 0, sizeof(g_bones));
		ok = ((bool(__thiscall*)(void*, float*, int, int, float))setup)(
			renderable, &g_bones[0][0], kMaxBones, kBoneUsedByHitbox, time);
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		ok = false;
	}
	if (!ok) return CopyBoneCache(renderable);
	int count = 0;
	if (skmem::Copy(&count, (const uint8_t*)renderable + kRenderableBoneCount, sizeof(count))
		&& count > 0 && count <= kMaxBones)
		g_boneCopied = count;
	else
		g_boneCopied = kMaxBones;
	return true;
}

bool BoneNameIsHeadshot(const uint8_t* hdr, int length, int boneCount, int bone) {
	if (!hdr || bone < 0 || bone >= boneCount) return false;
	int boneIndex = 0;
	if (!skmem::Copy(&boneIndex, hdr + kOffStudioBoneIndex, sizeof(boneIndex))) return false;
	if (boneIndex < 4 || boneIndex > length) return false;
	const int base = boneIndex + bone * kBoneStride;
	if (base < boneIndex || base + kBoneStride > length) return false;
	int nameOff = 0;
	if (!skmem::Copy(&nameOff, hdr + base, sizeof(nameOff)) || nameOff <= 0) return false;
	const int nameAt = base + nameOff;
	if (nameAt < 0 || nameAt >= length) return false;
	char name[64]{};
	int n = length - nameAt;
	if (n > 63) n = 63;
	if (n <= 0 || !skmem::Copy(name, hdr + nameAt, (size_t)n)) return false;
	name[n] = 0;
	for (int i = 0; name[i]; ++i) {
		if (name[i] >= 'A' && name[i] <= 'Z') name[i] = (char)(name[i] - 'A' + 'a');
	}
	return std::strstr(name, "head") != nullptr || std::strstr(name, "neck") != nullptr;
}

void Transform(const float* m, const float* local, float* world) {
	world[0] = m[0] * local[0] + m[1] * local[1] + m[2] * local[2] + m[3];
	world[1] = m[4] * local[0] + m[5] * local[1] + m[6] * local[2] + m[7];
	world[2] = m[8] * local[0] + m[9] * local[1] + m[10] * local[2] + m[11];
}

// Each hitbox radius gets a native-size ring. Drawing a magnified polygon
// loses the thin outline, especially on the left half of small marks.
constexpr int kRingSide = 256, kRingMin = 6, kRingMax = 28;
struct RingCell { int x, y; };

bool UploadHeadRings(int id, const BYTE* pixels) {
	__try {
		SurfSetTextureRGBA(id, pixels, kRingSide, kRingSide, 1);
	} __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
	int w, h;
	return SurfTryTextureSize(id, &w, &h) && w == kRingSide && h == kRingSide;
}

bool BakeHeadRings(int id, RingCell* cells) {
	std::unique_ptr<BYTE[]> rgba(new (std::nothrow) BYTE[kRingSide * kRingSide * 4]{});
	if (!rgba) return false;
	int x = 0, y = 0, row = 0;
	for (int r = kRingMax; r >= kRingMin; --r) {
		const int center = r + 3, side = 2 * center + 1;
		if (x + side > kRingSide) { y += row; x = row = 0; }
		if (y + side > kRingSide) return false;
		cells[r] = {x, y};
		for (int dy = -center; dy <= center; ++dy) {
			for (int dx = -center; dx <= center; ++dx) {
				const float d = std::fabs(std::sqrt(float(dx * dx + dy * dy)) - (r - .5f));
				const float coverage = (std::clamp)(1.5f - d, 0.f, 1.f);
				BYTE* p = rgba.get() + ((y + center + dy) * kRingSide + x + center + dx) * 4;
				p[0] = p[1] = p[2] = BYTE(coverage * 255);
				p[3] = BYTE((std::clamp)(2.5f - d, 0.f, 1.f) * 255);
			}
		}
		x += side;
		if (side > row) row = side;
	}
	return UploadHeadRings(id, rgba.get());
}

bool DrawHeadRing(int cx, int cy, int r, COLORREF tint) {
	static RingCell cells[kRingMax + 1]{};
	static int epoch = -1, id = -1;
	static void* surface = nullptr;
	static bool ready = false;
	if (SurfUiFontsHeld()) return false;
	const int current = SurfUiFontEpoch();
	if (surface != g_surf || epoch != current) {
		if (surface != g_surf) id = -1;
		surface = g_surf;
		epoch = current;
		if (id < 0) {
			auto factory = SurfFindRgbaTextureFactory();
			if (factory.create) id = factory.create(factory.surface, true);
		}
		ready = id >= 0 && BakeHeadRings(id, cells);
	}
	if (!ready) return false;
	const int pad = r + 3;
	const auto cell = cells[r];
	const float u = (cell.x - .5f) / (kRingSide - 1), v = (cell.y - .5f) / (kRingSide - 1);
	const float extent = float(2 * pad + 1) / (kRingSide - 1);
	SurfColor(GetRValue(tint), GetGValue(tint), GetBValue(tint), 255);
	return SurfDrawTexturedUv(cx - pad, cy - pad, cx + pad + 1, cy + pad + 1, id, u, v, u + extent, v + extent);
}

void EnsureControlOffsets(int ent) {
	if (g_controlOffReady || ent <= 0) return;
	ClientClass* cc = EntClientClass(ent);
	if (!cc || !cc->table) return;
	g_offMoveParent = FindOffset(cc->table, "moveparent");
	g_offControlVictim[0] = FindOffset(cc->table, "m_pounceVictim");
	g_offControlVictim[1] = FindOffset(cc->table, "m_jockeyVictim");
	g_offControlVictim[2] = FindOffset(cc->table, "m_carryVictim");
	g_offControlVictim[3] = FindOffset(cc->table, "m_pummelVictim");
	g_offControlVictim[4] = FindOffset(cc->table, "m_tongueVictim");
	g_controlOffReady = true;
}

void* HandleEntity(void* entity, int off) {
	int handle = -1;
	if (!entity || off < 0 || off > skmem::kEntFieldMaxOff || !EntRead(entity, off, &handle))
		return nullptr;
	void* resolved = EntFromHandleStrict(handle);
	return resolved && resolved != entity ? resolved : nullptr;
}

bool WorldOrigin(void* entity, float* out, int depth) {
	if (!entity || !out || depth > 2 || g_offOrigin < 0) return false;
	float local[3]{};
	if (!EntReadBlock(entity, g_offOrigin, local, sizeof(local)) || !Finite3(local)) return false;
	void* parent = HandleEntity(entity, g_offMoveParent);
	if (parent) {
		float parentWorld[3]{};
		if (!WorldOrigin(parent, parentWorld, depth + 1)) return false;
		// Pin attachment keeps the child near the parent origin, so the local offset is enough.
		out[0] = parentWorld[0] + local[0];
		out[1] = parentWorld[1] + local[1];
		out[2] = parentWorld[2] + local[2];
		return Finite3(out);
	}
	out[0] = local[0];
	out[1] = local[1];
	out[2] = local[2];
	return true;
}

bool HeadMarkEye(float* eye) {
	const int local = EngLocal();
	void* me = local > 0 ? EntGet(local) : nullptr;
	float origin[3]{}, view[3]{ 0.f, 0.f, 62.f };
	if (!me || !WorldOrigin(me, origin, 0)) return LocalEyePos(eye);
	if (g_offViewOffset >= 0 && g_offViewOffset <= skmem::kEntFieldMaxOff
		&& !EntReadBlock(me, g_offViewOffset, view, sizeof(view)))
		return false;
	for (int i = 0; i < 3; ++i) eye[i] = origin[i] + view[i];
	return Finite3(eye);
}

void* ControlVictim(void* si) {
	if (!si) return nullptr;
	for (int off : g_offControlVictim) {
		void* victim = HandleEntity(si, off);
		if (victim) return victim;
	}
	return nullptr;
}

bool TraceReachesHead(const float* eye, const float* head, void* skip0, void* skip1, void* target) {
	TraceResultPod tr{};
	const bool traced = skip1
		? EngTraceLineSkip2(eye, head, kMaskShot, skip0, skip1, &tr)
		: EngTraceLine(eye, head, kMaskShot, skip0, &tr);
	if (!traced) return false;
	if (tr.startsolid) return tr.ent == target;
	return tr.ent == target || tr.fraction >= 0.99f;
}

bool HeadVisible(void* target, void* victim, const float* head) {
	float eye[3]{};
	if (!target || !head || !HeadMarkEye(eye) || !Finite3(eye)) return false;
	const int local = EngLocal();
	void* skip = local > 0 ? EntGet(local) : nullptr;
	TraceResultPod tr{};
	if (!EngTraceLine(eye, head, kMaskShot, skip, &tr)) return false;
	if (tr.startsolid) {
		void* solid = tr.ent;
		if (solid != target && solid != victim) return false;
		return TraceReachesHead(eye, head, skip, solid, target);
	}
	if (tr.ent == target || tr.fraction >= 0.99f) return true;
	// The pinned survivor overlaps the attacker. A wall hit still hides the mark.
	if (victim && tr.ent == victim) return TraceReachesHead(eye, head, skip, victim, target);
	return false;
}

bool DrawHeadReticle(const float* bone, const float* bbmin, const float* bbmax, int sw, int sh) {
	float localCenter[3] = {
		(bbmin[0] + bbmax[0]) * 0.5f,
		(bbmin[1] + bbmax[1]) * 0.5f,
		(bbmin[2] + bbmax[2]) * 0.5f
	};
	float world[3]{};
	Transform(bone, localCenter, world);
	float cx = 0.f, cy = 0.f;
	if (!LocalPlayWorldToScreen(world, &cx, &cy, sw, sh)) return false;
	if (cx < -32.f || cy < -32.f || cx > sw + 32.f || cy > sh + 32.f) return false;

	float minX = cx, minY = cy, maxX = cx, maxY = cy;
	int projectedN = 0;
	for (int i = 0; i < 8; ++i) {
		const float local[3] = {
			(i & 1) ? bbmax[0] : bbmin[0],
			(i & 2) ? bbmax[1] : bbmin[1],
			(i & 4) ? bbmax[2] : bbmin[2]
		};
		float corner[3]{}, sx = 0.f, sy = 0.f;
		Transform(bone, local, corner);
		if (!LocalPlayWorldToScreen(corner, &sx, &sy, sw, sh)) continue;
		if (projectedN == 0) {
			minX = maxX = sx;
			minY = maxY = sy;
		} else {
			if (sx < minX) minX = sx;
			if (sy < minY) minY = sy;
			if (sx > maxX) maxX = sx;
			if (sy > maxY) maxY = sy;
		}
		++projectedN;
	}
	int radius = 8;
	if (projectedN > 0) {
		const float span = (maxX - minX) > (maxY - minY) ? (maxX - minX) : (maxY - minY);
		radius = (int)(span * 0.55f + 0.5f);
	}
	radius = (std::clamp)(radius, kRingMin, kRingMax);
	const int ix = (int)cx, iy = (int)cy;
	const COLORREF mark = SiHeadMarkColorRgb();
	if (!DrawHeadRing(ix, iy, radius, mark)) {
		for (int d = 1; d >= -1; --d) {
			const COLORREF color = d == 1 ? RGB(0, 0, 0) : mark;
			SurfDrawArc(ix, iy, radius + d, 0.f, 6.2831853f, 24,
				GetRValue(color), GetGValue(color), GetBValue(color), 255);
		}
	}
	SurfColor(0, 0, 0, 230);
	SurfFill(ix - 2, iy - 2, ix + 3, iy + 3);
	const auto highlight = [](int channel) { return 233 + (channel * 22 + 127) / 255; };
	SurfColor(highlight(GetRValue(mark)), highlight(GetGValue(mark)), highlight(GetBValue(mark)), 255);
	SurfFill(ix - 1, iy - 1, ix + 2, iy + 2);
	return true;
}

bool AliveByte(void* entity, int off) {
	if (off < 0 || off > skmem::kEntFieldMaxOff) return true;
	uint8_t life = 0;
	if (!EntRead(entity, off, &life)) return true;
	return life == 0;
}

int KindFromZombieClass(int zombie) {
	switch (zombie) {
	case 1: return kSiHeadMarkSmoker;
	case 2: return kSiHeadMarkBoomer;
	case 3: return kSiHeadMarkHunter;
	case 4: return kSiHeadMarkSpitter;
	case 5: return kSiHeadMarkJockey;
	case 6: return kSiHeadMarkCharger;
	case 8: return kSiHeadMarkTank;
	default: return -1;
	}
}

bool WitchStillValid(int ent) {
	return ent > 32 && ent < 2048 && IsWitchClass(EntNetClassName(ent));
}

void RememberWitch(int ent) {
	if (!WitchStillValid(ent)) return;
	int freeSlot = -1;
	for (int i = 0; i < 8; ++i) {
		if (g_witchMarkId[i] == ent) return;
		if (g_witchMarkId[i] <= 0 && freeSlot < 0) freeSlot = i;
	}
	if (freeSlot < 0) return;
	g_witchMarkId[freeSlot] = ent;
}

void RefreshWitches() {
	for (auto& hint : g_witchSpawnHint) {
		const int ent = hint.exchange(0, std::memory_order_relaxed);
		if (ent > 0) RememberWitch(ent);
	}
	for (int i = 0; i < 8; ++i) {
		if (g_witchMarkId[i] > 0 && !WitchStillValid(g_witchMarkId[i]))
			g_witchMarkId[i] = 0;
	}
	int hi = EntHighestIndex();
	if (hi > 2047) hi = 2047;
	if (hi < 33) return;
	int cur = g_witchScanCursor;
	if (cur < 33 || cur > hi) cur = 33;
	for (int n = 0; n < 64; ++n) {
		RememberWitch(cur);
		if (++cur > hi) cur = 33;
	}
	g_witchScanCursor = cur;
}

bool MarkEntity(int ent, int local, bool witch, int sw, int sh, float time) {
	if (ent <= 0 || ent == local || EntNetDormant(ent)) return false;
	void* entity = EntGet(ent);
	if (!EntReadable(entity)) return false;
	if (witch) {
		if (!SiHeadMarkKindEnabled(kSiHeadMarkWitch)) return false;
		if (!IsWitchClass(EntNetClassName(ent))) return false;
		if (!AliveByte(entity, g_offLifeStateCommon)) return false;
	} else {
		int zombie = 0;
		if (!EntRead(entity, g_offZombieClass, &zombie)) return false;
		const int kind = KindFromZombieClass(zombie);
		if (kind < 0 || !SiHeadMarkKindEnabled(kind)) return false;
		if (!AliveByte(entity, g_offLifeState)) return false;
		if (g_offIsGhost >= 0 && g_offIsGhost <= skmem::kEntFieldMaxOff) {
			uint8_t ghost = 0;
			if (EntRead(entity, g_offIsGhost, &ghost) && ghost) return false;
		}
	}

	const uint8_t* hdr = nullptr;
	int length = 0, bones = 0, sets = 0, setIndex = 0;
	if (!ReadStudio(entity, hdr, length, bones, sets, setIndex)) return false;
	int hitboxSet = 0;
	const int setOff = HitboxSetOffset(ent);
	if (setOff >= 0 && !EntRead(entity, setOff, &hitboxSet)) return false;
	if (hitboxSet < 0 || hitboxSet >= sets) hitboxSet = 0;

	uint8_t setBytes[12]{};
	const int setPos = setIndex + hitboxSet * kHitboxSetStride;
	if (!skmem::Copy(setBytes, hdr + setPos, sizeof(setBytes))) return false;
	int hitboxCount = 0, hitboxIndex = 0;
	std::memcpy(&hitboxCount, setBytes + 4, 4);
	std::memcpy(&hitboxIndex, setBytes + 8, 4);
	if (hitboxCount <= 0 || hitboxCount > 32 || hitboxIndex < 0) return false;
	const int hitboxBase = setPos + hitboxIndex;
	if (hitboxBase < 0 || hitboxBase + hitboxCount * kHitboxStride > length) return false;
	if (!SetupEntityBones(entity, time)) return false;
	const int boneLimit = g_boneCopied > 0 ? g_boneCopied : bones;

	if (!witch) EnsureControlOffsets(ent);
	void* victim = witch ? nullptr : ControlVictim(entity);
	float origin[3]{};
	bool haveOrigin = false;
	if (witch) {
		const int orgOff = g_offOriginCommon >= 0 ? g_offOriginCommon : g_offOrigin;
		haveOrigin = orgOff >= 0 && EntReadBlock(entity, orgOff, origin, sizeof(origin)) && Finite3(origin);
	} else {
		haveOrigin = WorldOrigin(entity, origin, 0);
	}

	int drawn = 0;
	for (int i = 0; i < hitboxCount && drawn < kMaxHeadshotMarks; ++i) {
		uint8_t box[68]{};
		if (!skmem::Copy(box, hdr + hitboxBase + i * kHitboxStride, sizeof(box))) continue;
		int bone = 0, group = 0;
		float bbmin[3]{}, bbmax[3]{};
		std::memcpy(&bone, box, 4);
		std::memcpy(&group, box + 4, 4);
		std::memcpy(bbmin, box + 8, 12);
		std::memcpy(bbmax, box + 20, 12);
		if (group != kHitgroupHead || bone < 0 || bone >= boneLimit || bone >= bones) continue;
		// Neck boxes share HITGROUP_HEAD, so a neck hit is also a headshot.
		if (!BoneNameIsHeadshot(hdr, length, bones, bone)) continue;
		if (!Finite3(bbmin) || !Finite3(bbmax)) continue;
		const float dx = bbmax[0] - bbmin[0];
		const float dy = bbmax[1] - bbmin[1];
		const float dz = bbmax[2] - bbmin[2];
		if (dx < 0.4f || dy < 0.4f || dz < 0.4f || dx > 48.f || dy > 48.f || dz > 48.f) continue;
		if (!Finite3(g_bones[bone] + 0) || !Finite3(g_bones[bone] + 4) || !Finite3(g_bones[bone] + 8))
			continue;
		if (haveOrigin) {
			const float ox = g_bones[bone][3] - origin[0];
			const float oy = g_bones[bone][7] - origin[1];
			const float oz = g_bones[bone][11] - origin[2];
			if (ox * ox + oy * oy + oz * oz > 256.f * 256.f) continue;
		}
		float localCenter[3] = {
			(bbmin[0] + bbmax[0]) * 0.5f,
			(bbmin[1] + bbmax[1]) * 0.5f,
			(bbmin[2] + bbmax[2]) * 0.5f
		};
		float point[3]{};
		Transform(g_bones[bone], localCenter, point);
		if (!Finite3(point) || !HeadVisible(entity, victim, point)) continue;
		if (DrawHeadReticle(g_bones[bone], bbmin, bbmax, sw, sh)) ++drawn;
	}
	if (drawn > 0) SurfFillFlush();
	return drawn > 0;
}
}

void SiHeadMarkNoteWitch(int ent) {
	if (ent <= 32 || ent >= 2048) return;
	const unsigned i = g_witchSpawnSeq.fetch_add(1, std::memory_order_relaxed) & 3u;
	g_witchSpawnHint[i].store(ent, std::memory_order_relaxed);
}

void SiHeadMarkPaint() {
	if (!SiHeadMarkWanted()) return;
	if (!g_engine || !EngInGame() || EngDrawingLoading()) return;
	if (!MenuEnsureSurf()) return;
	int sw = 0, sh = 0;
	if (!SurfGetScreenSize(&sw, &sh) || sw < 32 || sh < 32) return;
	const float time = EngClientCurTime();
	if (!(time == time) || time <= 0.f) return;
	const int local = EngLocal();
	if (local > 0) EnsureControlOffsets(local);
	for (int ent = 1; ent <= 32; ++ent)
		MarkEntity(ent, local, false, sw, sh, time);
	if (!SiHeadMarkKindEnabled(kSiHeadMarkWitch)) return;
	RefreshWitches();
	for (int i = 0; i < 8; ++i) {
		const int id = g_witchMarkId[i];
		if (id > 0) MarkEntity(id, local, true, sw, sh, time);
	}
}
