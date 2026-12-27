#pragma once
#include "macro/model.h"

namespace skmacro::extra {
// The game window and Paint must belong to the same thread. Only the trigger
// picker and armed libraries containing extra keys need this listener.
enum class Watch { Off, Keys, KeysAndMouse, Capture };
bool Listen(Watch mode);
bool Held(int key);
unsigned Presses(int key);
bool LostFocus();
bool Trigger(int key, bool down);

// Raw mouse state (when supplied) includes the first five ordinary buttons.
// Track the device holding each extra bit, so a second mouse cannot release it.
struct MouseState {
    std::uintptr_t owner[TriggerLimit-Mouse6]{};
    unsigned held = 0;
    unsigned Update(std::uintptr_t device, unsigned bits);
};
}
