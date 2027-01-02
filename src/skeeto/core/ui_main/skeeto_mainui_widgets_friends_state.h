#pragma once

// Paint reads the last complete scan. Partial rows, Steam IDs and texture
// lifetimes remain private to the pump.
struct MainUiFriendsView {
	static constexpr int kRows = 16;
	wchar_t names[kRows][64]{};
	int count = 0;
	int total = 0;
	bool available = false;
	unsigned revision = 1;
};

extern const MainUiFriendsView& g_mainUiFriends;
void MainUiFriendsSample();
int MainUiFriendAvatar(int row);
