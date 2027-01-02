#include "hud/suites/common/skeeto_loadout_icons.h"
#include "hud/team/skeeto_team_hud_icons.h"
#include "hud/team/skeeto_survivor_gear.h"
#include "hud/ammo/skeeto_weapon_capacity.h"
#include "bus/commands/skeeto_skcmd_register.h"
#include "bus/helpers/skeeto_surf_helpers.h"
#include "bus/helpers/skeeto_engine_client.h"
#include "bus/helpers/skeeto_engine_commands.h"
#include "bus/skeeto_feature_gate.h"
#include "shared/skeeto_runtime.h"
#include "bus/skeeto_paint_thread.h"
#include "bus/helpers/skeeto_hud_mat_cache.h"
#include "settings/skeeto_hud_gate_settings.h"
#include "platform/skeeto_game_files_internal.h"
#include "shared/skeeto_mission.h"
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace hud_suite {
namespace loadout_icons {
// Indexed by WeaponKind, followed by the separate dual-pistol and melee sprites.
constexpr const char* ids[] = {
    "", "pistol", "pistol_magnum", "melee", "chainsaw",
    "smg", "smg_silenced", "smg_mp5",
    "pumpshotgun", "shotgun_chrome", "autoshotgun", "shotgun_spas",
    "rifle", "rifle_ak47", "rifle_desert", "rifle_sg552", "rifle_m60",
    "hunting_rifle", "sniper_military", "sniper_scout", "sniper_awp", "grenade_launcher",
    "molotov", "pipe_bomb", "vomitjar", "first_aid_kit", "defibrillator",
    "upgradepack_explosive", "upgradepack_incendiary", "pain_pills", "adrenaline", "",
    "pistol_dual",
    "melee_baseball_bat", "melee_cricket_bat", "melee_crowbar", "melee_electric_guitar",
    "melee_fireaxe", "melee_frying_pan", "melee_golfclub", "melee_katana", "melee_knife",
    "melee_machete", "melee_pitchfork", "melee_shovel", "melee_tonfa"
};
constexpr int dualIndex = TW_Count, firstMelee = dualIndex + 1;
constexpr int count = int(_countof(ids));
static_assert(count == firstMelee + 13);

struct Sprite {
    char material[kHudMatNameSize]{};
    int x = 0, y = 0, width = 0, height = 0;
};
struct Models {
    char world[24]{}, view[24]{};
};
struct Catalog {
    Sprite sprites[count];
    Models models[count - firstMelee];
    bool loaded = false;
    char pending[12]{};
};
static Catalog catalog;
static constexpr char command[] = "__skeeto_loadout_icons";
static bool registered = false; // Published by the bootstrap worker before g_ready.

bool wanted() {
    return (g_hudSuites.active == HudSuite::Mw4 || g_hudSuites.active == HudSuite::Bf6)
        && SkeetoFeaturesOn() && !HudCustomHidden();
}

int index(int kind, const char* melee, bool dual) {
    if (kind == TW_Pistol && dual) return dualIndex;
    if (kind != TW_Melee || !melee || !*melee) return kind > 0 && kind < TW_Count ? kind : TW_None;
    for (int i = firstMelee; i < count; ++i)
        if (!_stricmp(melee, ids[i] + 6)) return i;
    // A replacement model may use a different basename from its weapon script.
    for (int i = firstMelee; i < count; ++i) {
        const auto& m = catalog.models[i - firstMelee];
        if (!_stricmp(melee, m.world) || !_stricmp(melee, m.view)) return i;
    }
    return TW_Melee;
}

void modelStem(const char* path, char (&out)[24]) {
    const char* base = path;
    for (auto* p = path; *p; ++p) if (*p == '/' || *p == '\\') base = p + 1;
    if (!_strnicmp(base, "w_", 2) || !_strnicmp(base, "v_", 2)) base += 2;
    const size_t n = (std::min)(strcspn(base, "."), sizeof(out) - 1);
    memcpy(out, base, n);
    out[n] = 0;
}

bool materialName(char* value, Sprite& out) {
    for (char* p = value; *p; ++p) if (*p == '\\') *p = '/';
    if (!_strnicmp(value, "materials/", 10)) value += 10;
    size_t n = strlen(value);
    if (n >= 4 && (!_stricmp(value+n-4, ".vtf") || !_stricmp(value+n-4, ".vmt"))) n -= 4;
    if (!n || n >= sizeof(out.material) || *value == '/' || strchr(value, ':') || strstr(value, "..")) return false;
    memcpy(out.material, value, n);
    out.material[n] = 0;
    return true;
}

// Consume only the direct TextureData children. Read both pistol variants
// from the same file and ignore sibling crosshair, ammo and inactive sprites.
bool parse(const char* text, int length, int item, Catalog& out) {
    skmission::Reader reader(text, length);
    char key[260], value[260];
    int depth = 0, textures = -1, entry = -1;
    const bool melee = item >= firstMelee;
    for (;;) {
        const int token = reader.Next(key);
        if (!token) return depth == 0;
        if (token == 3) {
            if (!depth) return false;
            if (depth == textures + 1) entry = -1;
            if (depth == textures) textures = -1;
            --depth;
            continue;
        }
        if (token != 1) return false;
        const int type = reader.Next(value);
        if (type == 2) {
            if (textures == -1 && !_stricmp(key, "TextureData")) textures = depth + 1;
            else if (depth == textures) {
                if (!_stricmp(key, melee ? "sprite_active" : "weapon")) entry = item;
                else if (item == TW_Pistol && !_stricmp(key, "weapon_dual")) entry = dualIndex;
            }
            ++depth;
            continue;
        }
        if (type == 4) continue; // unrelated long strings in the weapon script
        if (type != 1) return false;
        if (melee && depth == 1) {
            auto& model = out.models[item - firstMelee];
            if (!_stricmp(key, "playermodel")) modelStem(value, model.world);
            else if (!_stricmp(key, "viewmodel")) modelStem(value, model.view);
        }
        if (entry < 0 || depth != textures + 1) continue;
        Sprite& sprite = out.sprites[entry];
        if (!_stricmp(key, "file")) {
            if (!materialName(value, sprite)) return false;
        } else {
            int* field = !_stricmp(key, "x") ? &sprite.x : !_stricmp(key, "y") ? &sprite.y :
                !_stricmp(key, "width") ? &sprite.width : !_stricmp(key, "height") ? &sprite.height : nullptr;
            if (!field) continue;
            const auto* end = value + strlen(value);
            const auto result = std::from_chars(value, end, *field);
            if (result.ec != std::errc{} || result.ptr != end || *field < 0) return false;
        }
    }
}

// Only inspect the full-size mip's alpha. Keep the original VMT for drawing,
// including any custom tint. Unknown layouts retain the script's rectangle.
bool trimAlpha(Sprite& s, const unsigned char* file, unsigned length) {
    if (length < 64 || memcmp(file, "VTF\0", 4)) return false;
    const auto read = [file](unsigned at, unsigned n = 4) {
        unsigned v = 0;
        memcpy(&v, file + at, n);
        return v;
    };
    const unsigned minor = read(8), header = read(12), format = read(52);
    const int w = read(16, 2), h = read(18, 2);
    if (read(4) != 7 || minor > 5 || header < 64 || header > length
        || !w || !h || w > 1024 || h > 1024 || s.x >= w || s.y >= h
        || read(24, 2) != 1 || !file[56] || file[56] > 11 || (read(20) & 0x4000)
        || (minor >= 2 && (header < 65 || read(63, 2) > 1))
        || (format != 0 && format != 12 && format != 15)) return false;
    unsigned offset = header;
    if (minor >= 3) {
        if (header < 80 || read(68) > (header - 80)/8 || read(68) > 32) return false;
        offset = 0;
        for (unsigned i = 0; i < read(68); ++i) {
            if (read(80+i*8) == 0x30) { offset = read(84+i*8); break; }
        }
        if (offset < header || offset > length) return false;
    } else if (file[61] && file[62]) {
        if (read(57) != 13) return false;
        offset += ((file[61]+3)/4) * ((file[62]+3)/4) * 8;
    }
    const auto bytes = [format](int x, int y) -> unsigned {
        return format == 15 ? ((x+3)/4)*((y+3)/4)*16 : x*y*4;
    };
    for (int m = 1; m < file[56]; ++m)
        offset += bytes((std::max)(1, w >> m), (std::max)(1, h >> m));
    if (offset > length || bytes(w,h) > length - offset) return false;
    const auto* data = file + offset;
    const int endX = s.width ? s.x + (std::min)(w-s.x,s.width) : w;
    const int endY = s.height ? s.y + (std::min)(h-s.y,s.height) : h;
    int l = endX, t = endY, r = 0, b = 0;
    for (int y = s.y; y < endY; ++y) for (int x = s.x; x < endX; ++x) {
        unsigned alpha;
        if (format == 15) {
            const auto* block = data + (y/4*((w+3)/4)+x/4)*16;
            const int bit = 3*((y%4)*4+x%4);
            const unsigned code = ((block[2+bit/8] | block[3+bit/8]<<8) >> (bit%8)) & 7;
            const unsigned steps = block[0] > block[1] ? 7 : 5;
            if (code < 2) alpha = block[code];
            else if (code > steps) alpha = code == 7 ? 255 : 0;
            else alpha = (block[0]*(steps+1-code) + block[1]*(code-1))/steps;
        } else alpha = data[4*(y*w+x)+3];
        if (alpha < 24) continue;
        l = (std::min)(l,x); t = (std::min)(t,y);
        r = (std::max)(r,x+1); b = (std::max)(b,y+1);
    }
    if (l >= r || t >= b) return false;
    s.x = l; s.y = t; s.width = r-l; s.height = b-t;
    return true;
}

void trimMounted(int item, Sprite& sprite, unsigned& remaining) {
    Sprite candidate = sprite;
    if (!*candidate.material) {
        const char* name = item >= firstMelee ? ids[item]+6 : ids[item];
        if (item == TW_Pipe) name = "pipebomb";
        if (item == TW_Pills) name = "painpills";
        if (item == TW_Pistol || item == dualIndex)
            candidate = {"vgui/hud/icon_pistol",item == dualIndex ? 0 : 64,0,64,64};
        else sprintf_s(candidate.material,"vgui/hud/icon_%s",name);
    }
    char path[96], *data = nullptr;
    int length = 0;
    sprintf_s(path,"materials/%s.vmt",candidate.material);
    if (!FsReadGAME(path,&data,&length,64u*1024u)) return;
    skmission::Reader reader(data,length);
    Sprite base{};
    char token[260];
    int depth = 0;
    for (int k; (k = reader.Next(token)) > 0;) {
        if (k == 2) ++depth;
        if (k == 3) --depth;
        if (k == 1 && depth == 1 && !_stricmp(token,"$basetexture")) {
            if (reader.Next(token) == 1) materialName(token,base);
            break;
        }
    }
    free(data);
    if (!*base.material) return;
    sprintf_s(path,"materials/%s.vtf",base.material);
    if (!FsReadGAME(path,&data,&length,(std::min)(remaining,2u*1024u*1024u))) return;
    remaining -= length;
    if (trimAlpha(candidate,reinterpret_cast<const unsigned char*>(data),length)) sprite = candidate;
    free(data);
}

bool draw(const Sprite& sprite, int x, int y, int w, int h, bool center) {
    // Bind the VMT itself: Source resolves $basetexture and mounted overrides.
    // Surface owns the create budget, negative cache, texture sizes and rebinds.
    const int texture = SurfHudMat(sprite.material);
    int tw = 0, th = 0;
    if (texture < 0 || !SurfHudMatSize(texture, &tw, &th) || sprite.x >= tw || sprite.y >= th) return false;
    const int sw = sprite.width ? (std::min)(sprite.width, tw - sprite.x) : tw - sprite.x;
    const int sh = sprite.height ? (std::min)(sprite.height, th - sprite.y) : th - sprite.y;
    const float scale = (std::min)(float(w)/sw, float(h)/sh);
    const int dw = (std::max)(1, int(sw*scale + .5f)), dh = (std::max)(1, int(sh*scale + .5f));
    if (center) x += (w - dw) / 2;
    y += (h - dh) / 2;
    const float u0 = float(sprite.x)/tw, v0 = float(sprite.y)/th;
    const float u1 = float(sprite.x+sw)/tw, v1 = float(sprite.y+sh)/th;
    SurfColor(10, 17, 22, 179);
    if (!SurfDrawTexturedUv(x+1, y+1, x+dw+1, y+dh+1, texture, u0, v0, u1, v1)) return false;
    SurfColor(255, 255, 255, 255);
    return SurfDrawTexturedUv(x, y, x+dw, y+dh, texture, u0, v0, u1, v1);
}

void load() {
    catalog.loaded = true; // Cache negative lookups too, until the mounts change.
    for (int i = 1; i < count; ++i) {
        if (i == TW_Melee || i == dualIndex || !ids[i][0]) continue;
        char path[80];
        if (i >= firstMelee) sprintf_s(path, "scripts/melee/%s.txt", ids[i]+6);
        else sprintf_s(path, "scripts/weapon_%s.txt", ids[i]);
        char* data = nullptr;
        int length = 0;
        if (!FsReadGAME(path, &data, &length, 128u * 1024u)) continue;
        if (!parse(data, length, i, catalog)) {
            catalog.sprites[i] = {};
            if (i == TW_Pistol) catalog.sprites[dualIndex] = {};
            if (i >= firstMelee) catalog.models[i-firstMelee] = {};
        }
        free(data);
    }
    unsigned remaining = 12u*1024u*1024u;
    for (int i = 1; i < count && remaining; ++i)
        if (i != TW_Melee && *ids[i]) trimMounted(i, catalog.sprites[i], remaining);
}

// ClientCmd queues work for the engine command buffer. No scripts or textures
// are opened in Paint. A queued request for a previous map cannot consume a new one.
void request() {
    if (catalog.pending[0] || !g_ready.load(std::memory_order_acquire) || !registered) return;
    static unsigned serial = 0;
    sprintf_s(catalog.pending, "%u", ++serial);
    char line[48];
    sprintf_s(line, "%s %s", command, catalog.pending);
    EngClientCmd(line);
}

void dispatch(int* cmd) {
    if (!g_run.load(std::memory_order_relaxed) || GetCurrentThreadId() != g_paintTid
        || !catalog.pending[0] || strcmp(CmdArg(cmd, 1), catalog.pending)) return;
    catalog.pending[0] = 0;
    if (g_ready.load(std::memory_order_acquire) && wanted() && EngInGame() && !EngDrawingLoading())
        load();
}
}

void registerLoadoutIconsCommand() {
    using namespace loadout_icons;
    registered = RegisterEngineCommand(command, (void*)&dispatch, "Internal HUD icon request") != nullptr;
}

void loadoutIconsLevelInit() {
    using namespace loadout_icons;
    catalog = {};
    if (wanted()) load();
}

bool loadoutDual(const SurvivorGear& gear) {
    return gear.side == TW_Pistol && WeaponDualPistols(gear.sideWepIdx);
}

const char* loadoutId(int kind, const char* melee, bool dual) {
    return loadout_icons::ids[loadout_icons::index(kind, melee, dual)];
}

bool drawLoadoutIcon(int x, int y, int w, int h, int kind, const char* melee, bool dual, bool center) {
    using namespace loadout_icons;
    const int i = loadout_icons::index(kind, melee, dual);
    if (!ids[i][0] || w <= 0 || h <= 0) return false;
    if (!catalog.loaded) request();
    const Sprite& sprite = catalog.sprites[i];
    if (*sprite.material && draw(sprite, x, y, w, h, center)) return true;
    if (kind == TW_Pistol) {
        // The two native pistol silhouettes share a single standalone material.
        const Sprite pistol{"vgui/hud/icon_pistol", dual ? 0 : 64, 0, 64, 64};
        if (draw(pistol, x, y, w, h, center)) return true;
        if (dual) return draw({"vgui/hud/iconsheet", 192, 320, 64, 64}, x, y, w, h, center);
    }
    return TeamHudTryDrawWepIconLetterbox(x, y, w, h, kind, i >= firstMelee ? ids[i]+6 : melee);
}
}
