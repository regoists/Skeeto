#include "clientux/combat/skeeto_damage_kill_hud.h"

#include "bus/helpers/skeeto_engine_helpers.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/skeeto_host.h"
#include "chapstats/skeeto_checkpoint_stats.h"
#include "clientux/system/skeeto_netvars.h"
#include "clientux/combat/skeeto_hit_feedback_runtime_externs.h"
#include "settings/skeeto_settings_registry.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

DamageKillHudSettings g_damageKillHud;
bool DamageKillHudWanted() { return g_damageKillHud.enabled; }
bool DamageKillHudNeedsCommonImpact() {
    return DamageKillHudWanted() && g_damageKillHud.mode == DamageKillPopupMode::All;
}
bool DamageKillHudNeedsSpecialDamage() {
    return DamageKillHudWanted() && (g_damageKillHud.mode == DamageKillPopupMode::All || g_damageKillHud.rings);
}

namespace {
constexpr const char* kGlyphMaterial = "skeeto/gvhbox_damage_kills/glyphs";
constexpr const char* kSkullMaterial = "skeeto/gvhbox_damage_kills/skulls";
constexpr DWORD kComboMs = 2000;
constexpr DWORD kDamageMs = 780;
constexpr DWORD kCommonImpactHoldMs = 120;
constexpr DWORD kKillMs = 1150;
constexpr DWORD kRingMs = 1250;
constexpr DWORD kEmptyRingMs = 850;
constexpr COLORREF kWhite = RGB(252, 253, 255);
constexpr COLORREF kRed = RGB(255, 112, 120);
constexpr COLORREF kTierColors[] = {RGB(104, 255, 156), RGB(255, 224, 92), RGB(233, 155, 155)};
constexpr int kMaxPops = 32;
enum class PopKind { Damage, CommonDamage, Combo, Ring };
struct Popup {
    float point[3]{};
    DWORD at = 0;
    int entity = 0;
    int value = 0;
    COLORREF color = 0;
    PopKind kind = PopKind::Damage;
    bool punch = false;
};
struct Kill {
    float point[3]{};
    DWORD at = 0;
    int entity = 0;
    DamageKillTier tier = DamageKillTier::Common;
    bool headshot = false;
    bool witch = false;
};
struct Combo {
    DWORD at = 0;
    int count = 0;
};
struct PaintState {
    Popup pops[kMaxPops]{};
    int count = 0;
    Combo combo[3]{};
    Kill recentKills[8]{};
    unsigned nextKill = 0;
    int totals[3]{};
    int eventKills[3]{};
    int startTotals[3]{};
    int startCheckpoint[3]{};
    int startEvents[3]{};
    int checkpoint[3]{};
    int mission[3]{};
    DWORD pulse[3]{};
    bool haveCheckpoint = false;
    DWORD nextRead = 0;
    DWORD headImpactAt = 0;
    int headImpactEntity = 0;
};

PaintState g_paint;
const DWORD kMaxEventAge = 350;
SRWLOCK g_inboxLock = SRWLOCK_INIT;
Kill g_inbox[kMaxPops]{};
unsigned g_inboxCount = 0;
unsigned g_generation = 0;
unsigned g_paintGeneration = 0;

void SyncReset() {
    AcquireSRWLockShared(&g_inboxLock);
    const unsigned generation = g_generation;
    ReleaseSRWLockShared(&g_inboxLock);
    if (g_paintGeneration != generation) {
        g_paint = {};
        g_paintGeneration = generation;
    }
}

bool HasPoint(const float* point) {
    return point && std::isfinite(point[0]) && std::isfinite(point[1]) && std::isfinite(point[2])
        && (point[0] || point[1] || point[2]);
}

void Push(const Popup& pop) {
    if (g_paint.count == kMaxPops) {
        for (int i = 1; i < kMaxPops; ++i) g_paint.pops[i - 1] = g_paint.pops[i];
        --g_paint.count;
    }
    g_paint.pops[g_paint.count++] = pop;
}

void AddDamage(int entity, const float* point, int value, bool headshot, DWORD now, PopKind kind) {
    for (int i = g_paint.count - 1; i >= 0; --i) {
        Popup& p = g_paint.pops[i];
        if (entity > 0 && p.kind == kind && p.entity == entity && now - p.at <= 60u) {
            p.value = (std::min)(99999, p.value + value);
            if (headshot) { p.color = kRed; p.punch = true; }
            return;
        }
    }
    Push({{point[0], point[1], point[2]}, now, entity, value, headshot ? kRed : kWhite, kind, headshot});
}

void SetRing(int entity, const float* point, int step, DWORD now) {
    const COLORREF color = step == 0 ? RGB(168, 178, 194) : step <= 7 ? RGB(255, 132, 48) : RGB(255, 194, 64);
    const Popup ring{{point[0], point[1], point[2]}, now, entity, step, color, PopKind::Ring};
    for (int i = 0; i < g_paint.count; ++i) {
        if (g_paint.pops[i].kind == PopKind::Ring) {
            g_paint.pops[i] = ring;
            return;
        }
    }
    Push(ring);
}

// The remote client sees impact hitgroup and weapon class, but not credited CI damage.
int EstimateCommonDamage(bool headshot) {
    int handle = 0;
    if (!EntRead(EntGet(EngLocal()), g_offActiveWeapon, &handle)) return headshot ? 50 : 30;
    const char* name = EntNetClassName(EntIndexFromHandle(handle));
    if (!name) return headshot ? 50 : 30;
    int body = 30;
    if (strstr(name, "Shotgun") || strstr(name, "SPAS")) body = 24;
    else if (strstr(name, "Sniper") || strstr(name, "HuntingRifle")) body = 50;
    else if (strstr(name, "Magnum") || strstr(name, "AK47")) body = 50;
    else if (strstr(name, "SMG")) body = 22;
    return headshot ? 50 : body;
}

bool ReadKillPoint(const Kill& k, float* point) {
    void* target = k.entity > 0 ? EntGet(k.entity) : nullptr;
    if (k.tier != DamageKillTier::Special && (k.witch || k.tier == DamageKillTier::Common)) {
        const char* name = target ? EntNetClassName(k.entity) : nullptr;
        if (k.witch ? !IsWitchClass(name) : !IsCommonInfectedClass(name) || IsWitchClass(name))
            return false;
        if (!EntReadBlock(target, g_offOriginCommon, point, sizeof(k.point)) || !HasPoint(point))
            return false;
    } else if (HasPoint(k.point)) {
        memcpy(point, k.point, sizeof(k.point));
    } else if (!EntReadBlock(target, g_offOrigin, point, sizeof(k.point)) || !HasPoint(point)) {
        return false;
    }
    point[2] += k.tier == DamageKillTier::Common ? 42.f : 49.f;
    return true;
}

void ApplyKill(const Kill& k, DWORD now) {
    if (now - k.at > kMaxEventAge) return;
    if (k.entity > 0) {
        for (const Kill& previous : g_paint.recentKills) {
            if (previous.entity == k.entity && previous.tier == k.tier
                && k.at - previous.at < (k.tier == DamageKillTier::Boss ? 3000u : 250u))
                return;
        }
        g_paint.recentKills[g_paint.nextKill++ % _countof(g_paint.recentKills)] = k;
    }
    const auto tier = static_cast<unsigned>(k.tier);
    ++g_paint.eventKills[tier];
    Combo& combo = g_paint.combo[tier];
    combo.count = combo.count && k.at - combo.at <= kComboMs ? combo.count + 1 : 1;
    combo.at = k.at;

    float point[3]{};
    bool havePoint = ReadKillPoint(k, point);
    for (int i = 0; i < g_paint.count; ++i) {
        Popup& p = g_paint.pops[i];
        if (p.kind == PopKind::Combo && p.color == kTierColors[tier] && g_damageKillHud.mode != DamageKillPopupMode::Skulls)
            p.at = now - kKillMs;
        if (k.entity <= 0 || p.entity != k.entity || now - p.at > 240u) continue;
        if (!havePoint) {
            memcpy(point, p.point, sizeof(point));
            havePoint = true;
        }
        if (p.kind == PopKind::CommonDamage)
            p.at = now - kDamageMs - kCommonImpactHoldMs;
        else if (p.kind == PopKind::Damage && k.headshot) {
            p.color = kRed;
            p.punch = true;
        }
    }
    if (!havePoint && k.tier == DamageKillTier::Common) {
        if (LocalEyePos(point)) {
            float angles[3]{}, forward[3]{};
            EngGetViewAngles(angles);
            AngleVectors(angles[0], angles[1], forward);
            for (int i = 0; i < 3; ++i) point[i] += forward[i] * 155.f;
            havePoint = true;
        }
    }
    if (!havePoint) return;
    Push({{point[0], point[1], point[2]}, k.at, k.entity, combo.count, kTierColors[tier], PopKind::Combo,
          k.tier != DamageKillTier::Common});
    if (k.tier != DamageKillTier::Common && g_damageKillHud.rings) SetRing(k.entity, point, 0, k.at);
}

void DrawTile(int texture, int cells, int index, int x, int y, int size, COLORREF color, int alpha) {
    if (size < 1) return;
    const float cell = 1.f / cells;
    constexpr float inset = 0.5f / 512.f;
    const float u = (index % cells) * cell;
    const float v = (index / cells) * cell;
    SurfColor(GetRValue(color), GetGValue(color), GetBValue(color), alpha);
    SurfDrawTexturedUv(x, y, x + size, y + size, texture, u + inset, v + inset, u + cell - inset, v + cell - inset);
}

void DrawGlyphs(int texture, const char* text, float x, float y, float size, int align, COLORREF color, int alpha) {
    static constexpr float kAdvance[] = {.4688f,.3281f,.4531f,.4375f,.5000f,.4375f,.4531f,.4688f,.4688f,.4688f,.7344f,.3125f,.4375f};
    int glyphs[16]{};
    int count = 0;
    float width = 0;
    for (; *text && count < _countof(glyphs); ++text) {
        const int tile = *text == 'k' ? 10 : *text == '-' ? 11 : *text == '+' ? 12 : *text - '0';
        glyphs[count++] = tile;
        width += kAdvance[tile] * size;
    }
    if (align < 0) x -= width;
    if (align == 0) x -= width * .5f;
    for (int i = 0; i < count; ++i) {
        const int tile = glyphs[i];
        const float step = kAdvance[tile] * size;
        DrawTile(texture, 8, tile, static_cast<int>(x + (step - size) * .5f), static_cast<int>(y - size * .5f),
                 static_cast<int>(size), color, alpha);
        x += step;
    }
}

void PaintPop(const Popup& p, DWORD age, DWORD life, int glyphs, int sw, int sh, const float* eye, bool haveEye) {
    const bool damage = p.kind == PopKind::Damage || p.kind == PopKind::CommonDamage;
    if ((damage && g_damageKillHud.mode != DamageKillPopupMode::All)
        || (p.kind == PopKind::Ring && !g_damageKillHud.rings)) return;
    float point[3]{p.point[0], p.point[1], p.point[2]};
    int scale = 1;
    if (haveEye) {
        const float dx = point[0] - eye[0], dy = point[1] - eye[1], dz = point[2] - eye[2];
        const float distance = sqrtf(dx * dx + dy * dy + dz * dz);
        scale = distance > 1450.f ? 4 : distance > 800.f ? 3 : distance > 340.f ? 2 : 1;
        const float inset = 16.f / (std::max)(42.f, distance);
        point[0] -= dx * inset;
        point[1] -= dy * inset;
        point[2] -= dz * inset;
    }
    float x, y, px, py;
    if (!LocalPlayWorldToScreen(point, &x, &y, sw, sh)) return;
    point[2] += 16.06f * scale;
    if (!LocalPlayWorldToScreen(point, &px, &py, sw, sh)) return;
    const float size = std::clamp(hypotf(px - x, py - y), sh * .012f, sh * .11f);
    const float t = static_cast<float>(age) / life;
    const float rise = t * (2.f - t);
    const int alpha = static_cast<int>(255.f * std::clamp((1.f - t) / .35f, 0.f, 1.f));
    const float spring = age < 240u ? (1.f - age / 240.f) * sinf(age * .025f) : 0.f;
    const float glyphSize = size * (1.f + spring * (p.punch ? .48f : .23f));
    if (p.kind == PopKind::Ring) {
        DrawTile(glyphs, 8, 13 + p.value, static_cast<int>(x + .62f * size - size * .5f),
                 static_cast<int>(y + (.78f - .70f * rise) * size - size * .5f), static_cast<int>(size), p.color, alpha);
        return;
    }
    char text[16]{};
    if (damage) {
        sprintf_s(text, "-%d", p.value);
        DrawGlyphs(glyphs, text, x + .46f * size, y - (.48f + 2.65f * rise) * size, glyphSize, 1, p.color, alpha);
    } else {
        const bool all = g_damageKillHud.mode == DamageKillPopupMode::All;
        if (g_damageKillHud.mode == DamageKillPopupMode::Skulls) strcpy_s(text, "k");
        else sprintf_s(text, "k+%d", (std::min)(99999, p.value));
        DrawGlyphs(glyphs, text, x - (all ? .42f : 0.f) * size, y - (.82f + 2.35f * rise) * size,
                   glyphSize, all ? -1 : 0, p.color, alpha);
    }
}

void GroupKills(const int (&raw)[kCkptZkN], int (&out)[3]) {
    out[0] = raw[0];
    out[1] = raw[1] + raw[2] + raw[3] + raw[4] + raw[5] + raw[6];
    out[2] = raw[7] + raw[8];
}

void UpdateCounter(DWORD now) {
    if (!g_paint.nextRead || static_cast<LONG>(now - g_paint.nextRead) >= 0) {
        g_paint.nextRead = now + 100u;
        int raw[kCkptZkN]{};
        const int local = EngLocal();
        void* player = local > 0 ? EntGet(local) : nullptr;
        if (EntReadBlock(player, g_offMissionZombieKills, raw, sizeof(raw))
            && std::all_of(raw, raw + kCkptZkN, [](int n) { return n >= 0 && n <= 1000000; }))
            GroupKills(raw, g_paint.mission);
        if (CkptReadZombieKills(player, raw)) {
            GroupKills(raw, g_paint.checkpoint);
            if (!g_paint.haveCheckpoint) {
                for (int i = 0; i < 3; ++i) {
                    g_paint.startTotals[i] = (std::max)({g_paint.mission[i], g_paint.checkpoint[i], g_paint.eventKills[i]});
                    g_paint.startCheckpoint[i] = g_paint.checkpoint[i];
                    g_paint.startEvents[i] = g_paint.eventKills[i];
                }
                g_paint.haveCheckpoint = true;
            }
        }
    }
    for (int i = 0; i < 3; ++i) {
        const int checkpointDelta = g_paint.checkpoint[i] - g_paint.startCheckpoint[i];
        // The event stream and the checkpoint may describe the same kill.
        const int eventDelta = g_paint.eventKills[i] - g_paint.startEvents[i];
        const int live = (std::max)(eventDelta, checkpointDelta);
        const int total = (std::max)(g_paint.mission[i], g_paint.startTotals[i] + live);
        if (total != g_paint.totals[i]) {
            g_paint.pulse[i] = total > g_paint.totals[i] ? now : 0;
            g_paint.totals[i] = total;
        }
    }
}

void PaintCounter(DWORD now, int glyphs, int sw, int sh) {
    UpdateCounter(now);
    const int skulls = SurfHudMat(kSkullMaterial);
    if (skulls < 0) return;
    // The original Scripted HUD uses 25-unit image boxes on a 480-unit canvas.
    const float scale = sh / 480.f;
    const int box = static_cast<int>(25.f * scale + .5f);
    const float y = (424.f - 25.f * .65625f) * scale;
    constexpr float skullWidth = 9.18f, skullGap = 4.40f, digitWidth = 5.30f, digitStep = 6.85f, groupGap = 16.f;
    char digits[3][16]{};
    float groupWidth[3]{};
    float width = 2 * groupGap;
    for (int i = 0; i < 3; ++i) {
        const int len = sprintf_s(digits[i], "%d", g_paint.totals[i]);
        groupWidth[i] = skullWidth + skullGap + digitWidth + (len - 1) * digitStep;
        width += groupWidth[i];
    }
    float left = (sw / scale - width) * .5f;
    for (int i = 0; i < 3; ++i) {
        const DWORD elapsed = g_paint.pulse[i] ? now - g_paint.pulse[i] : 300u;
        const int frame = elapsed < 29 ? 1 : elapsed < 88 ? 2 : elapsed < 175 ? 3 : elapsed < 255 ? 4 : 0;
        const int skullX = static_cast<int>((left + skullWidth * .5f) * scale - box * .5f);
        DrawTile(skulls, 4, i * 5 + frame, skullX, static_cast<int>(y), box, RGB(255,255,255), 255);
        const float first = left + skullWidth + skullGap + digitWidth * .5f;
        for (int d = 0; digits[i][d]; ++d) {
            const int x = static_cast<int>((first + d * digitStep) * scale - box * .5f);
            DrawTile(glyphs, 8, 34 + digits[i][d] - '0', x, static_cast<int>(y), box, kTierColors[i], 255);
        }
        left += groupWidth[i] + groupGap;
    }
}

void Save(FILE* f) {
    fprintf(f, "script_damage_kills=%d\nscript_damage_kills_mode=%d\nscript_damage_kills_counter=%d\nscript_damage_kills_rings=%d\n",
        g_damageKillHud.enabled, static_cast<int>(g_damageKillHud.mode), g_damageKillHud.counter, g_damageKillHud.rings);
}

void Load(const char* key, const char* value) {
    int v;
    if (strncmp(key, "script_damage_kills", 19) || sscanf(value, "%d", &v) != 1) return;
    if (!strcmp(key, "script_damage_kills")) g_damageKillHud.enabled = v != 0;
    else if (!strcmp(key, "script_damage_kills_mode") && v >= 0 && v < static_cast<int>(DamageKillPopupMode::Count))
        g_damageKillHud.mode = static_cast<DamageKillPopupMode>(v);
    else if (!strcmp(key, "script_damage_kills_counter")) g_damageKillHud.counter = v != 0;
    else if (!strcmp(key, "script_damage_kills_rings")) g_damageKillHud.rings = v != 0;
}

struct SettingsRegistration {
    SettingsRegistration() { SkeetoSettingsRegister({"damage_kill_hud", Save, Load}); }
} g_registration;
} // namespace

