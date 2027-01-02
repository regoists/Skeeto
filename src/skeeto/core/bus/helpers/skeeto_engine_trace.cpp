#include "bus/helpers/skeeto_engine_trace.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_trace_types.h"

#include <cstring>

struct TraceFilterSkip {
	virtual bool ShouldHitEntity(void* ent, int) {
		return ent != skip;
	}
	virtual int GetTraceType() const {
		return 0; // TRACE_EVERYTHING
	}
	void* skip;
};

struct TraceFilterSkip2 {
	virtual bool ShouldHitEntity(void* ent, int) {
		return ent && ent != skip0 && ent != skip1 && (!alsoSkip || !alsoSkip(ent));
	}
	virtual int GetTraceType() const {
		return 0;
	}
	void* skip0;
	void* skip1;
	bool (*alsoSkip)(void*);
};

// Brush-only traces used by spotlight and other world-geometry consumers.
struct TraceFilterWorldOnly {
	virtual bool ShouldHitEntity(void*, int) {
		return false;
	}
	virtual int GetTraceType() const {
		return 1; // TRACE_WORLD_ONLY
	}
};

bool EngTraceLine(const float* start, const float* end, unsigned mask, void* skip, TraceResultPod* out) {
	if (!g_trace || !start || !end || !out) return false;
	TraceRayPod ray{};
	ray.delta.x = end[0] - start[0];
	ray.delta.y = end[1] - start[1];
	ray.delta.z = end[2] - start[2];
	ray.delta.w = 0.f;
	ray.startOffset.x = ray.startOffset.y = ray.startOffset.z = ray.startOffset.w = 0.f;
	ray.extents.x = ray.extents.y = ray.extents.z = ray.extents.w = 0.f;
	ray.isSwept = (ray.delta.x || ray.delta.y || ray.delta.z);
	ray.isRay = true;
	ray.worldAxisTransform = nullptr;
	ray.start.x = start[0]; ray.start.y = start[1]; ray.start.z = start[2]; ray.start.w = 0.f;
	TraceFilterSkip filter{};
	filter.skip = skip;
	using TraceFn = void(__thiscall*)(void*, const TraceRayPod*, unsigned int, TraceFilterSkip*, void*);
	auto fn = (TraceFn)VGet(g_trace, 5);
	if (!fn || !IsExec((void*)fn)) return false;
	// Oversized out-buffer: undersized CGameTrace poisons the engine on listen hosts.
	alignas(16) unsigned char raw[512]{};
	fn(g_trace, &ray, mask, &filter, raw);
	memcpy(out, raw, sizeof(*out));
	return true;
}

bool EngTraceLineSkip2(const float* start, const float* end, unsigned mask,
	void* skip0, void* skip1, TraceResultPod* out, bool (*alsoSkip)(void*)) {
	if (!g_trace || !start || !end || !out) return false;
	TraceRayPod ray{};
	ray.delta.x = end[0] - start[0];
	ray.delta.y = end[1] - start[1];
	ray.delta.z = end[2] - start[2];
	ray.delta.w = 0.f;
	ray.startOffset.x = ray.startOffset.y = ray.startOffset.z = ray.startOffset.w = 0.f;
	ray.extents.x = ray.extents.y = ray.extents.z = ray.extents.w = 0.f;
	ray.isSwept = (ray.delta.x || ray.delta.y || ray.delta.z);
	ray.isRay = true;
	ray.worldAxisTransform = nullptr;
	ray.start.x = start[0]; ray.start.y = start[1]; ray.start.z = start[2]; ray.start.w = 0.f;
	TraceFilterSkip2 filter{};
	filter.skip0 = skip0;
	filter.skip1 = skip1;
	filter.alsoSkip = alsoSkip;
	using TraceFn = void(__thiscall*)(void*, const TraceRayPod*, unsigned int, TraceFilterSkip2*, void*);
	auto fn = (TraceFn)VGet(g_trace, 5);
	if (!fn || !IsExec((void*)fn)) return false;
	alignas(16) unsigned char raw[512]{};
	fn(g_trace, &ray, mask, &filter, raw);
	memcpy(out, raw, sizeof(*out));
	return true;
}

bool EngTraceLineWorld(const float* start, const float* end, unsigned mask, TraceResultPod* out) {
	if (!g_trace || !start || !end || !out) return false;
	TraceRayPod ray{};
	ray.delta.x = end[0] - start[0];
	ray.delta.y = end[1] - start[1];
	ray.delta.z = end[2] - start[2];
	ray.delta.w = 0.f;
	ray.startOffset.x = ray.startOffset.y = ray.startOffset.z = ray.startOffset.w = 0.f;
	ray.extents.x = ray.extents.y = ray.extents.z = ray.extents.w = 0.f;
	ray.isSwept = (ray.delta.x || ray.delta.y || ray.delta.z);
	ray.isRay = true;
	ray.worldAxisTransform = nullptr;
	ray.start.x = start[0]; ray.start.y = start[1]; ray.start.z = start[2]; ray.start.w = 0.f;
	TraceFilterWorldOnly filter{};
	using TraceFn = void(__thiscall*)(void*, const TraceRayPod*, unsigned int, TraceFilterWorldOnly*, void*);
	auto fn = (TraceFn)VGet(g_trace, 5);
	if (!fn || !IsExec((void*)fn)) return false;
	alignas(16) unsigned char raw[512]{};
	fn(g_trace, &ray, mask, &filter, raw);
	memcpy(out, raw, sizeof(*out));
	return true;
}

bool SkeetoNavTraceLine(const float* from, const float* to, unsigned mask, void* skip, void* out,
	unsigned outBytes) {
	if (!out || outBytes != sizeof(TraceResultPod)) return false;
	TraceResultPod result{};
	if (!EngTraceLine(from, to, mask, skip, &result)) return false;
	memcpy(out, &result, sizeof(result));
	return true;
}
