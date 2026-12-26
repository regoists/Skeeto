#pragma once
#include <Windows.h>
#include <atomic>

// Shared only with the throw-preview timer. Paint and console commands use
// the game thread; a new sample can start during the original Paint callback.
inline std::atomic<DWORD> g_renderProbeUntil{0};
inline LONGLONG g_renderProbeQpcFreq=0;

namespace render_probe {
enum Stage { Other, Original, NavPump, NavDraw, Cache, Hud, StageCount };
struct Window {
    LONGLONG elapsed=0, cost[StageCount]{};
    unsigned intervals=0, slow=0;
};
struct Session {
    unsigned generation=0, frames=0, slowFrames=0;
    LONGLONG maxTotal=0, maxOrig=0, maxSkeeto=0;
    LONGLONG previous=0;
    Window current{}, worst{};
    bool watch=false;

    void Start(DWORD now,LONGLONG frequency,bool longRun) {
        const auto next=generation+1;
        *this={};
        generation=next;
        watch=longRun;
        g_renderProbeQpcFreq=frequency;
        const DWORD until=now+(longRun ? 1800000u : 10000u);
        g_renderProbeUntil.store(until ? until : 1u,std::memory_order_relaxed);
    }

    // A UI-only Paint can follow a game Paint in the same frame. Count both
    // costs but close an interval only on the next game-panel callback.
    void Record(LONGLONG end,LONGLONG total,const LONGLONG* ticks,bool gamePanel,bool playing) {
        ++frames;
        if (total*40>=g_renderProbeQpcFreq) ++slowFrames;
        if (total>maxTotal) maxTotal=total;
        if (ticks[Original]>maxOrig) maxOrig=ticks[Original];
        if (total-ticks[Original]>maxSkeeto) maxSkeeto=total-ticks[Original];
        if (!playing || !previous || (end-previous)*4>g_renderProbeQpcFreq) {
            previous=playing && gamePanel ? end : 0;
            current={};
            return;
        }
        for (int i=0;i<StageCount;++i) current.cost[i]+=ticks[i];
        if (!gamePanel) return;
        const auto dt=end-previous;
        previous=end;
        ++current.intervals;
        if (dt*40>=g_renderProbeQpcFreq) ++current.slow;
        current.elapsed+=dt;
        // Whole seconds avoid selecting a single noisy Paint as a sustained dip.
        if (current.elapsed<g_renderProbeQpcFreq) return;
        if (!worst.intervals || current.elapsed*worst.intervals>worst.elapsed*current.intervals)
            worst=current;
        current={};
    }
};
inline Session sample;

struct Paint {
    unsigned generation=0;
    bool active=false, gamePanel=false, playing=false;
    Stage stage=Other;
    LONGLONG start, last, ticks[StageCount];

    Paint() {
        const DWORD until=g_renderProbeUntil.load(std::memory_order_relaxed);
        if (!until) return;
        if ((LONG)(GetTickCount()-until)>=0) {
            g_renderProbeUntil.store(0,std::memory_order_relaxed);
            return;
        }
        generation=sample.generation;
        for (auto& t:ticks) t=0;
        LARGE_INTEGER now{};
        active=QueryPerformanceCounter(&now)!=0;
        start=last=now.QuadPart;
    }

    void Enter(Stage next) {
        if (!active) return;
        LARGE_INTEGER now{};
        QueryPerformanceCounter(&now);
        ticks[stage]+=now.QuadPart-last;
        last=now.QuadPart;
        stage=next;
    }

    ~Paint() {
        if (!active || generation!=sample.generation || !g_renderProbeUntil.load(std::memory_order_relaxed)) return;
        Enter(Other);
        sample.Record(last,last-start,ticks,gamePanel,playing);
    }
};

inline double Ms(LONGLONG ticks) {
    return g_renderProbeQpcFreq ? ticks*1000.0/g_renderProbeQpcFreq : 0;
}
} // namespace render_probe
