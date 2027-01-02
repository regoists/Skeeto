"""Compile actual sample/latch/mixer routing helpers; no engine/audio simulation."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, compile_cpp
import subprocess
import tempfile
import unittest
from test_support.harness import ROOT, block
from skeeto_core_paths import locate


class SafeMusic(unittest.TestCase):
    def test_real_predicate_latch_and_mixer_boundaries(self):
        source = locate('skeeto_sound_volume_runtime.cpp').read_text(encoding='utf-8-sig')
        music = locate('skeeto_safe_music.cpp').read_text(encoding='utf-8-sig')
        extracted = '\n'.join(block(music, pattern) for pattern in [
            r'^static bool SafeMusicSampleMatches\(',
            r'^static bool SafeMusicRequestChapter\(',
            r'^void SafeMusicResetChapter\(',
            r'^void SafeMusicPaintPump\(',
            r'^int\* SafeMusicVolumePtr\(',
            r'^bool SafeMusicHookWanted\(',
            r'^bool SafeMusicReplaceStockSample\(',
            r'^void SafeMusicRequestTransition\(',
            r'^static void SafeMusicSelectedSave\(',
            r'^static void SafeMusicSelectedLoad\(',
            r'^static void SafeMusicSettingsReset\(',
        ])
        extracted = '#include "settings/skeeto_settings_fields.cpp"\n#include "test_support/settings_capture.h"\n' + extracted + '\n'
        extracted += block(music, r'^static const SkeetoSettingsField kSafeMusicFields\[\]') + ';\n'
        extracted += r'''
static void SafeMusicResetSettings() { SkeetoSettingsFieldsReset(kSafeMusicFields, (int)_countof(kSafeMusicFields)); SafeMusicSettingsReset(); }
static void SafeMusicSaveSettings(FILE* f) { WriteSettingFieldsForFixture(f, kSafeMusicFields, (int)_countof(kSafeMusicFields)); }
static bool SafeMusicLoadSetting(const char* line) {
    const char* eq = strchr(line, '=');
    if (!eq || eq <= line || (size_t)(eq - line) >= 64) return false;
    char key[64]{}; memcpy(key, line, (size_t)(eq - line));
    if (!strcmp(key, "safe_music_selected")) { SafeMusicSelectedLoad(key, eq + 1); return true; }
    int v = 0;
    for (const auto& f : kSafeMusicFields)
        if (f.key && !strcmp(f.key, key)) {
            if (sscanf(eq + 1, "%d", &v) != 1) return false;
            SkeetoSettingsFieldsLoad(kSafeMusicFields, (int)_countof(kSafeMusicFields), key, eq + 1, true);
            return true;
        }
    return false;
}
'''
        extracted += '\n' + block(source, r'^int\* AudioMixerPercentPtr\(')
        harness = r'''
#include <atomic>
#include <cstring>
#include <cstdio>
#include <windows.h>
#define _stricmp _stricmp
static std::atomic_bool g_safeMusicHookWanted{true}, g_safeMusicChapterClaimed{false};
static std::atomic_bool g_safeMusicRequestBusy{false};
static std::atomic_uint g_safeMusicChapterEpoch{1};
static bool ready = false;
static int calls = 0;
static bool SkeetoSafeMusicQueuePlay() { ++calls; return ready; }
static constexpr int kAudioMixerConVarCount = 21, kSoundVolumeSliderCount = 17;
static int g_optSfxVol = 51, g_safeMusicVolume = 100, g_safeMusicVolumeStep = 5, g_lastMusicVolume = 64, sliders[17]{};
static int* LastMusicVolumePtr() { return &g_lastMusicVolume; }
static int* SoundVolumePercentPtr(int i) { return i >= 0 && i < 17 ? &sliders[i] : nullptr; }
static bool g_optSafeMusic=false;
static bool g_safeMusicRandom=false, g_safeMusicPreviewPending=false, g_safeMusicConfigDirty=true;
static int configureCalls=0, modeReads=0, resets=0;
static char g_gameL4d2Dir[32]{}, g_safeMusicSelected[256]{};
static int g_safeMusicCatalog=0;
static std::atomic_bool g_paintConnected{true}, g_safeMusicEventPending{false}, g_soundStartHooked{true};
static std::atomic_bool g_paintLoading{false};
static DWORD testNow=10000;
#define GetTickCount() testNow
static bool SkeetoFeaturesOn() { return true; }
static const char* ReadMpGamemode() { ++modeReads; return "coop"; }
static void SkeetoSafeMusicCancel() { ++resets; }
static void SkeetoSafeMusicConfigure(const char*,bool,int,bool,const char*) { ++configureCalls; }
static bool SkeetoSafeMusicGetCatalog(int*) { return false; }
static void SkeetoSafeMusicResourcePump(bool) {}

'''
        fixture = r'''
int main() {
 if (!SafeMusicSampleMatches("@#music/safe/TheMonstersWithout.wav")) return 1;
 if (!SafeMusicSampleMatches("music\\safe\\themonsterswithout_l4d1.wav")) return 2;
 if (SafeMusicSampleMatches("music/safe/themonsterswithout_s.wav")) return 3;
 if (SafeMusicSampleMatches("xmusic/safe/themonsterswithout.wav")) return 4;
 if (SafeMusicSampleMatches("music/safe/themonsterswithout.wav.bad")) return 5;
 if (SafeMusicSampleMatches(nullptr)) return 6;
 if (SafeMusicRequestChapter() || g_safeMusicChapterClaimed) return 7;
 ready = true;
 if (!SafeMusicRequestChapter() || !g_safeMusicChapterClaimed) return 8;
 int before = calls;
 if (!SafeMusicRequestChapter() || calls != before) return 9;
 g_safeMusicHookWanted = false;
 if (SafeMusicRequestChapter()) return 10;
 if (AudioMixerPercentPtr(-1) || AudioMixerPercentPtr(0) || AudioMixerPercentPtr(21)) return 11;
 if (AudioMixerPercentPtr(1) != &sliders[0] || AudioMixerPercentPtr(17) != &sliders[16]) return 12;
 if (AudioMixerPercentPtr(18) != &g_optSfxVol || AudioMixerPercentPtr(19) != &g_safeMusicVolume) return 13;
 if (AudioMixerPercentPtr(20) != &g_lastMusicVolume) return 18;
 SafeMusicPaintPump(false, g_gameL4d2Dir, g_paintConnected, g_soundStartHooked);
 configureCalls=modeReads=0;
 testNow+=1000; SafeMusicPaintPump(false, g_gameL4d2Dir, g_paintConnected, g_soundStartHooked);
 if (configureCalls || modeReads) return 14;
 g_optSafeMusic=true; SafeMusicPaintPump(false, g_gameL4d2Dir, g_paintConnected, g_soundStartHooked);
 if (configureCalls!=1 || modeReads!=1 || !g_safeMusicHookWanted) return 15;
 g_optSafeMusic=false; SafeMusicPaintPump(false, g_gameL4d2Dir, g_paintConnected, g_soundStartHooked);
 if (configureCalls!=2 || resets!=1 || g_safeMusicHookWanted) return 16;
 configureCalls=modeReads=0;
 testNow+=1000; SafeMusicPaintPump(false, g_gameL4d2Dir, g_paintConnected, g_soundStartHooked);
 if (configureCalls || modeReads) return 17;
 g_optSafeMusic=true; testNow+=1000;
 SafeMusicPaintPump(false, g_gameL4d2Dir, g_paintConnected, g_soundStartHooked);
 if (!SafeMusicReplaceStockSample("music/safe/themonsterswithout.wav")) return 19;
 SafeMusicResetChapter();
 const int pendingCalls=calls;
 g_soundStartHooked=false;
 SafeMusicRequestTransition();
 SafeMusicPaintPump(false, g_gameL4d2Dir, g_paintConnected, g_soundStartHooked);
 if (calls!=pendingCalls) return 20;
 g_soundStartHooked=true;
 SafeMusicRequestTransition();
 SafeMusicPaintPump(false, g_gameL4d2Dir, g_paintConnected, g_soundStartHooked);
 if (calls!=pendingCalls+1) return 21;
 SafeMusicResetSettings();
 if (g_optSafeMusic || g_safeMusicVolume!=100 || g_safeMusicVolumeStep!=5 || g_safeMusicSelected[0]) return 22;
 if (!SafeMusicLoadSetting("safe_music_selected=subdirectory/track.mp3") || g_safeMusicSelected[0]) return 23;
 if (!SafeMusicLoadSetting("safe_music_selected=track with spaces.mp3\r\n")) return 24;
 if (!SafeMusicLoadSetting("safe_music_volume=35") || SafeMusicLoadSetting("safe_music_volume=bad")) return 25;
 FILE* ini=tmpfile();if(!ini)return 26;
 SafeMusicSaveSettings(ini); rewind(ini); SafeMusicResetSettings();
 char line[512];int keys=0;
 while(fgets(line,sizeof(line),ini)){if(!SafeMusicLoadSetting(line))return 27;++keys;}
 if(ferror(ini)||fclose(ini)||keys!=5||g_safeMusicVolume!=35||strcmp(g_safeMusicSelected,"track with spaces.mp3"))return 28;
 return 0;
}
'''
        with tempfile.TemporaryDirectory(prefix='skeeto-safe-') as directory:
            out = Path(directory); cpp = out / 'test.cpp'; exe = out / 'test.exe'
            cpp.write_text(harness + extracted + fixture, encoding='utf-8')
            compile_cpp([cpp], exe, flags=(*CPP17, "/W3"), includes=[locate('skeeto_settings_fields.h').parents[1]])
            result = subprocess.run([str(exe)], capture_output=True, text=True)
            self.assertEqual(result.returncode, 0, result.stdout + result.stderr)


if __name__ == '__main__': unittest.main()
