#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"

int EngLocal() {
	if (!g_engine) return 0;
	using Fn = int(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return 0;
		s_fn = (Fn)VGet(g_engine, 12);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return 0;
		}
	}
	return s_fn(g_engine);
}
float EngLastTimeStamp() {
	if (!g_engine) return 0.f;
	using Fn = float(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return 0.f;
		s_fn = (Fn)VGet(g_engine, 15); // GetLastTimeStamp
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return 0.f;
		}
	}
	return s_fn(g_engine);
}

bool EngInGame() {
	if (!g_engine) return false;
	using Fn = bool(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return false;
		s_fn = (Fn)VGet(g_engine, 26);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return false;
		}
	}
	return s_fn(g_engine);
}
bool EngDrawingLoading() {
	if (!g_engine) return false;
	using Fn = bool(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return false;
		s_fn = (Fn)VGet(g_engine, 28); // IsDrawingLoadingImage
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return false;
		}
	}
	return s_fn(g_engine);
}
bool EngConnected() {
	if (!g_engine) return false;
	using Fn = bool(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engine)) return false;
		s_fn = (Fn)VGet(g_engine, 27);
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return false;
		}
	}
	return s_fn(g_engine);
}

bool EngGameUiVisible() {
	if (!g_engineVgui) return false;
	using Fn = bool(__thiscall*)(void*);
	static Fn s_fn = nullptr;
	if (!s_fn) {
		if (!IfaceAlive(g_engineVgui)) return false;
		s_fn = (Fn)VGet(g_engineVgui, 2); // IEngineVGui::IsGameUIVisible
		if (!s_fn || !IsExec((void*)s_fn)) {
			s_fn = nullptr;
			return false;
		}
	}
	return s_fn(g_engineVgui);
}

// Client gpGlobals->curtime — needed for temp-HP decay (m_healthBufferTime).
float EngClientCurTime() {
	static float* s_cur = nullptr;
	static bool s_tried = false;
	if (!s_tried) {
		s_tried = true;
		const uintptr_t hit = FindPat("client.dll", "A1 ?? ?? ?? ?? D9 40 0C 51 D9 1C 24 57");
		if (hit) {
			void** pp = *(void***)(hit + 1);
			if (pp && PtrCommitted(pp) && *pp && PtrCommitted((uint8_t*)*pp + 0x0C))
				s_cur = (float*)((uint8_t*)*pp + 0x0C);
		}
	}
	if (s_cur && PtrCommitted(s_cur)) {
		const float t = *s_cur;
		if (t == t && t > 0.f && t < 1.0e8f)
			return t;
	}
	return EngLastTimeStamp();
}