void DamageKillHudReset() {
    AcquireSRWLockExclusive(&g_inboxLock);
    g_inboxCount = 0;
    ++g_generation;
    ReleaseSRWLockExclusive(&g_inboxLock);
}

void DamageKillHudResetDefaults() {
    g_damageKillHud = {};
    DamageKillHudReset();
}

void DamageKillHudOnSpecialHeadImpact(int entity) {
    SyncReset();
    const DWORD now = GetTickCount();
    g_paint.headImpactAt = now;
    g_paint.headImpactEntity = entity;
    for (int i = g_paint.count - 1; i >= 0; --i) {
        Popup& p = g_paint.pops[i];
        if (p.kind == PopKind::Damage && p.entity == entity && now - p.at <= 80u) {
            p.color = kRed;
            p.punch = true;
            break;
        }
    }
}

void DamageKillHudOnCommonImpact(int entity, const float* point, bool headshot) {
    if (!DamageKillHudNeedsCommonImpact() || !HasPoint(point)) return;
    SyncReset();
    for (const Kill& k : g_paint.recentKills)
        if (k.entity == entity && GetTickCount() - k.at < 100u) return;
    AddDamage(entity, point, EstimateCommonDamage(headshot), headshot, GetTickCount(), PopKind::CommonDamage);
}

