"""Exercise the HUD settings functions and the production save transaction."""

import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, CORE, compile_cpp, write_cpp, check_fixture
import re
import tempfile

import sys

from test_support.harness import ROOT, block

from skeeto_core_paths import locate

CORE = ROOT / "src/skeeto/core"
HARNESS = r'''
void Log(const char*, ...) {}
void RuntimeEvent(const char*, const char*) {}
static bool Save(SettingsFileSave& save) {
    SkeetoSettingsSnapshot snapshot;
    if (!SkeetoSettingsSaveAll(snapshot) || !save.Write(snapshot)) return false;
    return save.Commit();
}

static void Write(const char* path, const char* text) {
    FILE* f = fopen(path, "wb");
    assert(f && fputs(text, f) >= 0 && fclose(f) == 0);
}

static std::string Read(const char* path) {
    FILE* f = fopen(path, "rb");
    assert(f);
    std::string text;
    char part[128];
    while (const size_t count = fread(part, 1, sizeof(part), f))
        text.append(part, count);
    assert(!ferror(f) && fclose(f) == 0);
    return text;
}

static void Load(const char* path) {
    SkeetoSettingsResetAll();
    ElimHudSettingsLoadBegin();
    TankNoticeResetSettings();
    HudHideSettingsLoadBegin();
    CapHudSettingsLoadBegin();
    g_parrySoundSelected[0] = 0;
    unsigned memoryHudCurrentKeys = 0;
    SettingsFileRead settings;
    assert(settings.Open(path));
    while (char* line = settings.Next()) {
        if (settings.IsDuplicate()) continue;
        SkeetoSettingsLoadLine(line);
        // Exercise module parsers directly, including repeated calls for the same key.
HUD_DISPATCH
    }
    settings.Close();
    ClampMemoryHud();
    ClampSiPresenceHud();
    ClampVoiceHud();
    ElimHudSettingsLoadEnd();
    ClampTankNoticeHud();
    TankNoticeSettingsLoadEnd();
    HudHideFinishSettings();
    CapHudSettingsLoadEnd();
}

static void CheckReader() {
    const char* path = "reader settings.ini";
    SettingsFileRead settings;
    assert(!settings.Open("missing reader settings.ini"));
    Write(path, "# notes\r\n; notes\r\n\r\nKey=1\r\nkEy=0\r\n=empty\r\nraw");
    assert(settings.Open(path));
    assert(!strcmp(settings.Next(), "Key=1\n") && !settings.IsDuplicate());
    assert(!strcmp(settings.Next(), "kEy=0\n") && settings.IsDuplicate());
    assert(!strcmp(settings.Next(), "=empty\n") && !settings.IsDuplicate());
    assert(!strcmp(settings.Next(), "raw") && !settings.IsDuplicate());
    assert(!settings.Next() && settings.SkippedDuplicates());
    settings.Close();

    const std::string keyPrefix(39, 'a');
    std::string content = keyPrefix + "1=1\n" + keyPrefix + "2=0\n";
    for (int i = 1; i < 160; ++i) content += "k" + std::to_string(i) + "=1\n";
    content += "overflow=1\nOVERFLOW=0\nK159=0\n";
    content += std::string(195, 'b');
    Write(path, content.c_str());
    assert(settings.Open(path) && !settings.SkippedDuplicates());
    assert(settings.Next() && !settings.IsDuplicate());
    assert(settings.Next() && settings.IsDuplicate());
    for (int i = 1; i < 160; ++i) assert(settings.Next() && !settings.IsDuplicate());
    assert(settings.Next() && !settings.IsDuplicate());
    assert(settings.Next() && !settings.IsDuplicate());
    assert(settings.Next() && settings.IsDuplicate());
    assert(strlen(settings.Next()) == 195);
    assert(!settings.Next() && !settings.ReadFailed());
    settings.Close();
    assert(!settings.ReadFailed());

    Write(path, "chapter_stats_alpha=79\r\nchapter_stats_alpha=87\r\n");
    assert(settings.Open(path));
HOST_DISPATCH_LOOP
    assert(settings.SkippedDuplicates() && g_chapStatsSettings.style.alpha == 87);
    settings.Close();

    Write(path, "caphud=0\ncaphud=1\ncaphud_font=29\n");
    assert(settings.Open(path));
    SkeetoSettingsResetAll();
    CapHudSettingsLoadBegin();
    while (char* line = settings.Next()) {
        if (!settings.IsDuplicate()) SkeetoSettingsLoadLine(line);
    }
    CapHudSettingsLoadEnd();
    assert(settings.SkippedDuplicates() && !g_capHudSettings.enabled);
    assert(g_capHudSettings.layoutFont == 29);
}

// Drive the same operations as the menu. A save fixture must never mutate
// the read-only publication, including when configuring an inactive suite.
static void SelectSuite(HudSuite suite) {
    if (suite != g_hudSuites.active)
        HudSuiteToggle(suite == HudSuite::Off ? g_hudSuites.active : suite, HudPartMaster);
}
static int Parts(HudSuite suite) { return g_hudSuites.profiles[int(suite)].mask; }
static void SetParts(HudSuite suite, int mask) {
    int changed = Parts(suite) ^ mask;
    for (int part = 0; part <= HudPartWorldInteraction; ++part)
        if (changed & (1 << part)) HudSuiteToggle(suite, HudSuitePart(part));
    assert(Parts(suite) == mask);
}
static void SetSwitch(HudSuite suite, HudSuitePart part, bool value) {
    if (g_hudSuites.Selected(suite, part) != value) HudSuiteToggle(suite, part);
}
static void CheckValues() {
    const auto& cap = g_capHudSettings;
    assert(!cap.enabled && !cap.absolute && cap.align == 4 && cap.offsetX == -25 && cap.offsetY == 90);
    assert(cap.font == 32 && cap.scale == 125 && cap.layoutFont == 18);
    assert(cap.colors[0] == 5 && cap.colors[1] == 0 && cap.colors[2] == 10 && cap.colors[3] == 0);
    const auto& chapter = g_chapStatsSettings;
    assert(chapter.enabled && !chapter.resScale && chapter.maxRows == 12);
    assert(chapter.scale == 50 && chapter.layout == 1 && chapter.pageSec == 8);
    assert(!chapter.damage && chapter.scoreHudAbs && chapter.scoreHudOffX == -35);
    assert(chapter.style.alpha == 100 && chapter.style.cr == 255);
    assert(chapter.style.cg == 1 && chapter.style.cb == 0 && !chapter.style.zebra);
    assert(chapter.style.theme == PanelTheme::Tsuki && !chapter.style.motion);
    const auto& stock = HudHideOptions();
    assert(stock.master && !stock.team && stock.weapon && !stock.pickup);
    assert(!stock.progress && !stock.tips && stock.script);
    assert(!g_memoryHud.enabled && g_memoryHud.x == 19 && g_memoryHud.font == 72);
    assert(g_memoryHud.style == 1 && g_memoryHud.info == 1 && g_memoryHud.scale == 50);
    assert(g_hudSuites.active==HudSuite::Signal && Parts(HudSuite::Signal) ==
        (65 | (1 << HudPartAnnouncement) | (1 << HudPartReticle) | (1 << HudPartVoice)
         | (1 << HudPartInteraction) | (1 << HudPartWorldInteraction)));
    assert(HudPositionStep(false) == 5 && HudPositionStep(true) == 32 && HudPositionStep(true, 8) == 8);
    assert(g_bossPresence.tank && !g_bossPresence.witch && g_bossPresence.y == 220);
    assert(!g_siPresenceHud.total && !g_siPresenceHud.smoker && !g_siPresenceHud.common && g_siPresenceHud.align == 5);
    assert(g_siPresenceHud.x == -400 && g_siPresenceHud.y == 86);
    assert(!g_voiceHud.enabled && g_voiceHud.absolute && g_voiceHud.x == 7680);
    assert(g_voiceHud.y == 0 && g_voiceHud.font == 10 && g_voiceHud.scale == 200);
    assert(!strcmp(g_parrySoundSelected, "skeeto/parry/wood hit.wav"));
    assert(g_optTankSpawnNotice && g_optHordeNotice);
    assert(g_tankNoticeHudAlign == 5 && g_tankNoticeHudOffY == 87);
    assert(g_tankNoticeHudScale == 200 && g_tankNoticeHudFont == 26 && g_tankNoticeHudLayoutFont == 28);
}

// Physical lines: a BOM only at byte zero, and one record per line at any length.
static void CheckPhysicalLines() {
    const char* path = "physical lines.ini";
    const std::string bom = "\xEF\xBB\xBF";
    auto records = [path](const std::string& content) {
        Write(path, content.c_str());
        SettingsFileRead settings;
        assert(settings.Open(path));
        std::string seen;
        while (const char* line = settings.Next()) seen += std::string("[") + line + "]";
        assert(!settings.ReadFailed());
        return seen;
    };
    Load((Write(path, (bom + "hud_nudge_step=6\r\n").c_str()), path));
    assert(HudPositionStep(false) == 6);
    for (int padding : {185, 186, 190, 2000}) {
        Write(path, ("note=" + std::string(padding, 'a') + "hud_nudge_step=6\n").c_str());
        Load(path);
        assert(HudPositionStep(false) == 1);
    }
    assert(records("").empty());
    assert(records(bom).empty());
    assert(records(bom + "# note\n; n\n  // n\nk=1\n") == "[k=1\n]");
    assert(records("k=1\n" + bom + "k2=2\n") == "[k=1\n][" + bom + "k2=2\n]");
    assert(records("k=a=b\r\n  x=2 \nlast=3") == "[k=a=b\n][  x=2 \n][last=3]");
    for (int length : {190, 191, 192, 193, 400, 1023}) {
        const std::string line = "k=" + std::string(length - 2, 'v');
        assert(records(line + "\nz=1\n") == "[" + line + "\n][z=1\n]");
        assert(records(line) == "[" + line + "]");
    }
    for (int length : {1024, 1025, 5000}) {
        const std::string line = "k=" + std::string(length - 2, 'v');
        assert(records(line + "hud_nudge_step=6\nz=1\n") == "[z=1\n]");
        assert(records("#" + line + "\nz=1\n") == "[z=1\n]");
    }
    // An overlong key is rejected whole; its 127-byte prefix never dispatches.
    static std::string dispatched;
    assert(SkeetoSettingsRegister({"physical_probe", nullptr, [](const char* key, const char*) {
        if (!strncmp(key, "probe", 5)) dispatched += std::string("[") + key + "]";
    }, nullptr, nullptr, 0, false, [](void* ctx, SkeetoSettingsVisitFn visit) { visit(ctx, "probe_ok"); }}));
    SkeetoSettingsLoadLine(("probe" + std::string(200, 'p') + "=1").c_str());
    assert(dispatched.empty());
    SkeetoSettingsLoadLine("probe_ok=1");
    assert(dispatched == "[probe_ok]");
    // The longest writer-produced value survives load and save.
    const std::string track(255, 't');
    assert(records("safe_music_selected=" + track + "\n") == "[safe_music_selected=" + track + "\n]");
    // A BOM in front of a note must not hide it from the saver.
    Write(path, (bom + "# first note\nhud_nudge_step=2\n").c_str());
    Load(path);
    {
        SettingsFileSave writer(path);
        assert(writer.Stream() && Save(writer));
    }
    assert(Read(path).find("# first note\r\n") == 0 || Read(path).find("# first note\r\n") != std::string::npos);
    assert(Read(path).find(bom) == std::string::npos);
    Load(path);
    assert(HudPositionStep(false) == 2);
}

int main() {
    CheckReader();
    const char* path = "skeeto_setting.ini";
    const char* pending = "skeeto_setting.ini.tmp";
    Write(path, "");
    Load(path);
    assert(!TankRockPathEnabled());
    assert(g_hudSuites.active==HudSuite::Off);
    for (int id=1; id<int(HudSuite::Count); ++id) {
        const auto suite=HudSuite(id);
        assert(Parts(suite)==kHudSuitePartsDefault);
        assert(g_hudSuites.Selected(suite, HudPartSiCount) &&
           g_hudSuites.Selected(suite, HudPartMission));
    }
    // Missing keys inherit the common defaults. Never overwrite saved opt-outs.
    Write(path, "hud_mw4=1\nhud_mw4_parts=0\nhud_mw4_interaction=0\nhud_mw4_mission=0\n"
                "hud_bf6_crosshair=0\nhud_bf6_world_interaction=0\nhud_bf6_si_count=0\n");
    Load(path);
    assert(g_hudSuites.active==HudSuite::Mw4 && !HudSuiteMissionOn() && HudSuiteSiCountOn());
    assert(!HudSuitePartEnabled(HudPartInteraction) && !HudSuitePartEnabled(HudPartAmmo));
    assert(HudSuitePartEnabled(HudPartReticle) && HudSuitePartEnabled(HudPartWorldInteraction));
    assert(Parts(HudSuite::Bf6)==(kHudSuitePartsDefault & ~((1<<HudPartReticle)|(1<<HudPartWorldInteraction))));
    assert(!g_hudSuites.Selected(HudSuite::Bf6, HudPartSiCount) &&
           g_hudSuites.Selected(HudSuite::Bf6, HudPartMission));
    assert(!g_memoryHud.texture && !g_elimHud.texture);
    assert(!g_speedTexture && !g_timerTexture);
    Write(path, "memory_hud_texture=1\r\nelim_texture=1\r\nspeed_texture=1\r\ntimer_texture=1\r\n");
    Load(path);
    assert(g_memoryHud.texture && g_elimHud.texture);
    assert(g_speedTexture && g_timerTexture);
    {
        SettingsFileSave writer(path);
        assert(writer.Stream() && Save(writer));
        const auto saved = Read(path);
        assert(saved.find("memory_hud_texture=1\r\n") != std::string::npos);
        assert(saved.find("elim_texture=1\r\n") != std::string::npos);
        assert(saved.find("speed_texture=1\r\n") != std::string::npos);
        assert(saved.find("timer_texture=1\r\n") != std::string::npos);
    }
    Write(path, "");
    Load(path);
    assert(!g_memoryHud.texture && !g_elimHud.texture);
    assert(!g_speedTexture && !g_timerTexture);
    for (bool enabled : {true, false}) {
        const int parts = enabled ? (1 << HudPartAnnouncement) : (1 << HudPartFeed);
        SetParts(HudSuite::Signal, parts);
        SelectSuite(enabled ? HudSuite::DeadPrint : HudSuite::Orbit);
        SetParts(HudSuite::Orbit, 42);
        SetParts(HudSuite::Koi, 67);
        SetParts(HudSuite::DeadPrint, kHudSuitePartsAll ^ parts);
        SkeetoSettingsLoadLine(enabled ? "si_presence_hud_common=1" : "si_presence_hud_common=0");
        TankRockPathSetEnabled(enabled);
        SettingsFileSave writer(path);
        assert(writer.Stream() && Save(writer));
        const char* expected = enabled ? "world_tank_rock_path=1\r\n" : "world_tank_rock_path=0\r\n";
        assert(Read(path).find(expected) != std::string::npos);
        // Simulate the next process starting at the opposite value before loading.
        TankRockPathSetEnabled(!enabled);
        Load(path);
        assert(TankRockPathEnabled() == enabled);
        assert(g_hudSuites.active == (enabled ? HudSuite::DeadPrint : HudSuite::Orbit) && Parts(HudSuite::Koi) == 67 && Parts(HudSuite::Orbit) == 42 && Parts(HudSuite::DeadPrint) == (kHudSuitePartsAll ^ parts));
        assert(Parts(HudSuite::Signal) == parts && g_siPresenceHud.common == enabled);
    }
    SelectSuite(HudSuite::Koi);
    {
        SettingsFileSave writer(path);
        assert(writer.Stream() && Save(writer));
    }
    SelectSuite(HudSuite::Off);
    SetParts(HudSuite::Koi, 0);
    Load(path);
    assert(g_hudSuites.active == HudSuite::Koi && Parts(HudSuite::Koi) == 67 && Parts(HudSuite::Orbit) == 42);
    // A suite can be configured while another is active. Each flag must survive
    // reload without changing another suite or the separate SIGNAL announcement.
    const HudSuite suites[]={HudSuite::Signal,HudSuite::DeadPrint,HudSuite::Orbit,HudSuite::Koi,
        HudSuite::Vesper,HudSuite::Soda,HudSuite::Relay,HudSuite::Regalia,HudSuite::Rush,HudSuite::Bloom,
        HudSuite::Mw4,HudSuite::Bf6};
    static_assert(_countof(suites)+1==int(HudSuite::Count));
    constexpr int separate=(1<<HudPartSelfOnly)|(1<<HudPartReticle)|(1<<HudPartVoice)
        |(1<<HudPartInteraction)|(1<<HudPartWorldInteraction);
    for (auto suite : suites) SetParts(suite, Parts(suite) & kHudSuitePartsAll);
    for (auto suite : suites) {
        SelectSuite(suite);
        SetParts(suite, Parts(suite) | separate);
        SettingsFileSave writer(path);
        assert(writer.Stream() && Save(writer));
        SetParts(suite, 0);
        SelectSuite(HudSuite::Off);
        Load(path);
        assert(g_hudSuites.active==suite);
        for (auto other : suites)
            assert((Parts(other) & separate) == (other==suite ? separate : 0));
        SetParts(suite, Parts(suite) & ~separate);
    }
    SetSwitch(HudSuite::Signal, HudPartSiCount, false);
    SetSwitch(HudSuite::Koi, HudPartMission, false);
    {
        SettingsFileSave writer(path);
        assert(writer.Stream() && Save(writer));
    }
    SetSwitch(HudSuite::Signal, HudPartSiCount, true);
    SetSwitch(HudSuite::Koi, HudPartMission, true);
    Load(path);
    assert(!g_hudSuites.Selected(HudSuite::Signal, HudPartSiCount) &&
           g_hudSuites.Selected(HudSuite::Signal, HudPartMission) &&
           g_hudSuites.Selected(HudSuite::DeadPrint, HudPartSiCount) &&
           !g_hudSuites.Selected(HudSuite::Koi, HudPartMission) &&
           g_hudSuites.Selected(HudSuite::Orbit, HudPartMission));
    SetSwitch(HudSuite::Signal, HudPartSiCount, true);
    SetSwitch(HudSuite::Koi, HudPartMission, true);
    // Old files omit the crosshair key. The parent still owns visibility.
    Write(path, "hud_orbit=1\nhud_orbit_parts=0\nhud_signal_crosshair=0\nhud_signal_parts=127\n");
    Load(path);
    assert(HudSuitePartEnabled(HudPartReticle) && !HudSuitePartEnabled(HudPartAmmo));
    assert(g_hudSuites.Selected(HudSuite::Signal, HudPartSiCount) &&
           g_hudSuites.Selected(HudSuite::Signal, HudPartMission) &&
           g_hudSuites.Selected(HudSuite::Koi, HudPartSiCount) &&
           g_hudSuites.Selected(HudSuite::Koi, HudPartMission));
    SelectSuite(HudSuite::Signal);
    assert(!HudSuitePartEnabled(HudPartReticle) && HudSuitePartEnabled(HudPartAmmo));
    SelectSuite(HudSuite::Off);
    assert(!HudSuitePartEnabled(HudPartReticle) && !HudSuitePartEnabled(HudPartAmmo));
    Write(path, "");
    TankRockPathSetEnabled(true);
    Load(path);
    assert(!TankRockPathEnabled());
    assert(HudPositionStep(false) == 1);
    assert(!g_bossPresence.tank && !g_bossPresence.witch && g_bossPresence.y == 182);
    assert(!g_memoryHud.enabled && !g_siPresenceHud.total && !g_siPresenceHud.smoker && !g_siPresenceHud.common && !g_voiceHud.enabled);
    assert(g_memoryHud.x == 24 && g_siPresenceHud.y == 86 && g_voiceHud.font == 16);
    Write(path, "elim=1\nelim_mode=9\nelim_compact=1\nelim_font=28\n");
    Load(path);
    assert(ElimHudSettingsNeedsSaveRewrite() && g_elimHud.enabled && g_elimHud.mode == 3);
    assert(g_elimHud.font == 22 && g_elimHud.layoutFont == 22 && g_elimHud.show == kElimShowCompact);
    Write(path, "elim_show=31\nelim_font=37\nelim_layout_font=12\nelim_scale=103\n");
    Load(path);
    assert(!ElimHudSettingsNeedsSaveRewrite() && !g_elimHud.enabled && g_elimHud.show == kElimShowAll);
    assert(g_elimHud.font == 37 && g_elimHud.layoutFont == 12 && g_elimHud.scale == 105);
    // No-file startup returns after reset without running any load finalizers.
    SkeetoSettingsLoadLine("memory_hud_font=72");
    ClampMemoryHud();
    assert(g_memoryHud.font == 72);
    SkeetoSettingsLoadLine("voice_hud_abs=1");
    SkeetoSettingsLoadLine("voice_hud_align=1");
    SkeetoSettingsLoadLine("voice_hud_offset_x=192");
    SkeetoSettingsLoadLine("voice_hud_offset_y=385");
    ClampVoiceHud();
    assert(g_voiceHud.absolute && g_voiceHud.align == 1 && g_voiceHud.x == 192 && g_voiceHud.y == 385);
    const int clears = voiceClears;
    VoiceHudApplyEdit(VoiceHudEdit::Toggle, 0);
    VoiceHudApplyEdit(VoiceHudEdit::AdjustScale, 1);
    VoiceHudApplyEdit(VoiceHudEdit::AdjustFont, -1);
    VoiceHudApplyEdit(VoiceHudEdit::ResetPosition, 0);
    assert(!g_voiceHud.absolute && g_voiceHud.align == 4 && g_voiceHud.x == 0 && g_voiceHud.y == 0);
    assert(g_voiceHud.enabled && g_voiceHud.font == 14 && g_voiceHud.scale == 105 && voiceClears == clears);
    VoiceHudApplyEdit(VoiceHudEdit::Toggle, 0);
    assert(!g_voiceHud.enabled && voiceClears == clears + 1);
    VoiceHudApplyEdit(VoiceHudEdit::Toggle, 0);
    SkeetoSettingsResetAll();
    assert(!g_voiceHud.enabled && g_voiceHud.font == 16 && g_voiceHud.scale == 100 && voiceClears == clears + 2);
    assert(g_memoryHud.font == 18 && g_memoryHud.scale == 100);
    assert(g_elimHud.font == 22 && g_elimHud.layoutFont == 22 && g_elimHud.scale == 100);
    assert(!PresenceHudEnabled() && g_siPresenceHud.font == 18 && g_bossPresence.font == 18);
    SkeetoSettingsLoadLine("si_presence_hud_boss_tank=1");
    assert(PresenceHudEnabled() && !g_siPresenceHud.total);
    SkeetoSettingsLoadLine("si_presence_hud_boss_tank=0");
    SkeetoSettingsLoadLine("si_presence_hud_common=1");
    assert(PresenceHudEnabled() && !g_bossPresence.tank);
    BossPresenceHudApplyEdit(BossPresenceEdit::Scale, 1);
    SiPresenceHudApplyEdit(SiPresenceHudEdit::AdjustFont, -1);
    assert(g_bossPresence.scale == 105 && g_bossPresence.font == 18);
    assert(g_siPresenceHud.scale == 100 && g_siPresenceHud.font == 16);
    SkeetoSettingsLoadLine("si_presence_hud_boss_absolute=1");
    SkeetoSettingsLoadLine("si_presence_hud_boss_x=940");
    SiPresenceHudApplyEdit(SiPresenceHudEdit::ResetPosition, 0);
    assert(g_bossPresence.absolute && g_bossPresence.x == 940);
    BossPresenceHudApplyEdit(BossPresenceEdit::Reset, 0);
    assert(!g_bossPresence.absolute && g_bossPresence.x == 0 && g_bossPresence.y == 182);
    assert(g_bossPresence.scale == 105 && g_siPresenceHud.font == 16 && presenceResets == 0);
    SiPresenceHudApplyEdit(SiPresenceHudEdit::ToggleCommon, 0);
    assert(!PresenceHudEnabled() && presenceResets == 1);

    assert(!g_capHudSettings.enabled && g_capHudSettings.offsetY == 72 && g_capHudSettings.layoutFont == 20);
    Write(path, "caphud=0\nCAPHUD=1\ncaphud_font=29\n");
    Load(path);
    assert(!g_capHudSettings.enabled && g_capHudSettings.layoutFont == 29);

    Write(path, "");
    Load(path);
    assert(!g_optTankSpawnNotice && !g_optHordeNotice);
    assert(g_tankNoticeHudScale == 100 && g_tankNoticeHudLayoutFont == 22);
    assert(!HudSuiteEnabled() && Parts(HudSuite::Signal) == kHudSuitePartsDefault);
    assert(Parts(HudSuite::Koi) == kHudSuitePartsDefault && Parts(HudSuite::Orbit) == kHudSuitePartsDefault && Parts(HudSuite::DeadPrint) == kHudSuitePartsDefault);
    assert(g_hudSuites.Selected(HudSuite::Signal, HudPartSiCount) &&
           g_hudSuites.Selected(HudSuite::Signal, HudPartMission) &&
           g_hudSuites.Selected(HudSuite::DeadPrint, HudPartSiCount) &&
           g_hudSuites.Selected(HudSuite::DeadPrint, HudPartMission));
    assert(g_hudSuites.Selected(HudSuite::Orbit, HudPartSiCount) &&
           g_hudSuites.Selected(HudSuite::Orbit, HudPartMission) &&
           g_hudSuites.Selected(HudSuite::Koi, HudPartSiCount) &&
           g_hudSuites.Selected(HudSuite::Koi, HudPartMission));
    assert(!HudHideOptions().master && !HudHideOptions().script);
    assert(!g_chapStatsSettings.enabled && g_chapStatsSettings.resScale);
    assert(g_chapStatsSettings.maxRows == 8 && g_chapStatsSettings.style.alpha == 91);
    assert(g_chapStatsSettings.style.theme == PanelTheme::Beat && g_chapStatsSettings.style.motion);
    Write(path, "hud_hide=1\nhud_hide_script=1\n");
    Load(path);
    assert(HudHideOptions().master && HudHideOptions().team && HudHideOptions().weapon);
    assert(HudHideOptions().pickup && HudHideOptions().script);
    assert(!HudHideOptions().progress && !HudHideOptions().tips);

    Write(path, "tanknoticehud_scale=115\ntanknoticehud_font=29\n");
    Load(path);
    assert(g_tankNoticeHudScale == 115 && g_tankNoticeHudLayoutFont == 29);
    Write(path, "");
    Load(path);
    assert(g_tankNoticeHudScale == 115 && g_tankNoticeHudLayoutFont == 22);

    Write(path, "caphud=0\ncaphud_align=4\ncaphud_offset_x=-25\ncaphud_offset_y=90\n"
        "caphud_font=32\ncaphud_scale=125\ncaphud_layout_font=18\ncaphud_color_hunter=5\n"
        "caphud_color_jockey=-1\ncaphud_color_smoker=10\ncaphud_color_charger=999\n"
        "MEMORY_HUD=1\r\nVOICE_HUD=1\nSI_PRESENCE_HUD_SMOKER=1\n"
        "memory_hud=0\nl4n_usage_hud_offset_x=81\nmemory_hud_offset_x=19\n"
        "l4n_usage_hud_offset_x=57\nl4n_usage_hud_info=0\n"
        "memory_hud_font=999\nmemory_hud_scale=1\nmemory_hud_style=-7\n"
        "hud_signal=1\r\nhud_signal_parts=321\nhud_nudge_step=5\n"
        "si_presence_hud_boss_tank=1\nsi_presence_hud_boss_y=220\n"
        "si_presence_hud_total=0\nsi_presence_hud_total=1\nsi_presence_hud_total=invalid\n"
        "si_presence_hud_common=0\nsi_presence_hud_align=7\nsi_presence_hud_offset_x=-500\n"
        "voice_hud=1\nvoice_hud=0\nVOICE_HUD=1\nvoice_hud_abs=1\n"
        "voice_hud_offset_x=9000\nvoice_hud_offset_y=-10\nvoice_hud_scale=205\nvoice_hud_font=1\n"
        "hud_hide=1\nhud_hide_team=0\nhud_hide_wep=1\nhud_hide_wep=bad\n"
        "HUD_HIDE_PICKUP=1\nhud_hide_script=1\n"
        "TANK_SPAWN_NOTICE=1\nhorde_notice=1\nhorde_notice=0\n"
        "tanknoticehud_align=9\ntanknoticehud_offset_y=87\ntanknoticehud_scale=205\n"
        "tanknoticehud_font=26\nTANKNOTICEHUD_FONT=40\n"
        "tanknoticehud_layout_font=28\ntanknoticehud_layout_font=30\ntanknoticehud_layout_font=invalid\n"
        "chapter_stats=1\nchapter_stats=0\nCHAPTER_STATS=1\nchapter_stats=bad\n"
        "chapter_stats_rows=9\nchapter_stats_scale=1\nchapter_stats_res_scale=0\n"
        "chapter_stats_layout=9\nchapter_stats_page_sec=200\nchapter_stats_page_dmg=0\n"
        "chapter_stats_score_hud_abs=1\nchapter_stats_score_hud_offset_x=-35\n"
        "chapter_stats_alpha=200\nchapter_stats_alpha=87\nchapter_stats_style_bg_rgb=280,1,-2\n"
        "chapter_stats_style_zebra=0\nchapter_stats_style_theme=3\nchapter_stats_style_motion=0\n"
        "# kept note\n ; another note\n // slash note\nremoved_assignment=1\nMEMORY_HUD=1\nscript_parry_sound=skeeto/parry/wood hit.wav");
    Load(path);
    CheckValues();

    Write("skeeto_setting.ini.before-key-cleanup.bak", "stale");
    SettingsFileSave writer(path);
    assert(writer.Stream() && Save(writer));
    assert(GetFileAttributesA(pending) == INVALID_FILE_ATTRIBUTES);
    const std::string saved = Read(path);
    assert(GetFileAttributesA("skeeto_setting.ini.before-key-cleanup.bak") == INVALID_FILE_ATTRIBUTES);
    assert(saved.find("# kept note\r\n ; another note\r\n // slash note\r\n") != std::string::npos);
    assert(saved.find("removed_assignment=") == std::string::npos);
    assert(saved.find("memory_hud_offset_x=19\r\n") != std::string::npos);
    assert(saved.find("l4n_usage_hud") == std::string::npos);
    assert(saved.find("voice_hud=0\r\n") != std::string::npos);
    for (const char* key : {"hud_hide=", "hud_hide_team=", "hud_hide_wep=", "hud_hide_pickup=",
                            "hud_hide_progress=", "hud_hide_tips=", "hud_hide_script=",
                            "tank_spawn_notice=", "horde_notice=", "tanknoticehud_abs=",
                            "tanknoticehud_align=", "tanknoticehud_offset_x=", "tanknoticehud_offset_y=",
                            "tanknoticehud_font=", "tanknoticehud_scale=", "tanknoticehud_layout_font=",
                            "caphud_font=", "caphud_scale=", "caphud_layout_font=", "chapter_stats=", "chapter_stats_alpha=", "chapter_stats_style_bg_rgb="}) {
        size_t first = saved.find(key);
        assert(first != std::string::npos && saved.find(key, first + 1) == std::string::npos);
    }
    Load(path);
    CheckValues();

    // A stream opened read-only reports a genuine CRT write error.
    {
        SettingsFileSave failing(path);
        FILE* stream = failing.Stream();
        assert(stream && freopen(pending, "rb", stream) == stream);
        assert(fputs("fail", stream) == EOF && ferror(stream));
        assert(!Save(failing));
    }
    assert(Read(path) == saved && GetFileAttributesA(pending) == INVALID_FILE_ATTRIBUTES);

    HANDLE locked = CreateFileA(path, GENERIC_READ, FILE_SHARE_READ, nullptr,
        OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(locked != INVALID_HANDLE_VALUE);
    {
        SettingsFileSave blocked(path);
        assert(blocked.Stream() && !Save(blocked));
    }
    assert(CloseHandle(locked));
    assert(Read(path) == saved && GetFileAttributesA(pending) == INVALID_FILE_ATTRIBUTES);

    {
        SettingsFileSave abandoned(path);
        assert(abandoned.Stream() && fputs("partial", abandoned.Stream()) >= 0);
    }
    assert(Read(path) == saved && GetFileAttributesA(pending) == INVALID_FILE_ATTRIBUTES);

    HANDLE unreadable = CreateFileA(path, GENERIC_READ, 0, nullptr, OPEN_EXISTING,
        FILE_ATTRIBUTE_NORMAL, nullptr);
    assert(unreadable != INVALID_HANDLE_VALUE);
    SettingsFileSave cannotRead(path);
    assert(!cannotRead.Stream());
    assert(CloseHandle(unreadable));
    assert(Read(path) == saved && GetFileAttributesA(pending) == INVALID_FILE_ATTRIBUTES);

    // Bad registration must preserve the original file on the next attempted save.
    CheckPhysicalLines();

    assert(!SkeetoSettingsFirstRegistrationFailure().reason);
    assert(!SkeetoSettingsRegister({"MEMORY_HUD", [](SkeetoSettingsSnapshot&) {}, nullptr}));
    assert(!strcmp(SkeetoSettingsFirstRegistrationFailure().reason, "duplicate name"));
    {
        SettingsFileSave incomplete(path);
        assert(incomplete.Stream() && !Save(incomplete));
    }
    assert(Read(path) == saved && GetFileAttributesA(pending) == INVALID_FILE_ATTRIBUTES);
}
'''


