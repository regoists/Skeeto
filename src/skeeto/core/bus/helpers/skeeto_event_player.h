#pragma once

// For event fields accepting user IDs or raw player slots. Strict user-ID
// consumers must continue to use EngPlayerForUserID directly.
int EventPlayerSlot(void* ev, const char* key, const char* fallbackKey = nullptr);
