#pragma once

#include "chapstats/skeeto_checkpoint_stats.h"
#include <algorithm>

// One connected human, one attempt. Input/output order is the engine's
// checkpoint array (Witch 7, Tank 8), not the order of the chapter columns.
struct IdleKillRecord {
	int uid = 0;
	unsigned account = 0;
	int bot = 0;
	bool sampled = false;
	bool bound = false;
	bool returning = false;
	int total[kCkptZkN]{};
	int raw[kCkptZkN]{};
	int lastBot[kCkptZkN]{};
	int gained[kCkptZkN]{};
	int events[kCkptZkN]{};
	int credited[kCkptZkN]{};

	void Identify(int user, unsigned acct) {
		if (uid != user || (account && acct && account != acct)) *this = {};
		uid = user;
		if (acct) account = acct;
	}

	void Playing(const int* human, int* added) {
		for (int k = 0; k < kCkptZkN; ++k) {
			// Death and takeover can arrive before the next Paint. Only a
			// matching end event can finish an already confirmed idle interval.
			if (returning) {
				added[k] = (std::max)(0, events[k] - credited[k]);
				total[k] += added[k];
			}
			// Some servers copy the bot's kills back, others keep the old
			// human values. Only carry the missing portion into the next delta.
			if (bot) total[k] = (std::max)(total[k], human[k]);
			else if (!sampled || human[k] < raw[k]) total[k] = human[k];
			else total[k] += human[k] - raw[k];
			raw[k] = human[k];
		}
		sampled = true;
		bound = returning = false;
		bot = 0;
	}

	void Observe(int botUid, const int* human, const int* ai, int* added) {
		const bool start = !bound || bot != botUid;
		for (int k = 0; k < kCkptZkN; ++k) {
			if (start) {
				if (!sampled) total[k] = human[k];
				else if (!bot && human[k] > raw[k]) total[k] += human[k] - raw[k];
				raw[k] = human[k];
				// Never import the bot's pre-idle history.
				gained[k] = events[k] = credited[k] = 0;
			} else if (ai[k] > lastBot[k]) {
				// The same bot may reset its checkpoint while still covering this player.
				gained[k] += ai[k] - lastBot[k];
			}
			lastBot[k] = ai[k];
			// Replicated counters and player_death describe the same kills.
			const int count = (std::max)({gained[k], human[k] - raw[k], events[k]});
			added[k] = (std::max)(0, count - credited[k]);
			credited[k] += added[k];
			total[k] += added[k];
		}
		sampled = bound = true;
		if (start) returning = false;
		bot = botUid;
	}
};
