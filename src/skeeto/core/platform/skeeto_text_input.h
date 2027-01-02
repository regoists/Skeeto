#pragma once

// One active text request across game-thread inline controls and modal dialogs.
// Release may run on cancellation, window destruction, or result consumption.
namespace sktext {
using Ticket = unsigned;

void Start();
void Stop();
Ticket Reserve();
bool Owns(Ticket ticket);
bool Release(Ticket ticket);

// The dialog worker owns this lifetime. A file picker has no text ticket,
// but still excludes new input until its native thread actually finishes.
void DialogOpened(Ticket ticket);
void DialogClosed();
bool OwnsDialog(Ticket ticket);
}
