#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "hud/satellite/skeeto_netgraph_sample.h"
#include <Windows.h>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

namespace {
void* table[26];
struct Channel { void** methods; } channel{table};
int engine;
int lookups, samples, slotCalls[26], reads;
bool connected = true, alive = true, allow = true, loopback;
void* result = nullptr;
const char* address = "loopback";
float values[15][2];
float frame = .01f, deviation = .00025f;
float interp = .01f, ratio = 1.f, rate = 30.f;

void* __fastcall Lookup(void* object, void*) {
    assert(object == &engine);
    ++samples;
    return result;
}

const char* __fastcall Address(void* object, void*) {
    assert(object == &channel);
    ++slotCalls[1];
    return address;
}

bool __fastcall Local(void* object, void*) {
    assert(object == &channel);
    ++slotCalls[6];
    return loopback;
}

template<int Slot>
float __fastcall Metric(void* object, void*, int flow) {
    assert(object == &channel);
    if (Slot == 9 || Slot == 10) assert(flow == 0);
    if (Slot == 11 || Slot == 12) assert(flow == 1);
    assert(flow == 0 || flow == 1);
    ++slotCalls[Slot];
    return values[Slot][flow];
}

void __fastcall Remote(void* object, void*, float* interval, float* stdev) {
    assert(object == &channel);
    ++slotCalls[25];
    *interval = frame;
    *stdev = deviation;
}

void __fastcall Unexpected(void*, void*) { assert(false && "unexpected ABI fallback"); }
}

void* g_engine = &engine;
bool IfaceAlive(void* instance) { return instance == &engine && alive; }
bool EngConnected() { return connected; }
bool IsExec(void* fn) { return allow && fn && fn != reinterpret_cast<void*>(0x1c); }
void* VGet(void* object, int slot) {
    assert(object == &engine && slot == 74);
    ++lookups;
    return reinterpret_cast<void*>(&Lookup);
}

void* CvarFind(const char* name) {
    if (!strcmp(name, "cl_interp")) return &interp;
    if (!strcmp(name, "cl_interp_ratio")) return &ratio;
    assert(!strcmp(name, "cl_updaterate"));
    return &rate;
}

bool CvarReadPair(void* var, int* i, float* f) {
    ++reads;
    if (!var) return false;
    *f = *static_cast<float*>(var);
    *i = int(*f);
    return true;
}

#include "listen_policy.inl"

