#pragma once

namespace listen_slots {
inline constexpr int kStockCapacity = 18;
inline constexpr int kExpandedCapacity = 31;

constexpr bool DirectSession(int lobbySlots, unsigned cookieLow, unsigned cookieHigh) {
    return !lobbySlots && !cookieLow && !cookieHigh;
}

constexpr int PlanCapacity(bool wanted, bool background, bool direct, int current, bool owned) {
    const int baseline = owned && current == kExpandedCapacity ? kStockCapacity : current;
    return wanted && !background && direct && baseline == kStockCapacity
        ? kExpandedCapacity : baseline;
}

constexpr bool ExpandHumanLimit(bool active, bool direct, int capacity) {
    return active && direct && capacity == kExpandedCapacity;
}
}
