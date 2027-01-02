#include "ui_main/skeeto_mainui_widgets_pump.h"
#include "ui_main/skeeto_mainui_widgets_friends_state.h"

#include "ui_main/skeeto_mainui_services.h"
#include "ui_main/skeeto_mainui_shell_state.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "shared/ui_ids/main.generated.h"

#include <Windows.h>
#include <cstdio>
#include <cstring>
#include <cwchar>

namespace {
struct MainUiFriendGame {
	uint64_t game;
	uint32_t ip;
	uint16_t port;
	uint16_t query;
	uint64_t lobby;
};
static_assert(sizeof(MainUiFriendGame) == 24, "Steam x86 FriendGameInfo layout");

struct MainUiFriendsApi {
	void* (__cdecl* friends)() = nullptr;
	void* (__cdecl* utils)() = nullptr;
	int (__cdecl* count)(void*, int) = nullptr;
	uint64_t (__cdecl* index)(void*, int, int) = nullptr;
	const char* (__cdecl* name)(void*, uint64_t) = nullptr;
	bool (__cdecl* game)(void*, uint64_t, MainUiFriendGame*) = nullptr;
	int (__cdecl* avatar)(void*, uint64_t) = nullptr;
	int (__cdecl* avatarMedium)(void*, uint64_t) = nullptr;
	int (__cdecl* avatarLarge)(void*, uint64_t) = nullptr;
	bool (__cdecl* size)(void*, int, uint32_t*, uint32_t*) = nullptr;
	bool (__cdecl* rgba)(void*, int, unsigned char*, int) = nullptr;
};

constexpr int kRows = MainUiFriendsView::kRows;
constexpr int kFriendLimit = 4096;
constexpr int kPerSlice = 16;

struct FriendScan {
	uint64_t ids[kRows]{};
	wchar_t names[kRows][64]{};
	int cursor = 0;
	int limit = 0;
	int found = 0;
	DWORD sampledAt = 0;
	DWORD delay = 0;
	bool scanning = false;
	bool active = false;
};

MainUiFriendsApi friendsApi{};
MainUiFriendsView visible{};
uint64_t visibleIds[kRows]{};
FriendScan scan{};

bool MainUiFriendsBind() {
	if (friendsApi.friends)
		return true;
	HMODULE api = GetModuleHandleW(L"steam_api.dll");
	if (!api)
		return false;
	auto& f = friendsApi;
#define MAINUI_STEAM_BIND(member, exportName) f.member = (decltype(f.member))GetProcAddress(api, exportName)
	MAINUI_STEAM_BIND(friends, "SteamAPI_SteamFriends_v017");
	MAINUI_STEAM_BIND(utils, "SteamAPI_SteamUtils_v010");
	MAINUI_STEAM_BIND(count, "SteamAPI_ISteamFriends_GetFriendCount");
	MAINUI_STEAM_BIND(index, "SteamAPI_ISteamFriends_GetFriendByIndex");
	MAINUI_STEAM_BIND(name, "SteamAPI_ISteamFriends_GetFriendPersonaName");
	MAINUI_STEAM_BIND(game, "SteamAPI_ISteamFriends_GetFriendGamePlayed");
	MAINUI_STEAM_BIND(avatar, "SteamAPI_ISteamFriends_GetSmallFriendAvatar");
	MAINUI_STEAM_BIND(avatarMedium, "SteamAPI_ISteamFriends_GetMediumFriendAvatar");
	MAINUI_STEAM_BIND(avatarLarge, "SteamAPI_ISteamFriends_GetLargeFriendAvatar");
	MAINUI_STEAM_BIND(size, "SteamAPI_ISteamUtils_GetImageSize");
	MAINUI_STEAM_BIND(rgba, "SteamAPI_ISteamUtils_GetImageRGBA");
#undef MAINUI_STEAM_BIND
	if (!f.friends || !f.count || !f.index || !f.name || !f.game) {
		f = MainUiFriendsApi{};
		return false;
	}
	return true;
}

void CollectFriend(void* friends, uint64_t sid) {
	MainUiFriendGame game{};
	if (!sid || !friendsApi.game(friends, sid, &game) || (game.game & 0xffffffu) != 550u) return;
	const int row = scan.found++;
	if (row >= kRows) return;

	scan.ids[row] = sid;
	auto& text = scan.names[row];
	const char* name = friendsApi.name(friends, sid);
	if (name) MultiByteToWideChar(CP_UTF8, 0, name, -1, text, _countof(text));
	text[_countof(text) - 1] = 0;
	for (wchar_t* p = text; *p; ++p)
		if (*p < 32 || *p == 127) *p = L' ';
	if (!text[0]) wcscpy_s(text, UiText(UiId::MainUiFriendUnknown, L"Steam 好友"));
}

void HideFriends() {
	visible.available = false;
	visible.count = visible.total = 0;
	++visible.revision;
}

void ScanFailed(DWORD delay) {
	scan.scanning = false;
	scan.delay = delay;
	if (visible.available) HideFriends();
}

void PublishFriends() {
	scan.scanning = false;
	scan.delay = 5000u;
	visible.total = scan.found;
	visible.count = scan.found < kRows ? scan.found : kRows;
	memcpy(visible.names, scan.names, sizeof(visible.names));
	memcpy(visibleIds, scan.ids, sizeof(visibleIds));
	++visible.revision;
}
} // namespace

