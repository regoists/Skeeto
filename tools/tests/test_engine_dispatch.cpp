#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/helpers/skeeto_event_fields.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "shared/skeeto_runtime.h"
#include <cassert>
#include <cstdio>
#include <cstring>

namespace {
int engine, slotQueries, commands, directCommands, aliases;
bool alive = true, executable = true;
void __fastcall Queued(void* self, void*, const char* command) {
    assert(self == &engine && !strcmp(command, "regular"));
    ++commands;
}
void __fastcall Direct(void* self, void*, const char* command) {
    assert(self == &engine && !strcmp(command, "direct"));
    ++directCommands;
}
const char* __fastcall Binding(void* self, void*, const char* name) {
    assert(self == &engine && !strcmp(name, "+jump"));
    ++aliases;
    return "SPACE";
}

struct Event { void** methods; int sequence; };
const char* __fastcall Name(Event* event, void*) {
    assert(event->sequence == 9);
    return "sample_event";
}
template<typename T>
T __fastcall Field(Event* event, void*, const char* key, T fallback) {
    assert(event->sequence == 9 && !strcmp(key, "absent"));
    return fallback;
}
}

void* g_engine = &engine;
std::atomic_bool g_run{true};
void Log(const char*, ...) {}
bool IfaceAlive(void* self) { return self == g_engine && alive; }
bool IsExec(void* ptr) { return ptr && executable; }
void* VGet(void* self, int index) {
    ++slotQueries;
    assert(self == &engine);
    if (index == 7) return reinterpret_cast<void*>(&Queued);
    if (index == 107) return reinterpret_cast<void*>(&Direct);
    if (index == 22) return reinterpret_cast<void*>(&Binding);
    assert(false && "an unavailable command must not try another interface method");
    return nullptr;
}

int main() {
    g_run = false;
    EngClientCmd("regular");
    EngClientCmdUnrestricted("direct");
    assert(!EngLookupBinding("+jump") && !slotQueries);
    g_run = true;
    alive = false;
    EngClientCmdUnrestricted("direct");
    alive = true;
    EngClientCmd(nullptr);
    EngClientCmdUnrestricted("");
    assert(!slotQueries && !commands && !directCommands);

    // Reject non-executable methods. A later valid call must still use the same slot.
    executable = false;
    EngClientCmd("regular");
    EngClientCmdUnrestricted("direct");
    assert(!EngLookupBinding("+jump"));
    assert(slotQueries == 3 && !commands && !directCommands && !aliases);
    executable = true;
    EngClientCmd("regular");
    EngClientCmdUnrestricted("direct");
    assert(!strcmp(EngLookupBinding("+jump"), "SPACE"));
    assert(slotQueries == 6 && commands == 1 && directCommands == 1 && aliases == 1);

    struct Input { int count; int argZero; char buffers[1024]; const char* args[64]; };
    Input input{};
    assert(!CmdArgC(nullptr) && !CmdArg(nullptr, 0)[0]);
    input.count = -1;
    assert(!CmdArgC(&input.count));
    input.count = 65;
    assert(!CmdArgC(&input.count) && !CmdArg(&input.count, 0)[0]);
    input.count = 64;
    input.args[63] = "last";
    assert(!CmdArg(&input.count, -1)[0] && !CmdArg(&input.count, 64)[0]);
    assert(!CmdArg(&input.count, 0)[0] && !strcmp(CmdArg(&input.count, 63), "last"));

    void* methods[10]{};
    methods[1] = reinterpret_cast<void*>(&Name);
    methods[5] = reinterpret_cast<void*>(&Field<bool>);
    methods[6] = reinterpret_cast<void*>(&Field<int>);
    methods[8] = reinterpret_cast<void*>(&Field<float>);
    methods[9] = reinterpret_cast<void*>(&Field<const char*>);
    Event event{methods, 9};
    assert(!strcmp(EvName(&event), "sample_event"));
    assert(EvBool(&event, "absent", true) && !EvBool(&event, "absent"));
    assert(EvInt(&event, "absent", 77) == 77 && EvInt(&event, "absent") == 0);
    assert(EvFloat(&event, "absent", 1.25f) == 1.25f && EvFloat(&event, "absent") == 0.f);
    assert(!strcmp(EvStr(&event, "absent", "text"), "text") && !EvStr(&event, "absent")[0]);
    puts("PASS engine command rejection, bounded command arguments and typed events");
}
