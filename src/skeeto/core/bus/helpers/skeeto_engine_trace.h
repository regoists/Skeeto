#pragma once

extern void* g_trace;

// Trace line; POD ABI in skeeto_trace_types.h.
struct TraceResultPod;
bool EngTraceLine(const float* start, const float* end, unsigned mask, void* skip, TraceResultPod* out);
bool EngTraceLineWorld(const float* start, const float* end, unsigned mask, TraceResultPod* out);
bool EngTraceLineSkip2(const float* start, const float* end, unsigned mask,
	void* skip0, void* skip1, TraceResultPod* out, bool (*alsoSkip)(void*) = nullptr);

// Navigation supplies its own trace result layout and byte capacity.
bool SkeetoNavTraceLine(const float* from, const float* to, unsigned mask, void* skip, void* out,
	unsigned outBytes);
