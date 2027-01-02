#pragma once

#include <Windows.h>
#include <atomic>

// Existing diagnostic total includes stop-event, message-wait and input release failures.
extern std::atomic<unsigned> g_clientUiWaitFaults;

void ClientUiPrepareStopEvent();
void ClientUiSignalStop();
bool ClientUiCanStart();
bool ClientUiNextMessage(MSG* msg, const std::atomic_bool& running);
