#include "view/skeeto_spread_sample.h"
#include "bus/helpers/skeeto_entity.h"
#include "bus/helpers/skeeto_interfaces.h"
#include "bus/skeeto_paint_snapshot.h"
#include "bus/helpers/skeeto_entity_handle.h"
#include "bus/helpers/skeeto_memread.h"
#include "bus/engine/skeeto_netvars.h"
#include <cstring>

namespace spread_sight {
namespace {
// The x86 gun's own DrawCrosshair identifies the layout. Never call that slot.
// See the retail call-site evidence in reverse-engineering-and-disproven-paths.md.
using DataFn = const void* (__thiscall*)(void*);
using Query = bool (__thiscall*)(void*);
using FovFn = float (__thiscall*)(void*);
struct GunLayout {
    const unsigned char* draw = nullptr;
    DataFn data = nullptr;
};

template<size_t N>
bool Match(const unsigned char* src, const unsigned char (&expected)[N]) {
    unsigned char bytes[N];
    return skmem::Copy(bytes,src,N) && !memcmp(bytes,expected,N);
}

DataFn Resolve(const unsigned char* draw) {
    // Check the actual caller before accessing the spread field, script
    // getter, local view queries or FOV slot. No module scan on Paint.
    static constexpr unsigned char attack[] = {0x8b,0x13,0x8b,0x82,0x80,0x05,0,0,0x88,0x4d,0xff,0x8b,0xcb,0xff,0xd0};
    static constexpr unsigned char visible[] = {0x8b,0x16,0x8b,0x82,0xfc,0x03,0,0,0x8b,0xce,0xff,0xd0};
    static constexpr unsigned char third[] = {0x8b,0x13,0x8b,0x82,0xec,0x03,0,0,0x8b,0xcb,0xff,0xd0};
    static constexpr unsigned char spread[] = {
        0xf3,0x0f,0x10,0x86,0x0c,0x0d,0,0,0x8b,0xce,0xf3,0x0f,0x11,0x45,0xf4,0xe8
    };
    static constexpr unsigned char view[] = {
        0x8b,0x13,0x8b,0x82,0xb4,0x04,0,0,0x51,0x8b,0xcb,0xff,0xd0,0x83,0xec,8,
        0xd9,0x5c,0x24,4,0x8d,0x8f,0x2c,0x0c,0,0,0xd9,0x45,0xf4,0xd9,0x1c,0x24,0xe8
    };
    int displacement = 0;
    if (!Match(draw+0x159,spread) || !Match(draw+0x18a,view)
        || !Match(draw+0x3d,attack) || !Match(draw+0x59,visible) || !Match(draw+0x81,third)
        || !skmem::Copy(&displacement,draw+0x169,sizeof(displacement))) return nullptr;
    const auto getter = draw + 0x16d + displacement;
    return IsExec((void*)getter) ? reinterpret_cast<DataFn>((void*)getter) : nullptr;
}

// Keep the result for the last code address only. Other items can occupy the
// same inventory slot, so always check the live weapon's dispatch entry.
bool ReadNative(void* player, void* weapon, Sample& out) {
    static GunLayout layout;
    __try {
        auto draw = static_cast<const unsigned char*>(VGet(weapon,0x57c/4));
        if (!draw) return false;
        if (draw != layout.draw) layout = {draw, Resolve(draw)};
        if (!layout.data) return false;

        auto canAttack = reinterpret_cast<Query>(VGet(player,0x580/4));
        auto visible = reinterpret_cast<Query>(VGet(weapon,0x3fc/4));
        auto third = reinterpret_cast<Query>(VGet(player,0x3ec/4));
        auto fov = reinterpret_cast<FovFn>(VGet(player,0x4b4/4));
        if (!IsExec((void*)canAttack) || !IsExec((void*)visible)
            || !IsExec((void*)third) || !IsExec((void*)fov)) return false;
        if (!canAttack(player) || !visible(weapon) || third(player)) return false;

        if (!EntRead(weapon,0xd0c,&out.error)) return false;
        const void* script = layout.data(weapon);
        if (!EntRead(script,0xc30,&out.scatterYaw)) return false;
        out.fov = fov(player);
        return out.fov >= 1.f && out.fov < 180.f && out.error >= 0.f && out.error <= 90.f
            && out.scatterYaw >= 0.f && out.scatterYaw <= 90.f;
    } __except(EXCEPTION_EXECUTE_HANDLER) {
        layout.data = nullptr;
        return false;
    }
}
}

bool ReadLocalGun(Sample& sample) {
    int active = 0, owner = 0;
    unsigned char mounted = 0;
    const int index = g_dbgLocalEnt.load(std::memory_order_relaxed);
    if (index <= 0) return false;
    void* player = EntGet(index);
    if (!EntRead(player,g_offActiveWeapon,&active)
        || !EntRead(player,g_offTpsMountedWeapon,&mounted) || mounted
        || !EntRead(player,g_offTpsMountedGun,&mounted) || mounted) return false;
    void* weapon = EntFromHandleStrict(active);
    if (!EntRead(weapon,g_offWeaponOwner,&owner) || EntFromHandleStrict(owner) != player) return false;
    return ReadNative(player,weapon,sample);
}
}
