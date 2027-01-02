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

// The worker claims a queued reservation before launching a native dialog.
// Even after cancellation, the dialog excludes input until its thread exits.
bool TryOpenDialog(Ticket ticket);
void DialogClosed();
bool OwnsDialog(Ticket ticket);
}