def main():
    session = locate("skeeto_settings_session.cpp").read_text(encoding="utf-8-sig")
    stock = locate("skeeto_stock_hud.cpp").read_text(encoding="utf-8")
    stock_settings = "static bool g_hudHideLoadHadParts = false;\n"
    stock_functions = ["HudHideOptions", "HudHideSettingsLoadBegin"]
    stock_settings += "\n".join(block(stock, rf"^(?:const StockHudOptions&|void) {name}\([^\n]*\) \{{")
                                for name in stock_functions)
    stock_tail = stock[stock.index("void HudHideFinishSettings()"):stock.index("void HudHideToggle")]
    stock_settings += "\n" + stock_tail
    tank = locate("skeeto_tank_notice_hud.cpp").read_text(encoding="utf-8")
    voice = locate("skeeto_voice_hud.cpp").read_text(encoding="utf-8-sig")
    script = locate("skeeto_script_extras.cpp").read_text(encoding="utf-8-sig")
    voice_settings = voice[voice.index("static VoiceHudSettings voiceHud"):voice.index("static SurfOwnedHudFont voiceHudFontSlot")]
    tank_defs = re.findall(
        r"^static (?:bool|int) g_(?:optTankSpawnNotice|optHordeNotice|tankNoticeHud\w+|tankNoticeHadLayoutFont) = [^\n]+",
        tank, re.M)
    tank_functions = ["ClampTankNoticeHud", "TankNoticeHudResetPos", "TankNoticeResetSettings", "TankNoticeResetFlashes",
                      "TankNoticeFinishSettings", "TankNoticeSettingsLoadEnd"]
    tank_settings = "\n".join(block(tank, rf"^(?:void|bool) {name}\([^\n]*\) \{{")
                               for name in tank_functions)
    tank_settings += "\n" + tank[tank.index("static const SkeetoSettingsField kTankNoticeHudFields[]"):]
    script_settings = script[script.index("static void ParrySoundSave("):]
    script_parry_defs = re.findall(
        r"^static (?:char|bool) g_parrySound(?:Selected|Scanned)\b[^\n]+", script, re.M)
    assert len(script_parry_defs) == 2
    script_parry_state = "\n".join(script_parry_defs)
    script_defs = "".join(f"static {line}\n" for line in re.findall(
        r"^(?:bool|int) g_(?:opt\w+|parryFlashDurationTenths) = [^\n]+", script, re.M))
    save = block(session, r"^void SaveSettings\(\) \{")
    load = block(session, r"^void LoadSettings\(\) \{")
    assert "VoiceHudLoadSetting(" not in load and "HudHideLoadSetting(" not in load
    assert load.index("SkeetoSettingsLoadLine(line);") < load.index("settings.IsDuplicate();")
    assert "SkeetoSettingsResetAll();" in load
    assert not any("TankNoticeLoadLayoutSetting(" in line for line in load.splitlines())
    assert not any("TabBoardLoadSetting(" in line for line in load.splitlines())
    calls = ""
    assert "HudHideSaveSettings(f);" not in session
    assert "ChapStatsSaveSettings(f);" not in session
    assert not re.search(r"^\s*CapHudSave\w+\(f\);", session, re.M)
    assert save.index("QueueSettingsSave(") < save.index("CancelDeferredSettingsSave(")
    assert "SettingsFile" not in save and "CommitSettingsSnapshot" not in save
    for key in ("elim_mode", "speed", "client_gunfire_volume", "client_silent_si"):
        assert f'"{key}=' not in save
    body = HARNESS
    host_loop = block(load, r"^\twhile \(char\* line = settings.Next\(\)\) \{")
    body = body.replace("HOST_DISPATCH_LOOP", host_loop).replace("HUD_DISPATCH", calls)
    memory = locate("skeeto_memory_hud.cpp").read_text(encoding="utf-8-sig")
    memory_settings = memory[memory.index("static MemoryHudSettings memoryHud"):memory.index("static SurfOwnedHudFont memoryHudFontSlot")]
    presence = locate("skeeto_si_presence_hud.cpp").read_text(encoding="utf-8-sig")
    presence_settings = presence[presence.index("static SiPresenceHudSettings siPresenceHud"):presence.index("static SurfOwnedHudFont siPresenceHudFontSlot")]
    source = "\n".join((
        '#include <cassert>\n#include <cstring>\n#include <string>',
        '#include "hud/shared/skeeto_hud_layout.h"',
        '#include "bus/helpers/skeeto_surf_helpers.h"\n#include "hud/satellite/skeeto_si_presence_hud.h"',
        '#include "settings/skeeto_settings_registry.h"\n#include "hud/satellite/skeeto_stock_hud.h"',
        '#include "settings/skeeto_chapstats_settings.h"\n#include "hud/world/skeeto_tank_rock_path.h"',
        '#include "settings/skeeto_settings_file_save.h"\n#include "settings/skeeto_cap_hud_settings.h"\n#include "settings/skeeto_settings_file_read.h"\n#include "settings/skeeto_elim_hud_settings.h"',
        '#include "settings/skeeto_hud_gate_settings.h"',
        '#include "settings/skeeto_hud_visibility.h"',
        '#include "hud/satellite/skeeto_memory_hud.h"\n#include <algorithm>', memory_settings, presence_settings,
        '#include "shared/skeeto_bounded_step.h"',
        'void ElimPersistOnHudToggle(bool, int) { assert(false); }',
        'void ElimPersistOnModeChange(int, int, bool) { assert(false); }',
        'void AttackClearUnusedTrackers() { assert(false); }',
        'void HudStatusInvalidateFont() { assert(false); }',
        'void ClientDmgNumInvalidateFonts() { assert(false); }',
        'static int presenceResets; void SiPresenceHudRequestReset() { ++presenceResets; }',
        block(presence, r"^void SiPresenceHudApplyEdit\("),
        block(presence, r"^void BossPresenceHudApplyEdit\("),
        'bool SurfGetScreenSize(int*, int*) { assert(false); return false; }',
        "static StockHudOptions g_stockHud{};", stock_settings,
        '#include "hud/satellite/skeeto_voice_hud.h"', voice_settings,
        'static int voiceClears; void VoiceHudClear() { ++voiceClears; }',
        block(voice, r"^void VoiceHudApplyEdit\("),
        '#include "clientux/system/skeeto_audio_modes.h"', 'void GunFeelStart() { assert(false); }', 'void GunFeelStop() { assert(false); }',
        script_defs, script_parry_state, "static DWORD g_tankNoticeFlashUntil, g_tankNoticeFlashT0, g_hordeNoticeFlashUntil, g_hordeNoticeFlashT0;",
        "\n".join(tank_defs), tank_settings, script_settings, body,
    ))
    with tempfile.TemporaryDirectory(prefix="skeeto-hud-settings-") as temp:
        work = Path(temp)
        cpp = write_cpp(work / "fixture.cpp", source)
        exe = work / "fixture.exe"
        modules = ("skeeto_hud_layout.cpp", "skeeto_settings_file_read.cpp", "skeeto_cap_hud_settings.cpp",
                   "skeeto_chapstats_settings.cpp", "skeeto_panel_style.cpp", "skeeto_ui_text.cpp",
                   "skeeto_hud_gate_settings.cpp", "skeeto_elim_hud_settings.cpp",
                   "skeeto_settings_registry.cpp", "skeeto_settings_fields.cpp",
                   "skeeto_settings_file_save.cpp",
                   "skeeto_audio_modes.cpp", "skeeto_tank_rock_path_settings.cpp")
        compile_cpp([cpp, *map(locate, modules)], exe, flags=CPP17, includes=[CORE])
        check_fixture(exe)
    print("HUD settings defaults, baseline key semantics, round trip and atomic save failures passed")


if __name__ == "__main__":
    main()
