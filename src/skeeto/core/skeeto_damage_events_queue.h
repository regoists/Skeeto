#pragma once

struct DamageEventRecord;

enum { kDamageEventQueueMax = 64 };

void EnqueueDamageEvent(void* ev, bool siDeath = false);
