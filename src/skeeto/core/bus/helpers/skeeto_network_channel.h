#pragma once

namespace sknet {

float InterpolationMs(void* interpVar, void* ratioVar, void* rateVar);

struct Address {
    char text[96]{};
};

struct Rates {
    float outgoing;
    float incoming;
};

struct Traffic {
    float latencySeconds;
    Rates packetsPerSecond;
    Rates bytesPerSecond;
    float loss, choke;
    float serverFps, variationMs;
    bool haveRemote;
};

// Borrow only during one synchronous game-thread sample. No channel, interface
// pointer or address returned by the engine survives a callback.
class ClientChannel {
public:
    static ClientChannel Current();
    static ClientChannel FromConnectedClient(); // caller already checked the engine and connection
    explicit operator bool() const { return object_ != nullptr; }

    Address ReadAddress() const;
    bool IsLoopback() const;
    // A negative value means unavailable. Bounds specific to a consumer stay there.
    float AverageLatency() const;
    float CurrentLatency() const;
    Rates PacketsPerSecond() const;
    bool ReadTraffic(Traffic& out) const;

private:
    ClientChannel(void* object, void** table) : object_(object), table_(table) {}
    void* Method(int slot) const;
    Rates ReadRates(int slot, float limit) const;
    bool RemoteFrame(float& fps, float& variationMs) const;

    void* object_;
    void** table_;
};

} // namespace sknet
