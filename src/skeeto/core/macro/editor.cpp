#include "macro/studio.h"
#include "macro/extra_input.h"
#include "macro/skeeto_macro.h"
#include "bus/skeeto_game_window.h"
#include "shared/skeeto_inline_edit.h"
#include <climits>

namespace skmacro::editor {
namespace {
Studio studio;

int Minimum(Field field) { return field==Field::Duration || field==Field::Times ? 1 : 0; }
int Maximum(Field field) { return field==Field::Times ? MaxCount : MaxTime; }
}

int Studio::Span() const {
    if (window) return window;
    const Macro& m=Item();
    int end=m.Length()+(m.mode==Mode::Once?0:m.gap);
    for (int i=0;i<m.count;++i) {
        const auto& s=m.steps[i];
        end=std::max(end,s.at+s.duration+s.jitter+s.durationJitter);
    }
    int step=5;
    while(step*25<end) step*=10;
    return std::max(25,((end+step-1)/step)*step);
}
void Studio::Toast(const wchar_t* text) {
    message=text;
    expire=Now()+3200;
}
void Studio::Touch() {
    dirty=repaint=true;
    preview.origin=0;
}
void Studio::FocusRow(int n) {
    row=std::clamp(n,0,Item().count-1);
    top=std::clamp(top,std::max(0,row-Visible+1),std::min(row,std::max(0,Item().count-Visible)));
    repaint=true;
}
void Studio::Select(int idx) {
    selected=std::clamp(idx,0,std::max(0,(int)book.list.size()-1));
    first=std::clamp(first,std::max(0,selected-3),std::min(selected,std::max(0,(int)book.list.size()-4)));
    top=offset=window=0;
    preview.origin=0;
    FocusRow(0);
}
void Studio::Enter(Pane p) {
    previous=pane;
    pane=p;
    preview.origin=0;
    repaint=true;
    message=nullptr;
    if (p==Pane::Trigger) {
        chord=Item().chord;
        extraKeys=Extended(chord.Main());
        detected=0;
    }
    if (p==Pane::Key) chord={};
    if (p==Pane::Timing || p==Pane::Conditions) { before=Item(); beforeDirty=dirty; }
}
void Studio::Cancel() {
    pasting=false;
    if (pane==Pane::Text) { FinishText(false); return; }
    if (pane==Pane::Trigger && pendingPreset) {
        book.list.pop_back();
        --book.next;
        dirty=beforeDirty;
        Select(beforeSelected);
    }
    if (pane==Pane::Timing || pane==Pane::Conditions) {
        Item()=before;
        dirty=beforeDirty;
    }
    pendingPreset=false;
    if (pane==Pane::Key) Enter(Pane::Action);
    else if (pane!=Pane::Main) Enter(Pane::Main);
    else if (preview.origin) { preview.origin=0; repaint=true; }
    else if (dirty) Enter(Pane::Discard);
    else CloseEditor();
}
void Studio::Insert(Macro& m,bool bind) {
    if (!book.Add(m)) { Toast(UiText(UiId::MacroFull, L"宏库已满")); return; }
    beforeDirty=dirty;
    beforeSelected=selected;
    Select((int)book.list.size()-1);
    Touch();
    if (bind) {
        pendingPreset=true;
        Enter(Pane::Trigger);
        chord={};
    }
}
void Studio::SetAction(const char* command,int key) {
    Macro& m=Item();
    if (addStep) {
        if (m.count==MaxSteps) return;
        int at=std::min(MaxTime,m.Length()+10);
        Step& s=m.steps[m.count++];
        s=Step{};
        s.at=at;
        FocusRow(m.count-1);
        window=offset=0;
    }
    Step& step=Current();
    step.key=key;
    strcpy_s(step.command,command);
    if (WaitHint(step.command)) {
        step.duration=10;
        step.durationJitter=0;
    }
    addStep=false;
    Enter(Pane::Main);
    Touch();
}
int& Studio::Value(Field f) {
    switch(f) {
    case Field::Start: return Current().at;
    case Field::Duration: return Current().duration;
    case Field::Jitter: return Current().jitter;
    case Field::HoldJitter: return Current().durationJitter;
    case Field::Gap: return Item().gap;
    case Field::GapJitter: return Item().gapJitter;
    default: return Item().times;
    }
}

void Studio::BeginText(Field f) {
    field=f;
    int limit=6;
    if(f==Field::Name) { wcscpy_s(input,Item().name); limit=47; }
    else if(f==Field::Command) {
        *input=0;
        if(!addStep) MultiByteToWideChar(CP_UTF8,0,Current().command,-1,input,_countof(input));
        limit=CommandSize-1;
    } else swprintf_s(input,L"%d",Value(f));
    ticket=skedit::Begin(input,limit);
    if(ticket) Enter(Pane::Text);
    else Toast(UiText(UiId::MacroInputBusy, L"文本输入暂不可用"));
}

void Studio::FinishText(bool accept) {
    Pane dest=previous;
    char command[CommandSize]{};
    if (accept) {
        if (field==Field::Name) {
            if (!*input || !input[wcsspn(input,L" \t")]) { Toast(UiText(UiId::MacroMissingName, L"请填写宏名称")); return; }
            wcscpy_s(Item().name,input);
        } else if (field==Field::Command) {
            if (!WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,input,-1,command,sizeof(command),nullptr,nullptr)
                || !ValidCommand(command)) {
                Toast(UiText(UiId::MacroBadCmd, L"请输入一条完整命令，不支持分号、宏递归或单独松开"));
                return;
            }
        } else {
            if (!*input || input[wcsspn(input,L"0123456789")]) {
                Toast(UiText(UiId::MacroDigitsOnly, L"请输入非负整数"));
                return;
            }
            int n=_wtoi(input);
            if(n<Minimum(field) || n>Maximum(field)) {
                Toast(UiText(UiId::MacroBadTime, L"数值超出范围，时长至少为 1 ms，最大为 120000 ms"));
                return;
            }
            Value(field)=n;
        }
        Touch();
    }
    skedit::End(ticket);
    ticket=0;
    if(accept && field==Field::Command) SetAction(command,0);
    else { pane=dest; repaint=true; message=nullptr; }
}

