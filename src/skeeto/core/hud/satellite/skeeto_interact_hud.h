#pragma once

struct TeamHudSlot;

// One Paint only. The pre-paint stock decision and post-paint suite share this sample.
struct SuiteInteraction {
	const void* pawn = nullptr;
	const wchar_t* caption = nullptr;
	float fraction = -1.f, remain = -1.f;
};

SuiteInteraction InteractHudSample(const TeamHudSlot& owner);
void InteractHudPaint(const TeamHudSlot* suiteOwner, const SuiteInteraction& sample);
