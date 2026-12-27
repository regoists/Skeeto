#pragma once
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include "macro/session.h"
#include "shared/skeeto_ui_text.h"
#include <cmath>

namespace skmacro::editor {
constexpr int Width = 1360, Height = 760;
constexpr int Visible = 5, StepY = 344, RowH = 43;
constexpr int GridX = 545, GridEnd = 1288, GridW = GridEnd - GridX;
struct Box {
    int x, y, w, h;
    bool Contains(int px, int py) const { return px >= x && py >= y && px < x+w && py < y+h; }
    int Mid() const { return y+h/2; }
};
enum class Pane { Main, Trigger, Key, Action, Timing, Conditions, Text, Remove, Discard, Record };
enum class Act {
    Nothing, Master, Save, Exit, New, Copy, Paste, Pick, Scroll, Preset, Original,
    Rename, Enable, Clone, Remove, Trigger, Timing, Filter, Pass, Add, Record, Preview,
    Step, Bar, StepUp, StepDown, Duplicate, Delete, Action, StepScroll, Zoom, Fit, Pan,
    Edit, Adjust, SetMode, Choose, Key, Command, Button, Clear, Pop, Cancel, Ok,
    Team, Actor, State, Weapon, Server, Reset, ExtraKeys
};
enum class Field { Name, Command, Start, Duration, Jitter, HoldJitter, Gap, GapJitter, Times };
struct Hit {
    Box box{};
    Act act = Act::Nothing;
    int index = 0;
    const wchar_t* tip = nullptr;
};
struct Layout {
    Hit areas[224]{};
    int count = 0;
    void Add(Box b, Act a, int arg = 0, const wchar_t* tip = nullptr) {
        if (count < 224) areas[count++] = {b,a,arg,tip};
    }
    Hit Find(int x, int y) const {
        for (int i = count-1; i >= 0; --i) if (areas[i].box.Contains(x,y)) return areas[i];
        return {};
    }
};
struct Drag {
    Hit start{};
    int x = 0, y = 0, original = 0, span = 0;
    bool resize = false, moved = false;
};
struct Preview {
    Cycle cycle;
    Time origin = 0;
    int speed = 1;
    int repeat = 0;
    unsigned seed = 1;
};

struct Studio {
    Library book;
    int selected = 0, row = 0, first = 0, top = 0;
    Macro example;
    Macro before;
    int beforeSelected = 0;
    bool beforeDirty = false;
    bool original = true, dirty = false, repaint = true, inGame = false;
    bool pendingPreset = false, addStep = false, pasting = false;
    int window = 0, offset = 0;
    Pane pane = Pane::Main, previous = Pane::Main;
    Chord chord;
    bool extraKeys = false;
    int detected = 0;
    Field field = Field::Start;
    unsigned ticket = 0;
    wchar_t input[192]{};
    const wchar_t* message = nullptr;
    Time expire = 0;
    Drag drag;
    Preview preview;
    Layout layout;
    Macro& Item() { return book.list.empty() ? example : book.list[selected]; }
    const Macro& Item() const { return book.list.empty() ? example : book.list[selected]; }
    Step& Current() { return Item().steps[row]; }
    bool Empty() const { return book.list.empty(); }
    int Span() const;
    int X(int millis) const { return GridX + (int)std::lround((millis-offset) * (double)GridW / Span()); }
    int Delta(int pixels) const { return (int)std::lround(pixels * (double)Span() / GridW); }
    void Touch();
    void FocusRow(int n);
    void Select(int idx);
    void Toast(const wchar_t* text);
    void Enter(Pane p);
    void Cancel();
    void BeginText(Field f);
    void FinishText(bool accept);
    void Insert(Macro& m, bool bind);
    void SetAction(const char* command, int key);
    void Activate(Hit h);
    void Save();
    void PreviewStart();
    void DragTo(int x, int y);
    void Zoom(int delta, int anchor);
    void PushKey(int key);
    int& Value(Field f);
};
struct Action {
    const char* cmd;
    const wchar_t* label;
};
constexpr int DirectActions = 28, NumActions = DirectActions + 3;
Action GameAction(int index);
const wchar_t* WaitHint(const char* command);
bool Adaptive(const Macro& macro);
const wchar_t* NameOf(const Step& step, wchar_t (&fallback)[192]);
const wchar_t* ModeName(Mode mode);
const wchar_t* FieldName(Field field);
const wchar_t* FilterName(Act act, int value, Team team);
void ChordText(const Chord& chord, wchar_t (&text)[160]);
void Paint(Studio& s, unsigned char* bgra, int width, int height);
void Draw(Studio& studio, int w, int h);
void ReleaseView();
}
