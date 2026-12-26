#pragma once

namespace shove_art {
// Bake each sharp mark at the size the player will actually see.
// Only plate and rail bodies are stretched.
enum Mark { Plate, Edge, Pip, PipSpent, Rail, RailFill, Count };

struct Region { int x, y, w, h; };

struct Atlas {
	int width, height, id;
	int digitH, digitW, digitAdvance;
	int pipW, pipH, railH, corner;
	Region marks[Count];
	Region digits[10];
};

const Atlas* Acquire(int digitH, int pipW, int pipH, int railH);
void Invalidate();
void RetireFaulted();
}
