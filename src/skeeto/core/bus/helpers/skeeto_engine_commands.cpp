#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"

namespace {
using ClientCmdFn = void(__thiscall*)(void*, const char*);

void DispatchCommand(int slot, const char* cmd) {
	if (!g_run.load(std::memory_order_relaxed) || !cmd || !cmd[0]) return;
	if (!g_engine || !IfaceAlive(g_engine)) return;
	auto fn = reinterpret_cast<ClientCmdFn>(VGet(g_engine, slot));
	if (fn && IsExec(reinterpret_cast<void*>(fn))) fn(g_engine, cmd);
}
}

void EngClientCmd(const char* cmd) {
	DispatchCommand(7, cmd);
}

void EngClientCmdUnrestricted(const char* cmd) {
	// VEngineClient013. Adjacent entries do not take a command string.
	DispatchCommand(107, cmd);
}

const char* EngLookupBinding(const char* binding) {
	if (!g_run.load(std::memory_order_relaxed)) return nullptr;
	if (!g_engine || !IfaceAlive(g_engine) || !binding || !binding[0]) return nullptr;
	using Fn = const char*(__thiscall*)(void*, const char*);
	auto fn = (Fn)VGet(g_engine, 22); // IVEngineClient::Key_LookupBinding
	return (fn && IsExec((void*)fn)) ? fn(g_engine, binding) : nullptr;
}

int CmdArgC(const int* cmd) {
	if (!cmd) return 0;
	int n = cmd[0];
	if (n < 0 || n > 64) return 0;
	return n;
}

const char* CmdArg(const int* cmd, int i) {
	if (i < 0 || i >= CmdArgC(cmd)) return "";
	const char** argv = (const char**)((const char*)cmd + 8 + 512 + 512);
	return argv[i] ? argv[i] : "";
}

// Console print for ConCommand callbacks. Do not ClientCmd("echo ..."): echo lacks
// FCVAR_CLIENTCMD_CAN_EXECUTE, so every skt_* reply becomes
// "FCVAR_CLIENTCMD_CAN_EXECUTE prevented running command: echo".
void ConEcho(const char* s) {
	if (!s || !s[0]) return;
	using MsgFn = void(__cdecl*)(const char*, ...);
	static MsgFn s_msg = nullptr;
	static bool s_tried = false;
	if (!s_tried) {
		s_tried = true;
		HMODULE tier0 = GetModuleHandleA("tier0.dll");
		if (tier0) {
			s_msg = (MsgFn)GetProcAddress(tier0, "Msg");
			if (!s_msg)
				s_msg = (MsgFn)GetProcAddress(tier0, "?ConMsg@@YAXPBDZZ");
		}
	}
	if (s_msg && IsExec((void*)s_msg)) {
		s_msg("%s\n", s);
		return;
	}
	Log("con: %s", s);
}
