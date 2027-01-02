#include "macro/skeeto_macro.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "macro/session.h"
#include "bus/commands/skeeto_skcmd_register.h"
#include <charconv>

namespace skmacro {
namespace {
int Number(const char* s, int high) {
    if (!s || !*s) return 0;
    int n = 0;
    const char* end = s + strlen(s);
    auto result = std::from_chars(s, end, n);
    return result.ec == std::errc{} && result.ptr == end && n > 0 && n <= high ? n : 0;
}
void Run(int* cmd) {
    const char* arg = CmdArg(cmd, 1);
    if (!*arg || !_stricmp(arg, "status")) { Status(); return; }
    if (!_stricmp(arg, "on") || !_stricmp(arg, "off")) {
        if (!SetEnabled(!_stricmp(arg, "on"))) ConEcho("Skeeto macro: check listen host status, editor and macros/current.json.");
        return;
    }
    const int id = Number(arg, MaxId);
    if (id) SessionCommand(id, 0, false);
    else ConEcho("Usage: skeeto_macro status|on|off|<id>");
}
void Bound(int* cmd) {
    const int id = Number(CmdArg(cmd, 1), MaxId);
    if (!id) return;
    // Source appends the physical ButtonCode to both edges of a '+' binding.
    const int button = Number(CmdArg(cmd, 2), 4096);
    SessionCommand(id, -1 - button, CmdArg(cmd, 0)[0] == '-');
}
void Edit(int*) { OpenEditor(); }
void Halt(int*) { Stop(); }
}

void RegisterCommands() {
    RegisterEngineCommand("skeeto_macro", (void*)&Run, "List, enable, disable or play once: status|on|off|<id>");
    RegisterEngineCommand("+skeeto_macro", (void*)&Bound, "Start a configured macro. Example: bind MOUSE4 \"+skeeto_macro 1\"");
    RegisterEngineCommand("-skeeto_macro", (void*)&Bound, "Release a hold-mode macro: -skeeto_macro <id>");
    RegisterEngineCommand("skeeto_macro_editor", (void*)&Edit, "Open the in-game macro library, recorder and timeline");
    RegisterEngineCommand("skeeto_macro_stop", (void*)&Halt, "Stop all Skeeto macros and release their actions");
}
}
