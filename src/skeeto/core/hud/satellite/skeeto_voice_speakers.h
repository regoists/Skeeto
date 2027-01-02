#pragma once
#include <cstdint>

// Paint-only snapshot. The local talk indicator is separate from remote slots.
struct VoiceSpeakers {
	uint32_t remote;
	bool local;
};
VoiceSpeakers VoiceHudSpeakers();
