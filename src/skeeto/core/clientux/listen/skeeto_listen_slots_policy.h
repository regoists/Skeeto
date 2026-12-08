#pragma once

namespace listen_slots {
inline constexpr int kStockCapacity = 18;
inline constexpr int kExpandedCapacity = 31;

inline constexpr unsigned kGameUiWarningStart = 0xEBBD6;
inline constexpr unsigned kGameUiCleanupStart = 0xEBC09;
inline constexpr unsigned char kGameUiWarningSkip[] = {
    0xEB, kGameUiCleanupStart - (kGameUiWarningStart + 2)
};
static_assert(kGameUiWarningSkip[1] <= 127);

constexpr bool DirectSession(int lobbySlots, unsigned cookieLow, unsigned cookieHigh) {
    return !lobbySlots && !cookieLow && !cookieHigh;
}

constexpr int PlanCapacity(bool wanted, bool background, int current, bool owned) {
    const int baseline = owned && current == kExpandedCapacity ? kStockCapacity : current;
    return wanted && !background && baseline == kStockCapacity
        ? kExpandedCapacity : baseline;
}

constexpr bool ExpandHumanLimit(bool active, bool direct, int capacity) {
    return active && direct && capacity == kExpandedCapacity;
}
}
