#pragma once
namespace skthrowvoice {
constexpr char Lower(char c) { return c >= 'A' && c <= 'Z' ? c + ('a' - 'A') : c == '\\' ? '/' : c; }
constexpr bool Prefix(const char* p, const char* value) {
	while (*value) { if (Lower(*p) != *value) return false; ++p; ++value; }
	return true;
}
// Bit positions follow ClientUxLocalThrowableKind and the projectile class table.
constexpr unsigned Molotov = 1, Pipe = 2, Bile = 4, Shared = 8;
constexpr unsigned Mask(int kind) { return kind >= 1 && kind <= 3 ? 1u << (kind - 1) : 0u; }

constexpr int Line(const char* file, const char* stem) {
	while (*stem) { if (Lower(*file) != *stem) return 0; ++file; ++stem; }
	if (file[0] < '0' || file[0] > '9' || file[1] < '0' || file[1] > '9'
		|| !Prefix(file + 2, ".wav") || file[6]) return 0;
	return (file[0] - '0') * 10 + file[1] - '0';
}

// Retail scripts/talker PlayerGrenade responses. Other BoomerJar lines are
// pickup/spotting cues. Only four BattleCryTank lines are Molotov throws.
constexpr unsigned Classify(const char* sample) {
	if (!sample || !Prefix(sample, "player/survivor/voice/")) return 0;
	const char* actor = sample + sizeof("player/survivor/voice/") - 1;
	const char* file = actor;
	while (*file && Lower(*file) != '/') ++file;
	if (!*file) return 0;
	++file;
	const int n = Line(file, "grenade");
	if (n) {
		if (Prefix(actor, "coach/") && n <= 12)
			return n >= 8 && n <= 10 ? Molotov : Pipe;
		if (Prefix(actor, "gambler/") && n <= 13)
			return n == 3 || n == 4 || n == 6 || n == 8 || n == 10 || n == 12 ? Molotov : Pipe;
		if (Prefix(actor, "mechanic/") && n <= 13)
			return n == 5 || n == 6 || n == 8 || n == 10 ? Molotov : Pipe;
		if (Prefix(actor, "producer/") && n <= 7)
			return n == 3 || n == 4 || n == 6 ? Molotov : Pipe;
		// The original four survivors share the same lines for all three items.
		if (((Prefix(actor, "biker/") || Prefix(actor, "namvet/")) && n <= 6)
			|| (Prefix(actor, "manager/") && n <= 7)
			|| (Prefix(actor, "teengirl/") && (n == 2 || n == 4 || n == 9 || n == 10 || n == 12 || n == 13)))
			return Shared;
		return 0;
	}
	const int jar = Line(file, "boomerjar");
	if (jar) {
		if ((Prefix(actor, "coach/") && jar >= 9 && jar <= 11)
			|| (Prefix(actor, "gambler/") && jar >= 8 && jar <= 10)
			|| (Prefix(actor, "producer/") && jar >= 7 && jar <= 9)
			|| (Prefix(actor, "mechanic/") && ((jar >= 8 && jar <= 15) || (jar >= 18 && jar <= 21))))
			return Bile;
		return 0;
	}
	const int tank = Line(file, "battlecrytank");
	if ((Prefix(actor, "mechanic/") && tank == 5)
		|| (Prefix(actor, "producer/") && tank >= 2 && tank <= 4)) return Molotov;
	return 0;
}

// A held item arms suppression only. Stock scenes can start 0.5–1 s late,
// with an additional offset before speech. No timer ever plays pack audio.
struct Window {
	unsigned mask = 0;
	unsigned last[3]{};
	void observe(int kind, unsigned available, unsigned now) {
		// A quick pickup must not cancel the previous item's delayed line.
		// Shared L4D1 speech follows the most recently observed item.
		if (kind) {
			const unsigned bit = Mask(kind) & available;
			mask &= ~Shared;
			if (bit) {
				mask |= bit | Shared;
				last[kind - 1] = now;
			}
		}
		for (int i = 0; i < 3; ++i)
			if (now - last[i] > 1250u) mask &= ~(1u << i);
		if (mask == Shared) mask = 0;
	}
};

// Read-only snapshot for both the client and server sound routes.
struct Gate {
	unsigned epoch;
	unsigned short local, mask;
	bool matches(int emitter, int speaker, const char* sample, int flags) const {
		constexpr int control = 1 | 2 | 4 | 8 | 32 | 64 | 512;
		return mask && local && emitter == local && (speaker <= 0 || speaker == local)
			&& !(flags & control) && (Classify(sample) & mask);
	}
};
}