int main() {
    using sknet::ClientChannel;
    for (void*& method : table) method = reinterpret_cast<void*>(&Unexpected);
    table[1] = reinterpret_cast<void*>(&Address);
    table[6] = reinterpret_cast<void*>(&Local);
    table[9] = reinterpret_cast<void*>(&Metric<9>);
    table[10] = reinterpret_cast<void*>(&Metric<10>);
    table[11] = reinterpret_cast<void*>(&Metric<11>);
    table[12] = reinterpret_cast<void*>(&Metric<12>);
    table[13] = reinterpret_cast<void*>(&Metric<13>);
    table[14] = reinterpret_cast<void*>(&Metric<14>);
    table[25] = reinterpret_cast<void*>(&Remote);

    // A demo can be connected without a real channel.
    assert(!ClientChannel::Current() && samples == 1 && lookups == 1);
    result = reinterpret_cast<void*>(0x1c);
    assert(!ClientChannel::Current() && samples == 2 && lookups == 2);
    result = &channel;
    assert(ClientChannel::Current() && samples == 3 && lookups == 3);
    connected = false;
    assert(!ClientChannel::Current());
    connected = true;
    alive = false;
    assert(!ClientChannel::Current());
    alive = true;
    g_engine = nullptr;
    assert(!ClientChannel::Current() && samples == 3 && lookups == 3);
    g_engine = &engine;
    allow = false;
    assert(!ClientChannel::Current() && samples == 3 && lookups == 4);
    allow = true;

    const auto peer = ClientChannel::Current();
    char owned[] = "127.0.0.1:27015";
    address = owned;
    auto copy = peer.ReadAddress();
    owned[0] = '8';
    assert(!strcmp(copy.text, "127.0.0.1:27015") && ListenAddrIsLoopback(copy.text));
    assert(ListenAddrRecognized(copy.text) && !ListenAddrLooksRemote(copy.text));
    assert(!ListenAddrRecognized("client") && ListenAddrLooksRemote("203.0.113.7:27015"));
    address = reinterpret_cast<const char*>(0x1c);
    assert(!peer.ReadAddress().text[0]);
    address = "";
    assert(!peer.ReadAddress().text[0]);
    char incomplete[96];
    memset(incomplete, 'x', sizeof(incomplete));
    address = incomplete;
    assert(!peer.ReadAddress().text[0] && slotCalls[1] == 4);
    loopback = true;
    assert(peer.IsLoopback() && slotCalls[6] == 1);

    // A channel table or string can end at a page boundary.
    auto* page = static_cast<char*>(VirtualAlloc(nullptr, 8192, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    DWORD old;
    assert(page && VirtualProtect(page + 4096, 4096, PAGE_NOACCESS, &old));
    address = page + 4094;
    memset(page + 4094, '1', 2);
    assert(!peer.ReadAddress().text[0]);
    result = page + 4094;
    assert(!ClientChannel::Current());
    result = &channel;
    channel.methods = reinterpret_cast<void**>(page + 4096 - sizeof(void*));
    assert(ClientChannel::Current().AverageLatency() < 0.f);
    channel.methods = table;
    assert(VirtualFree(page, 0, MEM_RELEASE));

    const float invalid = std::numeric_limits<float>::quiet_NaN();
    values[10][0] = invalid;
    values[9][0] = .05f;
    assert(ListenChanLatency(peer) == .05f);
    values[9][0] = 2.f;
    assert(ListenChanLatency(peer) < 0.f && !slotCalls[11]);
    values[10][0] = .032f;
    assert(ListenChanLatency(peer) == .032f && slotCalls[9] == 2);
    values[11][1] = .125f;
    values[12][1] = .25f;
    values[13][0] = 512.f;
    values[13][1] = 2048.f;
    values[14][0] = 20.f;
    values[14][1] = 30.f;

    NetGraphSample hud{};
    const unsigned start = 0xffffff80u;
    const int before = samples;
    hud.Poll(start);
    assert(hud.available && hud.haveRemote && hud.serverFps == 100.f && hud.variationMs == .25f);
    assert(hud.pingMs == 32.f && fabsf(hud.lerpMs - 1000.f / 30.f) < .001f);
    assert(hud.outPps == 20.f && hud.inPps == 30.f && hud.outKBps == .5f && hud.inKBps == 2.f);
    assert(hud.lossPct == 12.5f && hud.chokePct == 25.f);
    assert(slotCalls[11] == 1 && slotCalls[12] == 1 && slotCalls[13] == 2 && slotCalls[14] == 2);
    float lerp = 0.f, ping = 0.f;
    hud.Poll(start + 249);
    assert(hud.RecentTiming(start + 250, lerp, ping) && lerp == hud.lerpMs && ping == 32.f);
    assert(!hud.RecentTiming(start + 251, lerp, ping) && samples == before + 1 && reads == 3);
    result = nullptr;
    hud.Poll(start + 250);
    assert(!hud.available && !hud.haveRemote && !hud.RecentTiming(start + 250, lerp, ping));
    assert(samples == before + 2 && reads == 3 && slotCalls[25] == 1);

    result = &channel;
    values[14][0] = 100001.f;
    hud.Poll(start + 500);
    assert(!hud.available && !hud.haveRemote && reads == 3 && slotCalls[25] == 1);
    values[14][0] = 100000.f;
    values[10][0] = 10.f;
    values[11][1] = invalid;
    values[12][1] = 1.1f;
    values[13][0] = -1.f;
    values[13][1] = 10e6f + 1.f;
    frame = 0.f;
    hud.Poll(start + 750);
    assert(hud.available && !hud.haveRemote && hud.pingMs == 10000.f);
    assert(!hud.lossPct && !hud.chokePct && !hud.outKBps && !hud.inKBps);
    frame = .02f;
    deviation = invalid;
    hud.Poll(start + 1000);
    assert(hud.haveRemote && hud.variationMs == 0.f && hud.serverFps == 50.f);
    table[10] = reinterpret_cast<void*>(0x1c);
    sknet::Traffic sample{};
    sample.packetsPerSecond.incoming = 123.f;
    assert(!peer.ReadTraffic(sample) && sample.packetsPerSecond.incoming == 123.f);
    assert(sknet::InterpolationMs(nullptr, nullptr, nullptr) == 0.f);
    puts("PASS x86 channel ABI, address lifetime, timing, traffic, missing samples and reconnect");
}