void Studio::PushKey(int key) {
    if(!Bindable(key) && !(pane==Pane::Trigger && Extended(key))) return;
    if(chord.Has(key)) {
        int n=0;
        for(int i=0;i<chord.size;++i) if(chord.keys[i]!=key) chord.keys[n++]=chord.keys[i];
        chord.size=n;
    } else if(!chord.Append(key)) {
        Toast(UiText(UiId::MacroChordLimit, L"最多 12 键，滚轮只能作为最后一个键"));
    }
    repaint=true;
}

void Studio::Save() {
    for (int i=0;i<(int)book.list.size();++i) {
        if (!ValidMacro(book.list[i])) {
            Select(i);
            Toast(UiText(UiId::MacroInvalid, L"请检查此宏的内容"));
            return;
        }
        if (Conflict(book,i)>=0) {
            Select(i);
            Toast(UiText(UiId::MacroConflict, L"触发键和条件重复，请修改绑定或停用其中一条宏"));
            return;
        }
    }
    if (!storage::Writable()) { Toast(UiText(UiId::MacroBadFile, L"无法读取 current.json，已保留原文件")); return; }
    if (!Apply(book)) { Toast(UiText(UiId::MacroBusy, L"正在保存或处理剪贴板，请稍后再试")); return; }
    preview.origin=0;
    dirty=false;
    repaint=true;
    Toast(UiText(UiId::MacroSaving, L"已应用，正在保存…"));
}

void Studio::PreviewStart() {
    if (preview.origin) { preview.origin=0; repaint=true; return; }
    preview.origin=Now();
    preview.seed=(unsigned)preview.origin|1u;
    preview.repeat=0;
    preview.cycle.Plan(Item(),preview.seed);
    // Stretch short sequences so the user can actually see a 2 ms slot tap.
    preview.speed=std::clamp(1400/std::max(1,preview.cycle.length),1,30);
    repaint=true;
}
void Studio::Zoom(int delta,int anchor) {
    int pivot=offset+Delta(anchor-GridX);
    int old=Span();
    window=std::clamp(delta>0 ? old/2 : old*2,10,480000);
    offset=std::clamp(pivot-Delta(anchor-GridX),0,std::max(0,480000-window));
    repaint=true;
}

