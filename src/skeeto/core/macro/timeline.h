#pragma once
#include "macro/model.h"

namespace skmacro {
using Time = std::uint64_t;
struct Timing {
    int begin, end;
};
struct Cycle {
    Timing notes[MaxSteps]{};
    int length = 0;
    void Plan(const Macro& m, unsigned& seed);
};

struct Output {
    const char* (*binding)(int key);
    void (*send)(const char* command);
};
using DownFn = bool (*)(int key);
int Match(const Library& lib, const Player& player, int key, DownFn down);
bool ShotgunReady(const Player& player);

// Snapshot the inventory once. Later frames check only these exact handles.
struct Gear {
    int original = 0, target = 0, back = 0;
    int targetIndex = -1, backIndex = -1;
    const char* backSlot = nullptr;
};
struct WeaponFrame {
    int current = 0;
    bool ready = false, swinging = false, canReturn = false;
    float nextPrimary = 0;
    unsigned medicine = 0;
};
bool SelectGear(Quick kind, Gear& gear);
bool ReadWeaponFrame(Quick kind, const Gear& gear, WeaponFrame& frame);

class Timeline {
public:
    explicit Timeline(Output output) : io(output) {}
    void Seed(unsigned n) { seed = n ? n : 1; }
    // source > 0 for editor chords, < 0 for +skeeto_macro, 0 for one-shot commands.
    void Start(const Macro& m, int source, Time now, int weaponHandle = 0);
    void Release(int id, int source);
    void Pump(Time now, DownFn down, const Player& player);
    void Stop();
    bool Active() const;
    bool IdleHandoff(Time now) const;
    enum class Error { None, NoBinding, BadCommand, Full };
    Error error = Error::None;
private:
    struct Action {
        Quick kind = Quick::None;
        Gear gear;
        Time start = 0;
        bool equipped = false, pressed = false, sawSwing = false;
        float beforeAttack = 0;
        unsigned medicine = 0;
    };
    struct Run {
        const Macro* def = nullptr; // Library changes always stop all runs first.
        Cycle cycle;
        Time origin = 0, idleUntil = 0;
        Action action;
        int source = 0, repetitions = 0;
        int weaponHandle = 0;
        unsigned char leases[MaxSteps]{};
        unsigned char events[2 * MaxSteps]{};
        int cursor = 0;
        int Offset(int event) const {
            return event & 1 ? cycle.notes[event / 2].end : cycle.notes[event / 2].begin;
        }
    };
    struct Button {
        char command[CommandSize]{};
        int refs = 0;
    };
    Output io;
    Run running[8]{};
    Button held[32]{};
    unsigned seed = 1;
    void Prepare(Run& r, Time now);
    bool Advance(Run& r, const Player& player, Time now);
    bool Press(Run& r, int index, Time now);
    void Up(unsigned char& handle);
    void Cancel(Run& r);
};

// Only records game key events. Finish closes any keys still held by the user.
struct Take {
    Step steps[MaxSteps]{};
    int count = 0;
    Time origin = 0;
    int pending[KeyLimit]{};
    void Begin(Time now);
    void Down(int key, Time now);
    void Up(int key, Time now);
    void Finish(Time now);
};
}
