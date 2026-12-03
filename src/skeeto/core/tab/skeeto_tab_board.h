#pragma once

#include <cstdint>

// Called from the game thread at the existing Paint and event boundaries.
void TabBoardDraw(bool preview, bool quiet);
int TabAvatarBoardAccounts(uint32_t* accounts, int capacity);
int TabBoardIdleHumanUid(void* botEntity);
int TabBoardCreditUid(int userId);
void TabBoardRequestGather();
void TabBoardClearCachedRows();
