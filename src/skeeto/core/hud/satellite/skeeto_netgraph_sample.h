#pragma once

#include "bus/helpers/skeeto_cvar.h"
#include "bus/helpers/skeeto_network_channel.h"

// One Paint-owned network reading, in the units displayed by both HUD layouts.
// Keep the FPS smoother independent of channel availability and sampling rate.
struct NetGraphSample {
    static constexpr unsigned intervalMs = 250;
    unsigned at = 0;
    bool available = false, haveRemote = false;
    float pingMs = 0.f, lerpMs = 0.f;
    float outPps = 0.f, inPps = 0.f;
    float outKBps = 0.f, inKBps = 0.f;
    float lossPct = 0.f, chokePct = 0.f;
    float serverFps = 0.f, variationMs = 0.f;

    void Poll(unsigned now) {
        if (at && now - at < intervalMs) return;
        at = now;
        sknet::Traffic sample;
        available = sknet::ClientChannel::Current().ReadTraffic(sample);
        haveRemote = available && sample.haveRemote;
        if (!available) return;

        pingMs = sample.latencySeconds * 1000.f;
        lerpMs = sknet::InterpolationMs(CvarFind("cl_interp"), CvarFind("cl_interp_ratio"), CvarFind("cl_updaterate"));
        outPps = sample.packetsPerSecond.outgoing;
        inPps = sample.packetsPerSecond.incoming;
        const auto kbps = [](float bytes) { return bytes >= 0.f ? bytes / 1024.f : 0.f; };
        outKBps = kbps(sample.bytesPerSecond.outgoing);
        inKBps = kbps(sample.bytesPerSecond.incoming);
        lossPct = sample.loss >= 0.f ? sample.loss * 100.f : 0.f;
        chokePct = sample.choke >= 0.f ? sample.choke * 100.f : 0.f;
        serverFps = sample.serverFps;
        variationMs = sample.variationMs;
    }

    bool RecentTiming(unsigned now, float& lerp, float& ping) const {
        if (!available || !at || now - at > intervalMs) return false;
        lerp = lerpMs;
        ping = pingMs;
        return true;
    }
};
