#pragma once

#include <cstdint>

// Paint-thread cache shared by TAB and chapter statistics.
using TabAvatarAccountSource = int (*)(uint32_t* accounts, int capacity);
// True when the shared prefetch tick was consumed, including unavailable Steam.
bool TabAvatarPrefetch(bool enabled, TabAvatarAccountSource boardAccounts);
void TabAvatarUploadTick(int budget = 1);
int TabAvatarTex(uint32_t account);
