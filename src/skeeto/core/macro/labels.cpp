#include "macro/studio.h"
#include <Windows.h>

namespace skmacro::editor {
Action GameAction(int index) {
    switch (index) {
    case 0: return {"+attack",UiText(UiId::MacroActFire, L"开火")};
    case 1: return {"+attack2",UiText(UiId::MacroActBash, L"推击")};
    case 2: return {"+reload",UiText(UiId::MacroActLoad, L"换弹")};
    case 3: return {"+zoom",UiText(UiId::MacroActScope, L"瞄准")};
    case 4: return {"+jump",UiText(UiId::MacroActJump, L"跳跃")};
    case 5: return {"+duck",UiText(UiId::MacroActCrouch, L"蹲下")};
    case 6: return {"+speed",UiText(UiId::MacroActWalk, L"慢走")};
    case 7: return {"+use",UiText(UiId::MacroActUse, L"使用")};
    case 8: return {"+forward",UiText(UiId::MacroActForward, L"向前")};
    case 9: return {"+back",UiText(UiId::MacroActBack, L"后退")};
    case 10: return {"+moveleft",UiText(UiId::MacroActLeft, L"左移")};
    case 11: return {"+moveright",UiText(UiId::MacroActRight, L"右移")};
    case 12: return {"slot1",UiText(UiId::MacroActSlot1, L"主武器")};
    case 13: return {"slot2",UiText(UiId::MacroActSlot2, L"副武器")};
    case 14: return {"slot3",UiText(UiId::MacroActSlot3, L"投掷物")};
    case 15: return {"slot4",UiText(UiId::MacroActSlot4, L"医疗物品")};
    case 16: return {"slot5",UiText(UiId::MacroActSlot5, L"药品")};
    case 17: return {"lastinv",UiText(UiId::MacroActLast, L"上次武器")};
    case 18: return {"invnext",UiText(UiId::MacroActNext, L"下一武器")};
    case 19: return {"invprev",UiText(UiId::MacroActPrev, L"上一武器")};
    case 20: return {"impulse 100",UiText(UiId::MacroActFlash, L"手电筒")};
    case 21: return {"go_away_from_keyboard",UiText(UiId::MacroActAfk, L"闲置")};
    case 22: return {"+showscores",UiText(UiId::MacroActScore, L"计分板")};
    case 23: return {"+voicerecord",UiText(UiId::MacroActMic, L"语音聊天")};
    case 24: return {"+left",UiText(UiId::MacroActTurnL, L"左转")};
    case 25: return {"+right",UiText(UiId::MacroActTurnR, L"右转")};
    case 26: return {"thirdpersonshoulder",UiText(UiId::MacroActThird, L"第三人称")};
    case 27: return {"firstperson",UiText(UiId::MacroActFirst, L"第一人称")};
    case 28: return {"spec_next",UiText(UiId::MacroActTakeover, L"闲置接管")};
    case 29: return {UseMeds,UiText(UiId::MacroActMeds, L"一键吃药")};
    case 30: return {QuickMelee,UiText(UiId::MacroActMelee, L"快速近战")};
    default: return { "", L"" };
    }
}

const wchar_t* WaitHint(const char* command) {
    if (!strcmp(command,UseMeds)) return UiText(UiId::MacroMedsHint, L"药品就绪即用，切回原武器");
    if (!strcmp(command,QuickMelee)) return UiText(UiId::MacroMeleeHint, L"近战就绪即砍一刀，切回主武器");
    if (!_stricmp(command,"spec_next")) return UiText(UiId::MacroTakeoverHint, L"接在闲置后，等人机接手再接管");
    return nullptr;
}
bool Adaptive(const Macro& macro) {
    for (int i=0;i<macro.count;++i)
        if (WaitHint(macro.steps[i].command)) return true;
    return false;
}

const wchar_t* NameOf(const Step& step, wchar_t (&fallback)[192]) {
    if (step.key) return KeyName(step.key);
    for (int i=0; i<NumActions; ++i) {
        const auto a = GameAction(i);
        if (!_stricmp(step.command, a.cmd)) return a.label;
    }
    MultiByteToWideChar(CP_UTF8, 0, step.command, -1, fallback, _countof(fallback));
    return fallback;
}
const wchar_t* ModeName(Mode mode) {
    switch ((int)mode) {
    case 0: return UiText(UiId::MacroModeOnce, L"执行一次");
    case 1: return UiText(UiId::MacroModeHold, L"按住循环");
    case 2: return UiText(UiId::MacroModeToggle, L"再次按下停止");
    case 3: return UiText(UiId::MacroModeCount, L"指定次数");
    case 4: return UiText(UiId::MacroModeLanding, L"按住落地触发");
    default: return L"";
    }
}
const wchar_t* FieldName(Field field) {
    switch ((int)field) {
    case 0: return UiText(UiId::MacroFieldName, L"宏名称");
    case 1: return UiText(UiId::MacroFieldCommand, L"游戏控制台命令");
    case 2: return UiText(UiId::MacroFieldStart, L"开始");
    case 3: return UiText(UiId::MacroFieldDuration, L"按住");
    case 4: return UiText(UiId::MacroFieldJitter, L"开始抖动");
    case 5: return UiText(UiId::MacroFieldHoldJitter, L"时长抖动");
    case 6: return UiText(UiId::MacroFieldGap, L"循环间隔");
    case 7: return UiText(UiId::MacroFieldGapJitter, L"间隔抖动");
    case 8: return UiText(UiId::MacroFieldTimes, L"执行次数");
    default: return L"";
    }
}

const wchar_t* FilterName(Act a, int v, Team team) {
    if (!v) return UiText(UiId::MacroAny, L"不限");
    if (a==Act::Team) return v==1 ? UiText(UiId::MacroSurvivor, L"生还者") : UiText(UiId::MacroInfected, L"感染者");
    if (a==Act::State) return v==1 ? UiText(UiId::MacroUp, L"未倒地") : UiText(UiId::MacroDown, L"已倒地");
    if (a==Act::Server) return v==1 ? UiText(UiId::MacroLocal, L"本地主机") : UiText(UiId::MacroRemote, L"远程服务器");
    if (a==Act::Weapon) {
        switch (v-1) {
    case 0: return UiText(UiId::MacroWeaponPrimary, L"主武器");
    case 1: return UiText(UiId::MacroWeaponSide, L"副武器");
    case 2: return UiText(UiId::MacroWeaponMelee, L"近战");
    case 3: return UiText(UiId::MacroWeaponHand, L"手枪");
    case 4: return UiText(UiId::MacroWeaponShot, L"霰弹枪");
    case 5: return UiText(UiId::MacroWeaponRifle, L"步枪");
    case 6: return UiText(UiId::MacroWeaponSmg, L"冲锋枪");
    case 7: return UiText(UiId::MacroWeaponSniper, L"狙击枪");
    case 8: return UiText(UiId::MacroWeaponBomb, L"投掷物");
    case 9: return UiText(UiId::MacroGunRapid, L"手枪连射");
    case 10: return UiText(UiId::MacroGunTopUp, L"霰弹枪补弹");
        }
    }
    if (a==Act::Actor) {
        static constexpr const wchar_t* humans[] = {L"Nick",L"Rochelle",L"Coach",L"Ellis",L"Bill",L"Zoey",L"Francis",L"Louis"};
        static constexpr const wchar_t* infected[] = {L"Smoker",L"Boomer",L"Hunter",L"Spitter",L"Jockey",L"Charger",L"Witch",L"Tank"};
        return team==Team::Infected ? infected[v-1] : humans[v-1];
    }
    return L"";
}

void ChordText(const Chord& chord,wchar_t (&text)[160]) {
    *text = 0;
    if (!chord.size) wcscpy_s(text,UiText(UiId::MacroUnbound, L"未绑定"));
    for (int i=0; i<chord.size; ++i) {
        if (i) wcsncat_s(text,L" + ",_TRUNCATE);
        wcsncat_s(text,KeyName(chord.keys[i]),_TRUNCATE);
    }
}
}
