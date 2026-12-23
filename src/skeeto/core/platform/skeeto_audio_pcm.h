#pragma once
// Platform-private PCM decode/output helpers shared by the background video
// audio worker and the music playback workers. No shared state.
#include <Windows.h>
#include <mfapi.h>
#include <mfidl.h>
#include <mfreadwrite.h>
#include <mmsystem.h>
#include <cstring>
#include <vector>

#pragma comment(lib, "winmm.lib")

constexpr int kAudioBlockCount = 16;
constexpr unsigned int kAudioSampleMax = 2u * 1024u * 1024u;

struct AudioBlock {
	WAVEHDR header{};
	std::vector<unsigned char> bytes;
	bool prepared = false;
};

inline bool OpenAudioReader(const wchar_t* source, IMFSourceReader** outReader,
	WAVEFORMATEX* outFormat) {
	if (!source || !outReader || !outFormat) return false;
	*outReader = nullptr;
	memset(outFormat, 0, sizeof(*outFormat));
	IMFAttributes* attrs = nullptr;
	IMFSourceReader* reader = nullptr;
	IMFMediaType* native = nullptr;
	IMFMediaType* output = nullptr;
	UINT32 channels = 0, sampleRate = 0;
	bool ok = false;
	if (FAILED(MFCreateAttributes(&attrs, 2))) goto done;
	attrs->SetUINT32(MF_READWRITE_ENABLE_HARDWARE_TRANSFORMS, TRUE);
	attrs->SetUINT32(MF_LOW_LATENCY, TRUE);
	if (FAILED(MFCreateSourceReaderFromURL(source, attrs, &reader)) || !reader) goto done;
	reader->SetStreamSelection(MF_SOURCE_READER_ALL_STREAMS, FALSE);
	if (FAILED(reader->SetStreamSelection(MF_SOURCE_READER_FIRST_AUDIO_STREAM, TRUE))) goto done;
	if (FAILED(reader->GetNativeMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, 0, &native))) goto done;
	native->GetUINT32(MF_MT_AUDIO_NUM_CHANNELS, &channels);
	native->GetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, &sampleRate);
	if (!channels || channels > 8 || sampleRate < 8000 || sampleRate > 192000) goto done;
	// Background packs are normally stereo AAC. Request bounded 16-bit PCM so
	// waveOut receives a fixed-size, mixer-friendly format. Downmix multichannel
	// sources to stereo instead of exposing an invalid legacy WAVEFORMATEX.
	if (channels > 2) channels = 2;
	if (FAILED(MFCreateMediaType(&output))) goto done;
	output->SetGUID(MF_MT_MAJOR_TYPE, MFMediaType_Audio);
	output->SetGUID(MF_MT_SUBTYPE, MFAudioFormat_PCM);
	output->SetUINT32(MF_MT_AUDIO_NUM_CHANNELS, channels);
	output->SetUINT32(MF_MT_AUDIO_SAMPLES_PER_SECOND, sampleRate);
	output->SetUINT32(MF_MT_AUDIO_BITS_PER_SAMPLE, 16);
	output->SetUINT32(MF_MT_AUDIO_BLOCK_ALIGNMENT, channels * 2u);
	output->SetUINT32(MF_MT_AUDIO_AVG_BYTES_PER_SECOND, sampleRate * channels * 2u);
	output->SetUINT32(MF_MT_ALL_SAMPLES_INDEPENDENT, TRUE);
	if (FAILED(reader->SetCurrentMediaType(MF_SOURCE_READER_FIRST_AUDIO_STREAM, nullptr, output)))
		goto done;
	outFormat->wFormatTag = WAVE_FORMAT_PCM;
	outFormat->nChannels = (WORD)channels;
	outFormat->nSamplesPerSec = sampleRate;
	outFormat->wBitsPerSample = 16;
	outFormat->nBlockAlign = (WORD)(channels * 2u);
	outFormat->nAvgBytesPerSec = sampleRate * outFormat->nBlockAlign;
	outFormat->cbSize = 0;
	*outReader = reader;
	reader = nullptr;
	ok = true;
done:
	if (output) output->Release();
	if (native) native->Release();
	if (reader) reader->Release();
	if (attrs) attrs->Release();
	return ok;
}

inline void ScalePcm16(std::vector<unsigned char>& bytes, int volume) {
	if (volume >= 100 || bytes.empty()) return;
	if (volume <= 0) {
		memset(bytes.data(), 0, bytes.size());
		return;
	}
	short* samples = (short*)bytes.data();
	const size_t count = bytes.size() / sizeof(short);
	for (size_t i = 0; i < count; ++i)
		samples[i] = (short)((int)samples[i] * volume / 100);
}

inline void ReleaseAudioBlocks(HWAVEOUT output, AudioBlock* blocks) {
	if (!output || !blocks) return;
	waveOutReset(output);
	for (int i = 0; i < kAudioBlockCount; ++i) {
		if (blocks[i].prepared) {
			waveOutUnprepareHeader(output, &blocks[i].header, sizeof(WAVEHDR));
			blocks[i].prepared = false;
		}
		blocks[i].header = {};
		blocks[i].bytes.clear();
	}
}
