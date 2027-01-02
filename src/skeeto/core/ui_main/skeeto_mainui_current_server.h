#pragma once

struct MainUiBattleRecord;
struct MainUiServerRecord;

// Event strings live only for this call. Disabled spawns replace the previous
// identity with an empty one, even if the previous server was visible.
void MainUiServerSpawn(const char* address, const char* hostname, int port);
void MainUiServerDisconnected();

// Paint and event consumers never wait for publication.
bool MainUiTryReadCurrentServer(MainUiServerRecord& out);
void MainUiFillBattleServer(MainUiBattleRecord& battle);

// The caller has already sampled homepage activation and the Paint clock.
void MainUiRememberServerTick(bool on, unsigned long now);