void DamageKillHudOnSpecialDamage(int entity, void* target, const float* point, int damage, int remainingHp, bool witch) {
    if (!DamageKillHudNeedsSpecialDamage() || !HasPoint(point)) return;
    SyncReset();
    const DWORD now = GetTickCount();
    if (g_damageKillHud.mode == DamageKillPopupMode::All) {
        const bool headshot = entity > 0 && g_paint.headImpactEntity == entity && now - g_paint.headImpactAt <= 80u;
        AddDamage(entity, point, damage, headshot, now, PopKind::Damage);
        if (headshot) g_paint.headImpactEntity = 0;
    }
    if (!g_damageKillHud.rings || !target) return;
    if (remainingHp < 0 && !EntRead(target, witch ? g_offHealthCommon : g_offHealth, &remainingHp)) return;
    int maxHp = 0;
    if (witch) maxHp = CvarGetIntRange("z_witch_health", 1, 100000, 1000);
    else EntRead(target, g_offMaxHealth, &maxHp);
    if (remainingHp >= 0 && maxHp > 0) {
        const int step = remainingHp == 0 ? 0 : std::clamp(static_cast<int>(20.f * remainingHp / maxHp + .5f), 1, 20);
        SetRing(entity, point, step, now);
    }
}

void DamageKillHudOnKill(DamageKillTier tier, int entity, const float* point, bool headshot, bool witch) {
    if (!DamageKillHudWanted() || g_optPauseSampling) return;
    if (tier == DamageKillTier::Common && entity <= 0) return;
    Kill k{{}, GetTickCount(), entity, tier, headshot, witch};
    if (HasPoint(point)) memcpy(k.point, point, sizeof(k.point));
    AcquireSRWLockExclusive(&g_inboxLock);
    if (g_inboxCount < kMaxPops) g_inbox[g_inboxCount++] = k;
    ReleaseSRWLockExclusive(&g_inboxLock);
}

