#pragma once
#include <type_traits>
namespace controls {
constexpr int ExtraSupplyFirst=53,ExtraSupplyCount=6;
struct Settings {
    // `enabled` keeps the existing skeeto_nav_enable config key, but now gates
    // only minimap presentation and minimap-specific scans/composition.
    int enabled=0,size=300,range=1200,rotate=1,teammates=1,posX=0,posY=0,opacity=235,navigation=0,goal=0,items=0,itemRange=1200;
    int itemAmmo=1,itemBile=1,itemMolotov=1,itemPills=1,itemMedkit=1,itemPipeBomb=1,itemAdrenaline=1,itemDefib=1,itemLaser=1,itemWeapons=1;
    int weapons[22]={1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1,1};
    // itemStyle: 0 icon (default), 1 text — minimap supply markers only.
    // style: 0 classic, 1 tactical night, 2 survey manuscript (default), 3 starbloom.
    int worldNavigation=1,refreshFps=10,style=2,worldArrowColor=0,worldHudX=5000,worldHudY=1400,shape=0,worldHud=1,itemStyle=0;
    int extraSupplies[ExtraSupplyCount]={1,1,1,1,1,1};
    int heightWindow=96,enemies=1;
};

// Persistent slots bind to a field, never to the physical order of Settings.
// Editing and reloading are actions and have no settings or saved keys.
enum class Change { Scene, Minimap, Route, Goal, Items, WorldRoute, Overlay, ItemStyle, Enemies };

template<int Settings::*member>
inline int& Field(Settings& settings) { return settings.*member; }

template<auto member, unsigned index>
inline int& Element(Settings& settings) {
    static_assert(index < std::extent_v<std::remove_reference_t<decltype(settings.*member)>>);
    return (settings.*member)[index];
}

struct Spec {
    const char* name;
    int& (*field)(Settings&);
    int minimum, maximum;
    Change change = Change::Scene;
    int step = 1;
};

inline constexpr Spec specs[] = {
    {"skeeto_nav_enable", Field<&Settings::enabled>, 0, 1, Change::Minimap},
    {"skeeto_nav_size", Field<&Settings::size>, 180, 480},
    {"skeeto_nav_range", Field<&Settings::range>, 600, 4200},
    {"skeeto_nav_rotate", Field<&Settings::rotate>, 0, 1},
    {"skeeto_nav_teammates", Field<&Settings::teammates>, 0, 1},
    {"skeeto_nav_x", Field<&Settings::posX>, 0, 10000},
    {"skeeto_nav_y", Field<&Settings::posY>, 0, 10000},
    {"skeeto_nav_opacity", Field<&Settings::opacity>, 80, 255},
    {"skeeto_nav_navigation", Field<&Settings::navigation>, 0, 1, Change::Route},
    {"skeeto_nav_goal", Field<&Settings::goal>, 0, 16, Change::Goal},
    {"skeeto_nav_items", Field<&Settings::items>, 0, 1, Change::Items},
    {"skeeto_nav_item_range", Field<&Settings::itemRange>, 300, 2400},
    {"skeeto_nav_item_ammo", Field<&Settings::itemAmmo>, 0, 1},
    {"skeeto_nav_item_bile", Field<&Settings::itemBile>, 0, 1},
    {"skeeto_nav_item_molotov", Field<&Settings::itemMolotov>, 0, 1},
    {"skeeto_nav_item_pills", Field<&Settings::itemPills>, 0, 1},
    {"skeeto_nav_item_medkit", Field<&Settings::itemMedkit>, 0, 1},
    {"skeeto_nav_item_pipebomb", Field<&Settings::itemPipeBomb>, 0, 1},
    {"skeeto_nav_item_adrenaline", Field<&Settings::itemAdrenaline>, 0, 1},
    {"skeeto_nav_item_defib", Field<&Settings::itemDefib>, 0, 1},
    {"skeeto_nav_item_laser", Field<&Settings::itemLaser>, 0, 1},
    {"skeeto_nav_item_weapons", Field<&Settings::itemWeapons>, 0, 1},
    {"skeeto_nav_weapon_unknown", Element<&Settings::weapons, 0>, 0, 1},
    {"skeeto_nav_weapon_ak", Element<&Settings::weapons, 1>, 0, 1},
    {"skeeto_nav_weapon_m4", Element<&Settings::weapons, 2>, 0, 1},
    {"skeeto_nav_weapon_30", Element<&Settings::weapons, 3>, 0, 1},
    {"skeeto_nav_weapon_15", Element<&Settings::weapons, 4>, 0, 1},
    {"skeeto_nav_weapon_mac", Element<&Settings::weapons, 5>, 0, 1},
    {"skeeto_nav_weapon_uzi", Element<&Settings::weapons, 6>, 0, 1},
    {"skeeto_nav_weapon_awp", Element<&Settings::weapons, 7>, 0, 1},
    {"skeeto_nav_weapon_scout", Element<&Settings::weapons, 8>, 0, 1},
    {"skeeto_nav_weapon_scar", Element<&Settings::weapons, 9>, 0, 1},
    {"skeeto_nav_weapon_grenade", Element<&Settings::weapons, 10>, 0, 1},
    {"skeeto_nav_weapon_m60", Element<&Settings::weapons, 11>, 0, 1},
    {"skeeto_nav_weapon_pistol", Element<&Settings::weapons, 12>, 0, 1},
    {"skeeto_nav_weapon_magnum", Element<&Settings::weapons, 13>, 0, 1},
    {"skeeto_nav_weapon_pump", Element<&Settings::weapons, 14>, 0, 1},
    {"skeeto_nav_weapon_chrome", Element<&Settings::weapons, 15>, 0, 1},
    {"skeeto_nav_weapon_auto", Element<&Settings::weapons, 16>, 0, 1},
    {"skeeto_nav_weapon_spas", Element<&Settings::weapons, 17>, 0, 1},
    {"skeeto_nav_weapon_mp5", Element<&Settings::weapons, 18>, 0, 1},
    {"skeeto_nav_weapon_sg552", Element<&Settings::weapons, 19>, 0, 1},
    {"skeeto_nav_weapon_melee", Element<&Settings::weapons, 20>, 0, 1},
    {"skeeto_nav_weapon_chainsaw", Element<&Settings::weapons, 21>, 0, 1},
    {"skeeto_nav_world_navigation", Field<&Settings::worldNavigation>, 0, 1, Change::WorldRoute},
    {"skeeto_nav_refresh_fps", Field<&Settings::refreshFps>, 10, 120, Change::Scene, 5},
    {"skeeto_nav_style", Field<&Settings::style>, 0, 3},
    {"skeeto_nav_world_arrow_color", Field<&Settings::worldArrowColor>, 0, 6, Change::Overlay},
    {"skeeto_nav_world_hud_x", Field<&Settings::worldHudX>, 0, 10000, Change::Overlay},
    {"skeeto_nav_world_hud_y", Field<&Settings::worldHudY>, 0, 10000, Change::Overlay},
    {"skeeto_nav_shape", Field<&Settings::shape>, 0, 1},
    {"skeeto_nav_world_hud", Field<&Settings::worldHud>, 0, 1, Change::Overlay},
    {"skeeto_nav_item_style", Field<&Settings::itemStyle>, 0, 1, Change::ItemStyle},
    {"skeeto_nav_item_gascan", Element<&Settings::extraSupplies, 0>, 0, 1},
    {"skeeto_nav_item_fireworks", Element<&Settings::extraSupplies, 1>, 0, 1},
    {"skeeto_nav_item_cola", Element<&Settings::extraSupplies, 2>, 0, 1},
    {"skeeto_nav_item_gnome", Element<&Settings::extraSupplies, 3>, 0, 1},
    {"skeeto_nav_item_explosive_ammo", Element<&Settings::extraSupplies, 4>, 0, 1},
    {"skeeto_nav_item_incendiary_ammo", Element<&Settings::extraSupplies, 5>, 0, 1},
    {"skeeto_nav_height_window", Field<&Settings::heightWindow>, 32, 320},
    {"skeeto_nav_enemies", Field<&Settings::enemies>, 0, 1, Change::Enemies},
};

constexpr int PersistCount = sizeof(specs) / sizeof(specs[0]);
constexpr int WorldIndex = 44, RefreshIndex = 45, StyleIndex = 46;
constexpr int HeightIndex = ExtraSupplyFirst + ExtraSupplyCount, EnemiesIndex = HeightIndex + 1;
static_assert(PersistCount == EnemiesIndex + 1);
}