const MainUiFriendsView& g_mainUiFriends = visible;

void MainUiFriendsStop() {
	if (!scan.active) return;
	scan.active = scan.scanning = false;
	HideFriends();
}

void MainUiFriendsSample() {
	const DWORD now = GetTickCount();
	// Tick zero and high-bit ticks are valid first samples, including after reopen.
	if (scan.active && now - scan.sampledAt < scan.delay) return;
	scan.active = true;
	scan.sampledAt = now;
	scan.delay = 50u;
	if (!MainUiFriendsBind()) {
		ScanFailed(30000u);
		return;
	}
	__try {
		void* friends = friendsApi.friends();
		if (!friends) {
			ScanFailed(5000u);
			return;
		}
		if (!scan.scanning) {
			const int count = friendsApi.count(friends, 4);
			if (count < 0) {
				ScanFailed(5000u);
				return;
			}
			visible.available = true;
			scan.limit = count > kFriendLimit ? kFriendLimit : count;
			scan.cursor = scan.found = 0;
			scan.scanning = true;
			memset(scan.names, 0, sizeof(scan.names));
			memset(scan.ids, 0, sizeof(scan.ids));
		}
		for (int i = 0; i < kPerSlice && scan.cursor < scan.limit; ++i)
			CollectFriend(friends, friendsApi.index(friends, scan.cursor++, 4));
		if (scan.cursor == scan.limit) PublishFriends();
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		ScanFailed(30000u);
	}
}

int MainUiFriendAvatar(int row) {
	struct Portrait {
		uint64_t sid = 0;
		int texture = 0;
		int epoch = 0;
		DWORD attemptedAt = 0;
		DWORD delay = 0;
		bool ready = false;
	};
	static Portrait portraits[kRows]{};
	static DWORD lastFetch = 0;
	static bool fetched = false;
	static unsigned char pixels[64 * 64 * 4]{};
	if (row < 0 || row >= visible.count) return -1;
	auto& p = portraits[row];
	auto& f = friendsApi;
	const uint64_t sid = visibleIds[row];
	const DWORD now = GetTickCount();
	// Record the identity before fetching. A failed first portrait must keep
	// its cooldown so later rows get their turn in the 100 ms upload budget.
	if (p.sid != sid || p.epoch != g_sktFontEpoch) {
		p.sid = sid;
		p.epoch = g_sktFontEpoch;
		p.ready = false;
		p.delay = 0;
	}
	if (p.ready) return p.texture - 1;
	if (g_mainUiUnderlay || now - p.attemptedAt < p.delay || (fetched && now - lastFetch < 100u)
		|| !f.utils || !f.avatar || !f.size || !f.rgba) return -1;
	fetched = true;
	lastFetch = p.attemptedAt = now;
	p.delay = 2000u;
	__try {
		void* friends = f.friends();
		void* utils = f.utils();
		if (!friends || !utils) return -1;
		const int image = f.avatar(friends, sid);
		uint32_t w = 0, h = 0;
		if (image <= 0 || !f.size(utils, image, &w, &h) || !w || !h || w > 64 || h > 64 ||
			!f.rgba(utils, image, pixels, (int)(w * h * 4))) return -1;
		if (!p.texture) {
			using Create = int(__thiscall*)(void*, bool);
			auto create = (Create)VGet(g_surf, kVmtSurfCreateNewTextureID);
			if (!create || !IsExec((void*)create)) return -1;
			const int id = create(g_surf, true);
			if (id < 0) return -1;
			p.texture = id + 1;
		}
		SurfSetTextureRGBA(p.texture - 1, pixels, (int)w, (int)h, 1);
		p.ready = true;
		return p.texture - 1;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		p.delay = 30000u;
		return -1;
	}
}

