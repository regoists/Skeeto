#pragma once

#include <array>

// The mixer reserves slot zero for its master switch. Only the classified
// channels participate in the sound hook, in mixer and menu order.
enum class SoundVolumeGroup : unsigned char {
	None,
	Gunfire,
	WeaponHandling,
	Melee,
	Chainsaw,
	Footsteps,
	SurvivorVoice,
	SpecialInfected,
	CommonInfected,
	Tank,
	Witch,
	Explosions,
	Throwables,
	Ambient,
	Ui,
	Vehicles,
	Items,
	ScriptCue,
	Count,
};

constexpr int SoundVolumeIndex(SoundVolumeGroup group) {
	return static_cast<int>(group) - 1;
}
inline constexpr int kSoundVolumeSliderCount = SoundVolumeIndex(SoundVolumeGroup::Count);
inline constexpr int kSoundVolumeMax = 100;
using ClassifiedVolumes = std::array<int, kSoundVolumeSliderCount>;
extern ClassifiedVolumes g_classifiedVolumes;
