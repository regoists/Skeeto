#include "macro/timeline.h"
#include <cstdio>

namespace skmacro {
static int Vary(int base, int range, unsigned& seed) {
    if (!range) return base;
    seed ^= seed << 13;
    seed ^= seed >> 17;
    seed ^= seed << 5;
    return std::max(0, base + (int)(seed % (2 * range + 1)) - range);
}

void Cycle::Plan(const Macro& m, unsigned& seed) {
    length = 0;
    for (int i = 0; i < m.count; ++i) {
        const Step& s = m.steps[i];
        Timing& t = notes[i];
        t.begin = Vary(s.at, s.jitter, seed);
        t.end = t.begin + std::max(1, Vary(s.duration, s.durationJitter, seed));
        length = std::max(length, t.end);
    }
    if (m.mode != Mode::Once) length += Vary(m.gap, m.gapJitter, seed);
}

int Match(const Library& lib, const Player& player, int key, DownFn down) {
    int best = -1, score = -1;
    for (int i = 0; i < (int)lib.list.size(); ++i) {
        const Macro& m = lib.list[i];
        if (!m.enabled || m.chord.Main() != key || !player.Matches(m) || !m.chord.Held(down, false)) continue;
        // Prefer the longer chord, then the more specific condition; library order breaks ties.
        const int rank = m.chord.size * 10 + (m.team != Team::Any) + (m.actor != 0)
            + (m.state != State::Any) + (m.server != Server::Any)
            + (m.weapon != Weapon::Any) + (m.weapon >= Weapon::Melee) + SmartWeapon(m.weapon);
        if (rank > score) { score = rank; best = i; }
    }
    return best;
}

void Timeline::Prepare(Run& r, Time now) {
    r.origin = now;
    r.cursor = 0;
    r.action = {};
    r.cycle.Plan(*r.def, seed);
    const int n = r.def->count * 2;
    for (int i = 0; i < n; ++i) r.events[i] = (unsigned char)i;
    std::sort(r.events, r.events + n, [&r](int a, int b) {
        if (r.Offset(a) != r.Offset(b)) return r.Offset(a) < r.Offset(b);
        if ((a ^ b) & 1) return (a & 1) != 0; // release before a new press at the very same instant
        return a < b;
    });
}

void Timeline::Start(const Macro& m, int source, Time now, int weaponHandle) {
    Run* free = nullptr;
    for (Run& r : running) {
        if (r.def == &m) {
            if (r.action.kind != Quick::None && m.mode == Mode::Once) return;
            if (HeldMode(m.mode) && source) return;
            Cancel(r);
            if (m.mode == Mode::Toggle && source) return;
        }
        if (!free && !r.def) free = &r;
    }
    if (!free) { error = Error::Full; return; }
    free->def = &m;
    free->source = source;
    free->weaponHandle = weaponHandle;
    free->idleUntil = 0;
    free->repetitions = !source ? 1 : m.Repeat() ? -1 : m.mode == Mode::Count ? m.times : 1;
    Prepare(*free, now);
    // Both key edges may already be in the Paint queue. Source preserves the
    // attack impulse even if the player releases before the first Pump.
    if (m.weapon == Weapon::PistolRapid && m.count == 1 && !free->cycle.notes[0].begin
        && !_stricmp(m.steps[0].command, "+attack")) {
        if (Press(*free, 0, now)) ++free->cursor;
        else Cancel(*free);
    }
}

void Timeline::Release(int id, int source) {
    for (Run& r : running)
        if (r.def && HeldMode(r.def->mode) && r.source == source && (!id || id == r.def->id)) Cancel(r);
}

bool Timeline::Press(Run& r, int index, Time now) {
    const Step& step = r.def->steps[index];
    const char* cmd = step.key ? io.binding(step.key) : step.command;
    if (step.key && (!cmd || !*cmd)) { error = Error::NoBinding; return false; }
    if (step.key && !ValidCommand(cmd, true)) { error = Error::BadCommand; return false; }
    if (cmd[0] != '+') {
        if (!_stricmp(cmd, "go_away_from_keyboard")) r.idleUntil = now + 1500;
        io.send(cmd);
        return true;
    }
    // The engine tracks two independent sources for a kbutton. Our synthetic key
    // must be nonzero and distinct from both a real ButtonCode and manual (-1).
    int vacant = -1;
    for (int i = 0; i < (int)_countof(held); ++i) {
        Button& b = held[i];
        if (!b.refs) { if (vacant < 0) vacant = i; continue; }
        if (!_stricmp(cmd, b.command)) {
            ++b.refs;
            r.leases[index] = (unsigned char)(i + 1);
            return true;
        }
    }
    if (vacant < 0) { error = Error::Full; return false; }
    Button& b = held[vacant];
    strcpy_s(b.command, cmd);
    b.refs = 1;
    r.leases[index] = (unsigned char)(vacant + 1);
    char line[CommandSize + 8];
    sprintf_s(line, "%s -2", b.command);
    io.send(line);
    return true;
}

void Timeline::Up(unsigned char& handle) {
    if (!handle) return;
    Button& b = held[handle - 1];
    handle = 0;
    if (--b.refs) return;
    char line[CommandSize + 8];
    sprintf_s(line, "-%s -2", b.command + 1);
    io.send(line);
}

void Timeline::Cancel(Run& r) {
    for (int i = 0; i < r.def->count; ++i) Up(r.leases[i]);
    r.def = nullptr;
}

// A smart step pauses subsequent presses, never the game thread. The timeout
// only abandons a rejected switch/use. Normal progress has no wall-clock gate.
bool Timeline::Advance(Run& r, const Player& player, Time now) {
    Action& a = r.action;
    auto abort = [&]() { Cancel(r); return false; };
    if (player.team != Team::Survivor || player.state != State::Standing) return abort();
    if (a.kind == Quick::None) {
        for (const Run& other : running)
            if (other.def && other.action.kind != Quick::None) return abort();
        a.kind = QuickStep(r.def->steps[r.events[r.cursor] / 2]);
        a.start = now;
        if (!SelectGear(a.kind, a.gear)) return abort();
        if (a.gear.original != a.gear.target) {
            io.send(a.kind == Quick::Meds ? "slot5" : "slot2");
            return false;
        }
    }
    WeaponFrame f;
    if (now - a.start > 4000 || !ReadWeaponFrame(a.kind, a.gear, f)) return abort();
    if (a.pressed && a.kind == Quick::Meds) {
        // The server may already have switched to its preferred weapon when
        // pills_used/adrenaline_used arrives. Do not cut the use animation short.
        if (f.medicine == a.medicine) return false;
    } else {
        if (f.current != a.gear.target) {
            if (!a.equipped && f.current == a.gear.original) return false;
            return abort();
        }
        a.equipped = true;
        if (!a.pressed) {
            if (!f.ready || f.swinging) return false;
            for (const Button& b : held)
                if (b.refs && !_stricmp(b.command, "+attack")) return abort();
            a.pressed = true;
            a.medicine = f.medicine;
            a.beforeAttack = f.nextPrimary;
            // Source preserves the press impulse through KeyUp. A single pulse
            // cannot spill into a second swing or the newly selected primary.
            io.send("+attack -2");
            io.send("-attack -2");
            return false;
        }
        if (f.swinging) { a.sawSwing = true; return false; }
        // If Paint missed the entire swing, require a proven attack cycle.
        if (!a.sawSwing && !(f.nextPrimary > a.beforeAttack && f.ready)) return false;
    }
    if (a.gear.backSlot && f.canReturn && f.current != a.gear.back) io.send(a.gear.backSlot);
    r.origin += now - a.start;
    a = {};
    return true;
}

void Timeline::Pump(Time now, DownFn down, const Player& player) {
    // No Sleep, busy wait or catch-up bursts after a stall. Never spend the
    // press budget on old cycles. Releases on interruption are unconditional.
    int budget = 48;
    for (Run& r : running) {
        if (!r.def) continue;
        const Macro& m = *r.def;
        // The initiating weapon is a trigger condition. The action checks the
        // exact handles during its own deliberate switch.
        const bool switching = r.action.kind != Quick::None;
        const bool matches = switching ? player.MatchesPlayer(m) : player.Matches(m);
        if ((!switching && SmartWeapon(m.weapon) && player.weaponHandle != r.weaponHandle)
            || (r.source > 0 && HeldMode(m.mode) && !m.chord.Held(down, true))
            || (!matches && !(r.idleUntil && now <= r.idleUntil && player.team == Team::Any))) {
            Cancel(r);
            continue;
        }
        // A zero-gap loop may finish and begin again on the same frame. Carry
        // fractional-frame lateness across cycles, but never replay missed cycles.
        const bool landing = m.mode == Mode::Landing && r.source != 0;
        if (!switching && landing && !r.cursor && !player.grounded) { r.origin = now; continue; }
        // Earlier held keys keep their own release deadlines during a switch.
        if (switching && r.cursor)
            for (int i = 0; i < m.count; ++i)
                if (r.leases[i] && now >= r.origin + r.cycle.notes[i].end) Up(r.leases[i]);
        if (!r.cursor && !switching && now >= r.origin + r.cycle.length) r.origin = now;
        for (int pass = 0; pass < 2 && budget; ++pass) {
            // A full magazine or an active shove skips a cycle, not the toggle.
            // Only sample reserve and action readiness at the next press edge.
            if (!switching && m.weapon == Weapon::ShotgunReload && !r.cursor
                && now >= r.origin + r.Offset(r.events[0]) && !ShotgunReady(player)) {
                if (r.repetitions == 1) Cancel(r);
                else r.origin = now + r.cycle.length;
                break;
            }
            while (r.cursor < 2 * m.count && budget && now >= r.origin + r.Offset(r.events[r.cursor])) {
                const int e = r.events[r.cursor];
                --budget;
                if (e & 1) Up(r.leases[e / 2]);
                else if (QuickStep(m.steps[e / 2]) != Quick::None) {
                    if (!Advance(r, player, now)) break;
                }
                else if (!_stricmp(m.steps[e / 2].command, "spec_next")) {
                    // An idle player's physical left click is routed by
                    // ClientMode to spec_next. Raw +attack bypasses that route.
                    if (!r.idleUntil || now > r.idleUntil) { Cancel(r); break; }
                    if (!player.ownIdleBot) break;
                    io.send("spec_next");
                    Cancel(r);
                    break;
                }
                else if (!Press(r, e / 2, now)) { Cancel(r); break; }
                ++r.cursor;
            }
            if (!r.def || r.cursor < 2 * m.count) break;
            if (r.repetitions == 1 || player.team == Team::Any) { Cancel(r); break; }
            const Time next = r.origin + r.cycle.length;
            if (pass || next > now || (landing && !player.grounded)) break;
            if (r.repetitions > 1) --r.repetitions;
            Prepare(r, landing || now - next >= (Time)r.cycle.length ? now : next);
        }
    }
}

void Timeline::Stop() {
    for (Run& r : running) if (r.def) Cancel(r);
}

bool Timeline::Active() const {
    for (const Run& r : running) if (r.def) return true;
    return false;
}

bool Timeline::IdleHandoff(Time now) const {
    for (const Run& r : running) if (r.def && r.idleUntil && now <= r.idleUntil) return true;
    return false;
}

void Take::Begin(Time now) {
    count = 0;
    origin = now;
    memset(pending, 0, sizeof(pending));
}
void Take::Down(int key, Time now) {
    if (!Bindable(key) || pending[key] || count == MaxSteps || now - origin > MaxTime) return;
    if (!count) origin = now;
    Step& s = steps[count++];
    s = Step{};
    s.key = key;
    s.at = (int)(now - origin);
    pending[key] = count;
    if (Wheel(key)) Up(key, now);
}
void Take::Up(int key, Time now) {
    if (!Bindable(key) || !pending[key]) return;
    Step& s = steps[pending[key] - 1];
    s.duration = std::clamp((int)(now - origin) - s.at, 1, MaxTime);
    pending[key] = 0;
}
void Take::Finish(Time now) {
    for (int k = 1; k < KeyLimit; ++k) Up(k, now);
}
}