void MainUiPrefetchReportAvatar() {
	static DWORD next = 0;
	static bool ready = false;
	if (ready)
		return;
	const DWORD now = GetTickCount();
	if (next && (LONG)(now - next) < 0)
		return;
	next = now + 2000u;
	if (!MainUiFriendsBind())
		return;
	HMODULE api = GetModuleHandleW(L"steam_api.dll");
	if (!api)
		return;
	using SteamUserFn = void* (__cdecl*)();
	SteamUserFn steamUser = (SteamUserFn)GetProcAddress(api, "SteamAPI_SteamUser_v021");
	if (!steamUser)
		steamUser = (SteamUserFn)GetProcAddress(api, "SteamAPI_SteamUser_v020");
	if (!steamUser)
		steamUser = (SteamUserFn)GetProcAddress(api, "SteamAPI_SteamUser_v019");
	auto getSteamId = (uint64_t(__cdecl*)(void*))GetProcAddress(api, "SteamAPI_ISteamUser_GetSteamID");
	auto& f = friendsApi;
	if (!steamUser || !getSteamId || !f.avatarLarge) {
		ready = true;
		return;
	}
	__try {
		void* user = steamUser();
		void* fr = f.friends();
		if (!user || !fr)
			return;
		const uint64_t sid = getSteamId(user);
		if (sid && f.avatarLarge(fr, sid) > 0)
			ready = true;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
	}
}

