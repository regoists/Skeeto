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
extern bool g_optClientSoundVolume;
extern int g_optClientSoundVolStep;
extern bool g_optSound;
extern int g_optSfxVol;

// Slot 0 controls the category switch. Slots 1..N follow SoundVolumeGroup.
inline constexpr int kAudioMixerHit = kSoundVolumeSliderCount + 1;
inline constexpr int kAudioMixerSafeMusic = kAudioMixerHit + 1;
enum class AudioMixerInput { Menu, HitFeedback, Slider };

const int* AudioMixerPercentPtr(int index);
bool AudioMixerEdit(int index, int percent, AudioMixerInput input);
void AudioMixerToggleCategories();
void AudioMixerToggleFeedback();
void CycleSoundVolStep(int dir);
void AudioMixerPushConVars();
void BackgroundPushVolumeConVar(int value);
void AudioMixerSyncFromConVars();
void RegisterSkeetoAudioMixerConVars();