void Studio::DragTo(int x,int y) {
    if (drag.start.act==Act::Nothing) return;
    int dx=x-drag.x;
    if (!drag.moved && std::abs(dx)<3 && std::abs(y-drag.y)<3) return;
    drag.moved=true;
    if (drag.start.act==Act::Bar || drag.start.act==Act::Pan) {
        int d=(int)std::lround(dx*(double)drag.span/GridW);
        window=drag.span;
        if (drag.start.act==Act::Pan) {
            offset=std::clamp(drag.original-d,0,std::max(0,480000-window));
            repaint=true;
            return;
        }
        Step& s=Item().steps[drag.start.index];
        if (drag.resize) s.duration=std::clamp(drag.original+d,1,MaxTime);
        else s.at=std::clamp(drag.original+d,0,MaxTime);
        Touch();
    }
}

void Open(const Library& lib,bool resume) {
    if (!resume) {
        studio.book=lib;
        studio.example=Preset(1,studio.original);
        studio.dirty=false;
        studio.pendingPreset=studio.addStep=studio.pasting=false;
        studio.Select(studio.selected);
    }
    studio.Enter(Pane::Main);
    if (!storage::Writable()) studio.Toast(UiText(UiId::MacroBadFile,L"无法读取 current.json，已保留原文件"));
    ResetView();
}
void Suspend() {
    if (studio.ticket) { skedit::End(studio.ticket); studio.ticket=0; }
    studio.drag={};
    studio.preview.origin=0;
    studio.pane=Pane::Main;
    studio.repaint=true;
}
void End() {
    Suspend();
    studio.book.list.clear();
    ReleaseView();
}
void Back() { studio.Cancel(); }

void Recorded(const Take& take) {
    if (!take.count) { studio.Toast(UiText(UiId::MacroNoInput, L"没有录到动作，已保留原时间轴")); return; }
    Macro& m=studio.Item();
    m.count=take.count;
    std::copy_n(take.steps,m.count,m.steps);
    studio.Select(studio.selected);
    studio.Touch();
    studio.Toast(UiText(UiId::MacroRecorded, L"录制完成，检查时间轴后保存"));
}

void Notify(storage::Result result,Macro& item) {
    using storage::Result;
    if (result==Result::Imported || result==Result::Invalid) {
        if (!studio.pasting) return;
        studio.pasting=false;
    }
    switch(result) {
    case Result::Imported:
        studio.Insert(item,false);
        studio.Toast(UiText(UiId::MacroPasted, L"已导入，当前停用。请先检查内容。"));
        break;
    case Result::Copied: studio.Toast(UiText(UiId::MacroCopied, L"已复制此宏的 JSON")); break;
    case Result::Saved: studio.Toast(UiText(UiId::MacroSaved, L"保存成功")); break;
    case Result::SaveFailed: studio.Touch(); studio.Toast(UiText(UiId::MacroFailed, L"写入失败，请检查 macros 文件夹后重新保存")); break;
    case Result::CopyFailed: studio.Toast(UiText(UiId::MacroNoClipboard, L"无法访问剪贴板")); break;
    case Result::Invalid: studio.Toast(UiText(UiId::MacroBadJSON, L"剪贴板内容不是有效的 Skeeto 宏")); break;
    default: break;
    }
}
void Present(int width,int height) {
    Draw(studio,width,height);
    if (!extra::Listen(studio.pane==Pane::Trigger ? extra::Watch::Capture : extra::Watch::Off))
        studio.Toast(UiText(UiId::MacroExtraUnavailable, L"扩展键监听不可用，请先用鼠标驱动映射到普通键。"));
}
}

void skmacro::DrawEditor(int width,int height) { editor::Present(width,height); }
