#pragma once

// Paint-only roster shared by the trainer and automatic idle dodge.
namespace tongue_watch {
constexpr int MaxPlayers = 32;
constexpr int Extending = 2;

struct Smoker {
    int slot;
    void* identity; // Compare only. Reacquire the entity before reading it.
};
struct Roster {
    Smoker entries[MaxPlayers];
    int count;
    unsigned revision;
};
const Roster& Candidates(unsigned now);
void Reset();
bool Live(void* player);
bool Controlled(const void* survivor);
}