void MainUiFillReportIdentity(MainUiCareerReport* out) {
	if (!out)
		return;
	out->personaName[0] = 0;
	out->steamId[0] = 0;
	g_mainUiAvatarUri[0] = 0;
	HMODULE api = GetModuleHandleW(L"steam_api.dll");
	if (!api)
		return;
	using SteamUserFn = void* (__cdecl*)();
	SteamUserFn steamUser = (SteamUserFn)GetProcAddress(api, "SteamAPI_SteamUser_v021");
	if (!steamUser)
		steamUser = (SteamUserFn)GetProcAddress(api, "SteamAPI_SteamUser_v020");
	if (!steamUser)
		steamUser = (SteamUserFn)GetProcAddress(api, "SteamAPI_SteamUser_v019");
	auto getSteamId = (uint64_t(__cdecl*)(void*))GetProcAddress(api, "SteamAPI_ISteamUser_GetSteamID");
	if (!MainUiFriendsBind() || !steamUser || !getSteamId)
		return;
	auto& f = friendsApi;
	__try {
		void* user = steamUser();
		void* fr = f.friends();
		void* ut = f.utils ? f.utils() : nullptr;
		if (!user || !fr)
			return;
		const uint64_t sid = getSteamId(user);
		if (!sid)
			return;
		snprintf(out->steamId, sizeof(out->steamId), "%llu", (unsigned long long)sid);
		const char* name = f.name(fr, sid);
		if (name && name[0]) {
			strncpy_s(out->personaName, name, _TRUNCATE);
			for (char* p = out->personaName; *p; ++p)
				if ((unsigned char)*p < 32 || *p == 127)
					*p = ' ';
		}
		if (!ut || !f.size || !f.rgba)
			return;
		int image = 0;
		if (f.avatarLarge)
			image = f.avatarLarge(fr, sid);
		if (image <= 0 && f.avatarMedium)
			image = f.avatarMedium(fr, sid);
		if (image <= 0 && f.avatar)
			image = f.avatar(fr, sid);
		uint32_t w = 0;
		uint32_t h = 0;
		constexpr int kAvatarPx = 184;
		static unsigned char pixels[kAvatarPx * kAvatarPx * 4];
		static unsigned char bmp[14 + 40 + kAvatarPx * kAvatarPx * 4];
		if (image <= 0 || !f.size(ut, image, &w, &h) || !w || !h || w > kAvatarPx || h > kAvatarPx ||
		    !f.rgba(ut, image, pixels, (int)(w * h * 4)))
			return;
		const int rowBytes = (int)(w * 4);
		const int pixelBytes = rowBytes * (int)h;
		const int fileBytes = 14 + 40 + pixelBytes;
		if (fileBytes <= 0 || fileBytes > (int)sizeof(bmp))
			return;
		bmp[0] = 'B';
		bmp[1] = 'M';
		bmp[2] = (unsigned char)fileBytes;
		bmp[3] = (unsigned char)(fileBytes >> 8);
		bmp[4] = (unsigned char)(fileBytes >> 16);
		bmp[5] = (unsigned char)(fileBytes >> 24);
		bmp[10] = 54;
		bmp[14] = 40;
		bmp[18] = (unsigned char)w;
		bmp[19] = (unsigned char)(w >> 8);
		bmp[20] = (unsigned char)(w >> 16);
		bmp[21] = (unsigned char)(w >> 24);
		bmp[22] = (unsigned char)h;
		bmp[23] = (unsigned char)(h >> 8);
		bmp[24] = (unsigned char)(h >> 16);
		bmp[25] = (unsigned char)(h >> 24);
		bmp[26] = 1;
		bmp[28] = 32;
		for (uint32_t y = 0; y < h; ++y) {
			const unsigned char* src = pixels + ((h - 1 - y) * w * 4);
			unsigned char* dst = bmp + 54 + (int)y * rowBytes;
			for (uint32_t x = 0; x < w; ++x) {
				dst[x * 4 + 0] = src[x * 4 + 2];
				dst[x * 4 + 1] = src[x * 4 + 1];
				dst[x * 4 + 2] = src[x * 4 + 0];
				dst[x * 4 + 3] = src[x * 4 + 3];
			}
		}
		static const char kB64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
		char* d = g_mainUiAvatarUri;
		const char* prefix = "data:image/bmp;base64,";
		const size_t prefixN = strlen(prefix);
		if (prefixN >= kMainUiAvatarUriChars)
			return;
		memcpy(d, prefix, prefixN);
		d += prefixN;
		size_t left = kMainUiAvatarUriChars - prefixN - 1;
		for (int i = 0; i < fileBytes; i += 3) {
			const unsigned a = bmp[i];
			const unsigned b = (i + 1 < fileBytes) ? bmp[i + 1] : 0;
			const unsigned c = (i + 2 < fileBytes) ? bmp[i + 2] : 0;
			const unsigned n = (a << 16) | (b << 8) | c;
			char enc[5]{kB64[(n >> 18) & 63], kB64[(n >> 12) & 63], (i + 1 < fileBytes) ? kB64[(n >> 6) & 63] : '=',
			            (i + 2 < fileBytes) ? kB64[n & 63] : '=', 0};
			if (left < 4) {
				g_mainUiAvatarUri[0] = 0;
				return;
			}
			memcpy(d, enc, 4);
			d += 4;
			left -= 4;
		}
		*d = 0;
	} __except (EXCEPTION_EXECUTE_HANDLER) {
		out->personaName[0] = 0;
		out->steamId[0] = 0;
		g_mainUiAvatarUri[0] = 0;
	}
}