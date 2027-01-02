#pragma once

// Event/recv only records the advertised policy. Paint and LevelInit apply it.
void ServerSessionOnSpawn(bool vanilla);
void ServerSessionRecheckPolicy(const char* trigger);
void ServerSessionPaint(bool connected, bool inGame);
