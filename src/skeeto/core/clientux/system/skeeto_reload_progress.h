#pragma once

// Paint only. A missing weapon or unreadable reload flag cannot confirm a
// reload ending. Fire timing remains useful when just that flag is absent.
struct ReloadProgress {
	int weaponHandle = 0;
	bool reloading = false;
	float fraction = 0.f;
	float fireRemaining = 0.f;

	bool ShowsProgress() const { return reloading || fireRemaining > .18f; }
};

ReloadProgress ReloadProgressSample();
void ReloadProgressReset();
// After all game-panel consumers. Interleaved UI-only Paints are not a gap.
void ReloadProgressEndPaint();
