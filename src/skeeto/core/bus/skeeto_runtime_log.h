#pragma once

enum class LogState { Off, Pending, Active, Failed, Limit };
extern int g_debugLogLaunch; // Process override. Zero uses the persisted mode.
LogState RuntimeLogState();
LogState LastLogEnd();
int RuntimeLogSelectedMode();
bool RuntimeLogCycleMode(); // A launch override prevents interactive edits.
void LogOpenIfEnabled();
void LogClose();
void LogFlushPending();
void LogWorkerPump();
void LogUiModules();
