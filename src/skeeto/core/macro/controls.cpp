#include "macro/studio.h"
#include "shared/ui_ids/macro.generated.h"
#include "macro/skeeto_macro.h"
#include "bus/skeeto_game_window.h"

namespace skmacro::editor {
void Studio::Activate(Hit h) {
    if (pasting && h.act!=Act::Exit) return;
    const int n=h.index;
    Macro& m=Item();
    repaint=true;
    switch (h.act) {
    case Act::Master: book.enabled=!book.enabled; Touch(); break;
    case Act::Save: Save(); break;
    case Act::Exit: case Act::Cancel: Cancel(); break;
    case Act::New: {
        Macro fresh;
        swprintf_s(fresh.name,UiText(UiId::MacroNewName, L"新宏 %02d"),book.next);
        fresh.count=1;
        strcpy_s(fresh.steps[0].command,"+jump");
        Insert(fresh,false);
        break;
    }
    case Act::Pick: Select(n); break;
    case Act::Copy: case Act::Paste:
        if (h.act==Act::Paste && book.list.size()==MaxMacros) { Toast(UiText(UiId::MacroFull,L"宏库已满")); break; }
        if (!storage::Share(h.act==Act::Copy ? &m : nullptr, ResolveGameWindow(GameWindowLookup::Published)))
            Toast(UiText(UiId::MacroBusy,L"正在保存或处理剪贴板，请稍后再试"));
        else pasting=h.act==Act::Paste;
        break;
    case Act::Scroll:
        first=std::clamp(first+n,0,std::max(0,(int)book.list.size()-4));
        break;
    case Act::Preset: {
        Macro p=Preset(n,original);
        Insert(p,true);
        break;
    }
    case Act::Original:
        original=n!=0;
        example=Preset(1,original);
        Toast(original ? UiText(UiId::MacroOrigTip, L"闲置、接管和智能动作不依赖个人键位")
            : UiText(UiId::MacroActionTip, L"预设将使用游戏动作，不依赖个人键位"));
        break;
    case Act::Rename: BeginText(Field::Name); break;
    case Act::Enable: m.enabled=!m.enabled; Touch(); break;
    case Act::Clone: {
        Macro copy=m;
        copy.chord={};
        copy.enabled=false;
        wchar_t suffix[16];
        int limit=int(_countof(copy.name))-1-swprintf_s(suffix,L" · %d",book.next);
        if (IS_HIGH_SURROGATE(m.name[limit-1])) --limit;
        swprintf_s(copy.name,L"%.*s%s",limit,m.name,suffix);
        Insert(copy,false);
        break;
    }
    case Act::Remove: Enter(Pane::Remove); break;
    case Act::Trigger: Enter(Pane::Trigger); break;
    case Act::Timing: Enter(Pane::Timing); break;
    case Act::Filter: Enter(Pane::Conditions); break;
    case Act::Pass: if (!Empty()) { m.pass=!m.pass; Touch(); } break;
    case Act::Record: if (inGame) Enter(Pane::Record); break;
    case Act::Preview: PreviewStart(); break;
    case Act::Bar: case Act::Step: FocusRow(n); break;
    case Act::StepUp: case Act::StepDown: {
        int j=row+(h.act==Act::StepUp ? -1 : 1);
        if(j>=0 && j<m.count) { std::swap(m.steps[row],m.steps[j]); FocusRow(j); Touch(); }
        break;
    }
    case Act::Duplicate:
        if(m.count>=MaxSteps) { Toast(UiText(UiId::MacroMaxSteps, L"每条宏最多 96 个动作")); break; }
        std::move_backward(m.steps+row+1,m.steps+m.count,m.steps+m.count+1);
        m.steps[row+1]=Current();
        m.steps[row+1].at=std::min(MaxTime,Current().at+Current().duration);
        ++m.count;
        FocusRow(row+1);
        Touch();
        break;
    case Act::Delete:
        if(m.count==1) { Toast(UiText(UiId::MacroOneStep, L"请至少保留一个动作，点击动作名称可替换")); break; }
        std::move(m.steps+row+1,m.steps+m.count,m.steps+row);
        --m.count;
        FocusRow(row);
        Touch();
        break;
    case Act::Action: case Act::Add:
        addStep=h.act==Act::Add;
        if(addStep && m.count==MaxSteps) { Toast(UiText(UiId::MacroMaxSteps,L"每条宏最多 96 个动作")); break; }
        Enter(Pane::Action);
        break;
    case Act::StepScroll:
        top=std::clamp(top+n,0,std::max(0,m.count-Visible));
        break;
    case Act::Zoom: Zoom(n,GridX+GridW/2); break;
    case Act::Fit: window=offset=0; break;
    case Act::Edit: BeginText((Field)n); break;
    case Act::Adjust: {
        Field f=(Field)std::abs(n);
        int& v=Value(f);
        int amount=(Down(79)||Down(80))?10:1;
        v=std::clamp(v+(n<0?-amount:amount),f==Field::Duration||f==Field::Times?1:0,f==Field::Times?MaxCount:MaxTime);
        Touch();
        break;
    }
    case Act::SetMode:
        if (HeldMode((Mode)n) && Wheel(m.chord.Main())) {
            Toast(UiText(UiId::MacroNoHold, L"滚轮只能点按，请选择其他执行方式"));
            break;
        }
        m.mode=(Mode)n;
        Touch();
        break;
    case Act::Choose: SetAction(GameAction(n).cmd,0); break;
    case Act::Key: Enter(Pane::Key); break;
    case Act::Command: BeginText(Field::Command); break;
    case Act::Button: PushKey(n); break;
    case Act::Clear: chord={}; break;
    case Act::Pop: if(chord.size) --chord.size; break;
    case Act::Ok:
        if(pane==Pane::Text) { FinishText(true); break; }
        if(pane==Pane::Discard) { CloseEditor(); break; }
        if(pane==Pane::Record) { Record(); break; }
        if(pane==Pane::Key) {
            if (!chord.size) { Toast(UiText(UiId::MacroNeedKey, L"请选择按键")); break; }
            if (m.count+chord.size-(addStep?0:1)>MaxSteps) {
                Toast(UiText(UiId::MacroMaxSteps,L"每条宏最多 96 个动作"));
                break;
            }
            // A chord is just a set of simultaneous, independently editable steps.
            SetAction("",chord.keys[0]);
            if (chord.size>1) {
                std::move_backward(m.steps+row+1,m.steps+m.count,m.steps+m.count+chord.size-1);
                for (int i=1; i<chord.size; ++i) {
                    m.steps[row+i]=Current();
                    m.steps[row+i].key=chord.keys[i];
                }
                m.count+=chord.size-1;
            }
            break;
        }
        if(pane==Pane::Trigger) {
            m.chord=chord;
            if(Wheel(m.chord.Main()) && HeldMode(m.mode)) m.mode=Mode::Once;
            pendingPreset=false;
            Touch();
        } else if(pane==Pane::Remove) {
            book.list.erase(book.list.begin()+selected);
            Select(selected);
            Touch();
        }
        Enter(Pane::Main);
        if (!Empty() && !book.enabled) Toast(UiText(UiId::MacroEnableTip, L"总开关已关闭。启用并保存后即可使用。"));
        break;
    case Act::Team: case Act::State:
        if (SmartWeapon(m.weapon) && (h.act==Act::Team ? (Team)n!=Team::Survivor : (State)n!=State::Standing)) {
            Toast(UiText(UiId::MacroSmartLock,L"智能条件要求未倒地的生还者。请先选择普通武器条件。"));
            break;
        }
        if (h.act==Act::Team) { m.team=(Team)n; m.actor=0; }
        else m.state=(State)n;
        Touch();
        break;
    case Act::Actor: m.actor=n; Touch(); break;
    case Act::Weapon:
        m.weapon=(Weapon)n;
        if (SmartWeapon(m.weapon)) {
            if (m.team!=Team::Survivor) m.actor=0;
            m.team=Team::Survivor;
            m.state=State::Standing;
        }
        Touch();
        break;
    case Act::Server: m.server=(Server)n; Touch(); break;
    case Act::Reset:
        m.team=Team::Any; m.state=State::Any; m.actor=0; m.weapon=Weapon::Any; m.server=Server::Any;
        Touch();
        break;
    default: break;
    }
}
}
