#pragma once

// Last active subsystem for a diagnostic breadcrumb. The exception filter
// checks the module separately before attributing a fault to Skeeto.
enum class CrashSite { Idle, Paint, Event, LevelInit, Crosshair, Worker, Settings, Menu };

void CrashMark(CrashSite site);
void CrashInstallFilter();
