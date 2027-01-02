#include "bus/helpers/skeeto_network_channel.h"
#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_memread.h"

namespace sknet {
namespace {
// VEngineClient013::GetNetChannelInfo and the x86 INetChannelInfo contract.
// Slot 0 is the channel name, 2 returns time, and 11 is loss, never latency.
constexpr int kClientChannel = 74;
enum ChannelSlot {
    GetAddress = 1, IsLocal = 6, Latency = 9, AvgLatency = 10,
    AvgLoss = 11, AvgChoke = 12, AvgData = 13, AvgPackets = 14,
    GetRemoteFramerate = 25,
};
enum Flow { Out, In };
using MetricFn = float(__thiscall*)(void*, int);

float ReadMetric(void* method, void* object, Flow flow, float limit) {
    if (!method) return -1.f;
    const float v = reinterpret_cast<MetricFn>(method)(object, flow);
    return v >= 0.f && v <= limit ? v : -1.f;
}
}

ClientChannel ClientChannel::Current() {
    if (!g_engine || !IfaceAlive(g_engine) || !EngConnected()) return {nullptr, nullptr};
    return FromConnectedClient();
}

ClientChannel ClientChannel::FromConnectedClient() {
    using Fn = void*(__thiscall*)(void*);
    auto fn = reinterpret_cast<Fn>(VGet(g_engine, kClientChannel));
    if (!fn || !IsExec(reinterpret_cast<void*>(fn))) return {nullptr, nullptr};
    // Demo playback can have no channel. Never try adjacent engine or server slots.
    void* object = fn(g_engine);
    void** table = nullptr;
    if (!skmem::Copy(&table, object, sizeof(table)) || !skmem::Probe(table))
        return {nullptr, nullptr};
    return {object, table};
}

void* ClientChannel::Method(int slot) const {
    void* fn = nullptr;
    if (!object_ || !skmem::Copy(&fn, table_ + slot, sizeof(fn)) || !fn || !IsExec(fn)) return nullptr;
    return fn;
}

Address ClientChannel::ReadAddress() const {
    Address address{};
    using Fn = const char*(__thiscall*)(void*);
    auto fn = reinterpret_cast<Fn>(Method(GetAddress));
    // A channel can outlive the address buffer during demo teardown (including 0x1c).
    if (fn && !skmem::CopyCStr(address.text, sizeof(address.text), fn(object_))) address.text[0] = 0;
    return address;
}

bool ClientChannel::IsLoopback() const {
    using Fn = bool(__thiscall*)(void*);
    auto fn = reinterpret_cast<Fn>(Method(IsLocal));
    return fn && fn(object_);
}

Rates ClientChannel::ReadRates(int slot, float limit) const {
    // Both directions use the same function within this synchronous sample.
    void* method = Method(slot);
    return {ReadMetric(method, object_, Out, limit), ReadMetric(method, object_, In, limit)};
}

float ClientChannel::AverageLatency() const {
    return ReadMetric(Method(AvgLatency), object_, Out, 10.f);
}

float ClientChannel::CurrentLatency() const {
    return ReadMetric(Method(Latency), object_, Out, 10.f);
}

Rates ClientChannel::PacketsPerSecond() const {
    return ReadRates(AvgPackets, 100000.f);
}

bool ClientChannel::RemoteFrame(float& fps, float& variationMs) const {
    using Fn = void(__thiscall*)(void*, float*, float*);
    auto fn = reinterpret_cast<Fn>(Method(GetRemoteFramerate));
    if (!fn) return false;
    float frame = 0.f, stdev = 0.f;
    __try { fn(object_, &frame, &stdev); }
    __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
    if (!(frame > 0.f && frame <= 1.f)) return false;
    fps = 1.f / frame;
    variationMs = stdev >= 0.f && stdev <= 1.f ? stdev * 1000.f : 0.f;
    return true;
}

bool ClientChannel::ReadTraffic(Traffic& out) const {
    if (!object_) return false;
    Traffic sample{};
    sample.latencySeconds = AverageLatency();
    sample.packetsPerSecond = PacketsPerSecond();
    if (sample.latencySeconds < 0.f || sample.packetsPerSecond.outgoing < 0.f ||
        sample.packetsPerSecond.incoming < 0.f) return false;
    sample.loss = ReadMetric(Method(AvgLoss), object_, In, 1.f);
    sample.choke = ReadMetric(Method(AvgChoke), object_, In, 1.f);
    sample.bytesPerSecond = ReadRates(AvgData, 10e6f);
    sample.haveRemote = RemoteFrame(sample.serverFps, sample.variationMs);
    out = sample;
    return true;
}

float InterpolationMs(void* interpVar, void* ratioVar, void* rateVar) {
    int ni = 0, nr = 0, nu = 0;
    float interp = 0.f, ratio = 0.f, ur = 0.f;
    if (!CvarReadPair(interpVar, &ni, &interp)) interp = 0.f;
    if (!CvarReadPair(ratioVar, &nr, &ratio)) ratio = 0.f;
    if (!CvarReadPair(rateVar, &nu, &ur)) ur = 0.f;
    if (!(interp == interp) || interp < 0.f) interp = 0.f;
    if (!(ratio == ratio)) ratio = (nr > 0) ? (float)nr : 0.f;
    if (ratio <= 0.f && nr > 0) ratio = (float)nr;
    if (!(ur == ur) || ur < 1.f) ur = (nu >= 1) ? (float)nu : 20.f;
    float lerp = interp;
    if (ratio > 0.f && ur >= 1.f) {
        const float minLerp = ratio / ur;
        if (lerp < minLerp) lerp = minLerp;
    }
    if (lerp < 0.f) lerp = 0.f;
    if (lerp > 2.f) lerp = 2.f;
    return lerp * 1000.f;
}

} // namespace sknet