void DamageKillHudPaint(bool worldVisible, bool screenVisible) {
    if (!DamageKillHudWanted() || !FeedbackLocalSurvivorActive() || g_optPauseSampling) return;
    SyncReset();
    Kill deaths[kMaxPops];
    AcquireSRWLockExclusive(&g_inboxLock);
    const unsigned count = g_inboxCount;
    memcpy(deaths, g_inbox, count * sizeof(Kill));
    g_inboxCount = 0;
    ReleaseSRWLockExclusive(&g_inboxLock);
    int sw = 0, sh = 0;
    const DWORD now = GetTickCount();
    for (unsigned i = 0; i < count; ++i) ApplyKill(deaths[i], now);
    const bool showCounter = screenVisible && g_damageKillHud.counter;
    if ((!worldVisible || !g_paint.count) && !showCounter) return;
    if (!MenuEnsureSurf() || !SurfGetScreenSize(&sw, &sh)) return;
    const int glyphs = SurfHudMat(kGlyphMaterial);
    if (glyphs < 0) return;
    float eye[3]{};
    const bool haveEye = worldVisible && g_paint.count > 0 && LocalEyePos(eye);
    int live = 0;
    for (int i = 0; i < g_paint.count; ++i) {
        const Popup p = g_paint.pops[i];
        const bool commonHit = p.kind == PopKind::CommonDamage;
        const DWORD hold = commonHit ? kCommonImpactHoldMs : 0;
        const DWORD life = commonHit || p.kind == PopKind::Damage ? kDamageMs
            : p.kind == PopKind::Combo ? kKillMs : p.value ? kRingMs : kEmptyRingMs;
        const DWORD age = now - p.at;
        if (age >= life + hold) continue;
        g_paint.pops[live++] = p;
        if (worldVisible && age >= hold) PaintPop(p, age - hold, life, glyphs, sw, sh, eye, haveEye);
    }
    g_paint.count = live;
    if (showCounter) PaintCounter(now, glyphs, sw, sh);
}
