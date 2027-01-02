#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <Windows.h>
#include "ui_esc/skeeto_escui_layout.h"
#include "shared/ui_ids/escape.generated.h"
#include "settings/skeeto_escmenu_settings.h"

enum class EscUiEditAction{Apply,Cancel,Next,TextZh,TextEn,Action,Parameter,Parent,Enter,Visible,Color,Background,Opacity,Accent,Font,Back,Front,Duplicate,Delete,AddButton,AddText,AddMenu,Defaults,Profile,SaveProfile,LoadProfile,OpenProfiles};
struct EscUiEditItem{UiToken id;const wchar_t* chinese;EscUiEditAction action;};
inline constexpr EscUiEditItem kEscUiEditItems[]={
    {UiId::EscEdApply,L"应用并保存",EscUiEditAction::Apply},
    {UiId::EscEdCancel,L"取消草稿",EscUiEditAction::Cancel},
    {UiId::EscEdNext,L"元素 %d / %d：打开元素列表",EscUiEditAction::Next},
    {UiId::EscEdZh,L"编辑中文文字",EscUiEditAction::TextZh},
    {UiId::EscEdEn,L"Edit English text",EscUiEditAction::TextEn},
    {UiId::EscEdAction,L"动作：%s",EscUiEditAction::Action},
    {UiId::EscEdParameter,L"编辑动作参数",EscUiEditAction::Parameter},
    {UiId::EscEdParent,L"所属菜单：%s",EscUiEditAction::Parent},
    {UiId::EscEdEnter,L"进入这个子菜单编辑",EscUiEditAction::Enter},
    {UiId::EscEdVisible,L"显示：%s",EscUiEditAction::Visible},
    {UiId::EscEdColor,L"文字颜色：%s",EscUiEditAction::Color},
    {UiId::EscEdBackground,L"按钮底色 / 统一配色 / 透明度",EscUiEditAction::Background},
    {UiId::EscEdItemOpacity,L"按钮背景透明度：%s",EscUiEditAction::Opacity},
    {UiId::EscEdAccent,L"悬停边框颜色：%s",EscUiEditAction::Accent},
    {UiId::EscEdFont,L"字号类型：%s",EscUiEditAction::Font},
    {UiId::EscEdBack,L"下移一层 / 导航前移",EscUiEditAction::Back},
    {UiId::EscEdFront,L"上移一层 / 导航后移",EscUiEditAction::Front},
    {UiId::EscEdDuplicate,L"复制元素及子项",EscUiEditAction::Duplicate},
    {UiId::EscEdDelete,L"删除元素及全部子项",EscUiEditAction::Delete},
    {UiId::EscEdAddButton,L"添加按钮",EscUiEditAction::AddButton},
    {UiId::EscEdAddText,L"添加文字",EscUiEditAction::AddText},
    {UiId::EscEdAddMenu,L"添加飞出子菜单",EscUiEditAction::AddMenu},
    {UiId::EscEdDefaults,L"草稿恢复默认布局",EscUiEditAction::Defaults},
    {UiId::EscEdProfile,L"方案槽位：%d / 8",EscUiEditAction::Profile},
    {UiId::EscEdSaveProfile,L"保存草稿到方案槽位",EscUiEditAction::SaveProfile},
    {UiId::EscEdLoadProfile,L"从方案槽位载入草稿",EscUiEditAction::LoadProfile},
    {UiId::EscEdOpenProfiles,L"打开方案文件夹",EscUiEditAction::OpenProfiles},
};

// The control IDs are local to one menu opening. Layout items use [0, kMaxItems).
inline constexpr int kEscThemeFirst=922;
inline constexpr bool EscUiThemeTab(int id) {
    return id>=kEscThemeFirst&&id<kEscThemeFirst+kEscUiThemeCount;
}
inline constexpr int kEscPropertyFirst=300;
inline constexpr const EscUiEditItem* EscUiProperty(int id) {
    return id>=kEscPropertyFirst && id<kEscPropertyFirst+int(_countof(kEscUiEditItems))
        ? &kEscUiEditItems[id-kEscPropertyFirst] : nullptr;
}
inline constexpr int kEscPickerSize=16;
inline constexpr int kEscOpacity=910, kEscInherit=911, kEscUniformOpacity=912;

// A frame borrows the current document. Discard it after an operation that
// changes the document, selection page, picker or native input ownership.
struct EscUiFrame {
    struct Hit {
        int x,y,w,h,id;
        bool Contains(int px,int py) const { return px>=x&&px<x+w&&py>=y&&py<y+h; }
    };
    skesc::Layout& l;
    const bool editing;
    const int theme;
    const float scale,canvas;
    const int ox,oy,cx,cy;
    int mx=-1,my=-1,ux=-1,uy=-1;
    int view[skesc::kMaxItems],count=0,pages=1;
    // Properties + a split opacity row, arrange/snap, themes and four navigation buttons.
    static constexpr int capacity=int(sizeof(kEscUiEditItems)/sizeof(*kEscUiEditItems))+1+2+kEscUiThemeCount+4;
    static_assert(capacity>=kEscPickerSize+3 && capacity>=1+4+12);
    Hit controls[capacity];
    int controlCount=0,hit=-1;
    bool hasResume=false;
    int U(int n) const { return int(n*scale+.5f); }
    int C(int n) const { return int(n*canvas+.5f); }

    EscUiFrame(skesc::Layout& layout,bool editor,int style,int width,int height);
    void Cursor(int px,int py);
    void Collect(int parent,int page);
    void Panel(bool flyout,bool resume,bool presets);
    void Picker(int kind,int page,int choices);
    int HitTest(bool modal,bool busy) const;
    int Focus(int previous) const;
    int StepFocus(int current,int direction) const;
    static Hit Property(int index);
    static Hit OpacityBar(Hit row);
    static Hit Inherit(Hit row);
    static Hit UniformOpacity() { return {160,352,1040,52,kEscUniformOpacity}; }
    int OpacityAt(int drag) const;

    // Paint-thread endpoints are defined with their state in the editor.
    void Interact();
    bool Dispatch(int action);
    void Draw(bool opening,int focused,bool dragging) const;
private:
    void Add(Hit c) { controls[controlCount++]=c; }
    void Press();
    void Drag(bool held);
    void Edit(int action);
    void DrawItem(int index,int focused,bool themed) const;
    void DrawButton(Hit c,const wchar_t* label,int slot,COLORREF ink=RGB(194,225,236)) const;
    void DrawOpacity(Hit row,int opacity,int slot) const;
    void DrawProperties() const;
    void DrawPicker() const;
    void DrawPresets(bool themed) const;
};

// Only pointer offsets and resize intent survive between press and release.
struct EscUiDrag {
    int dx=0,dy=0;
    bool resize=false;
    int guideX=-1,guideY=-1;
    void Start(const EscUiFrame& frame,int index);
    void Move(EscUiFrame& frame,int index,bool* selected,bool snapEnabled);
};
