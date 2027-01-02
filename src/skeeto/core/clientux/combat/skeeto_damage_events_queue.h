#pragma once

struct DamageEventRecord;

enum { kDamageEventQueueMax = 64 };

void EnqueueDamageEvent(void* ev);
// A death confirmation needs only the userid. Never retain an engine event.
void EnqueueSpecialDeath(int victimUserId);
// The caller chooses whether a completed chapter may settle during this drain.
bool DamageEventQueuePending();
void DrainDamageEventQueue(bool allowChapterSettle);
void EnqueueListenDamageEvent(void* ev, bool infected);
void EnqueueListenBossSpawn(void* ev, bool tank);
bool ListenDamageEventsPending();
void DrainListenDamageEvents();
bool HitFeedbackTakeDetectionLog();
bool ListenDamageWanted();
enum class ListenDamageSource { Common, Witch, Special, Tank };
bool ListenDamageSourceAvailable(ListenDamageSource source);
