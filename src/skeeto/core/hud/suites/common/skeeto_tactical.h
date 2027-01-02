#pragma once
#include "hud/suites/common/skeeto_suite_atlas.h"
#include "hud/team/skeeto_team_roster.h"
#include <string_view>

// Artwork is laid out in the original 480-high plane. Colours here are ARGB.
namespace hud_suite::tactical {
inline constexpr float slope = 8.5f/233.f;
enum class DigitFace { Label, Ammo, MwHalo, LightAmmo };
enum Mask { WhitePixel, HealthStrip, TemporaryHealthStrip, MwRosterShade, MwBadge,
    MwAmmoLight, MwSelectionShade, MwGlow };

void prepare(bool continuing);
float scale();
float right();
int maxHealth(const TeamHudSlot& member);
unsigned badge(const TeamHudSlot& member);
float squadNumber(unsigned id,float cx,float cy,float diameter,DWORD color);
void select(int slot);
float weight(int slot);
DWORD mixColor(DWORD from, DWORD to, float t);
DWORD fade(DWORD color, float t);
void quad(float x, float y, float w, float h, DWORD color, Mask mask = WhitePixel, float tiltOrigin = -1);
float textWidth(std::string_view value, float size, DigitFace face = DigitFace::Label);
void text(std::string_view value, float size, DWORD color, float x, float middle,
          DigitFace face = DigitFace::Label);
// Reuse the live equipment recipes for the two ends of a slot transition.
// Only the fixed slot labels 0..5 and MW4 selection masks are baked here.
class Plate {
    BYTE* pixels = nullptr;
    int stride = 0;
    Region tile{}, screen{};
    void layer(Region bounds,DWORD color,const BYTE* alpha,Region mask) const;
public:
    Plate() = default; // live transition
    Plate(BYTE* data,const Atlas& atlas,Region slot,float x,float y,float w,float h);
    Region region() const { return tile; }
    void quad(float x,float y,float w,float h,DWORD color,Mask mask=WhitePixel) const;
    void text(std::string_view digits,float size,DWORD color,float x,float middle) const;
};
void plate(Region r,float x,float y,float w,float h,DWORD color=0xffffffff);
void item(int kind, const char* melee, bool dualPistols, float x, float y, float w, float h, bool center = true);
void title(int kind, const char* melee, bool dualPistols, float rightX, float y);
bool dual(const SurvivorGear& gear);
void portrait(const TeamHudSlot& member, float x, float y, float w, float h, float tiltOrigin);
void name(const TeamHudSlot& member, float x, float cy, float w, float h, DWORD color, bool large = false);
}
