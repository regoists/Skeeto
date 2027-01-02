#pragma once

// Paint owns catalog recovery. A map boundary interrupts work but keeps the completed catalog.
void FeedbackCatalogSuspendRecovery();
bool FeedbackCatalogAwaitingWorkshop();
void FeedbackCatalogPump();
void PrecacheSelectedParticles(const char* reason);
void PrecacheFeedbackSelectionInGame(const char* reason);
const char* NormSoundSample(const char* relativePath);
int NativeAddonsLoadState();
