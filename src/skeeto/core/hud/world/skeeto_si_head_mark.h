#pragma once

enum SiHeadMarkKind {
	kSiHeadMarkSmoker = 0,
	kSiHeadMarkBoomer,
	kSiHeadMarkHunter,
	kSiHeadMarkSpitter,
	kSiHeadMarkJockey,
	kSiHeadMarkCharger,
	kSiHeadMarkWitch,
	kSiHeadMarkTank,
	kSiHeadMarkKindCount
};

bool SiHeadMarkEnabled();
void SiHeadMarkSetEnabled(bool enabled);
bool SiHeadMarkKindEnabled(int kind);
void SiHeadMarkSetKindEnabled(int kind, bool enabled);
bool SiHeadMarkWanted();
void SiHeadMarkNoteWitch(int ent);
void SiHeadMarkPaint();
