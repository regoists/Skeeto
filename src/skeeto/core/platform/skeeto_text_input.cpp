#include "platform/skeeto_text_input.h"
#include <Windows.h>
#include <atomic>

namespace sktext {
namespace {
// Only ticket allocation and worker lifecycle transitions need serialization.
// No window, file or queue operations run under this lock.
SRWLOCK lock = SRWLOCK_INIT;
Ticket next = 0;
bool accepting = false;
bool dialogOpen = false;
std::atomic<Ticket> active{};
std::atomic<Ticket> dialog{};
}

void Start() {
    AcquireSRWLockExclusive(&lock);
    accepting = true;
    ReleaseSRWLockExclusive(&lock);
}

void Stop() {
    AcquireSRWLockExclusive(&lock);
    accepting = false;
    active.store(0);
    ReleaseSRWLockExclusive(&lock);
}

Ticket Reserve() {
    if (!TryAcquireSRWLockExclusive(&lock)) return 0;
    Ticket ticket = 0;
    if (accepting && !dialogOpen && !active.load()) {
        if (++next == 0) ++next;
        ticket = next;
        active.store(ticket);
    }
    ReleaseSRWLockExclusive(&lock);
    return ticket;
}

bool Owns(Ticket ticket) {
    return ticket && active.load() == ticket;
}

bool Release(Ticket ticket) {
    return ticket && active.compare_exchange_strong(ticket, 0);
}

void DialogOpened(Ticket ticket) {
    AcquireSRWLockExclusive(&lock);
    dialogOpen = true;
    dialog.store(ticket);
    ReleaseSRWLockExclusive(&lock);
}

void DialogClosed() {
    AcquireSRWLockExclusive(&lock);
    dialog.store(0);
    dialogOpen = false;
    ReleaseSRWLockExclusive(&lock);
}

bool OwnsDialog(Ticket ticket) {
    return Owns(ticket) && dialog.load() == ticket;
}
}
