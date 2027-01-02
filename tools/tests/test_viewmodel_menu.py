"""Compile and execute the real viewmodel descriptor table and digit lookup."""
import _fixture_paths
from pathlib import Path
from test_support.harness import CPP17, CORE, compile_cpp, write_cpp
import subprocess
import tempfile
import unittest
from test_support.harness import block

ROOT = Path(__file__).resolve().parents[2]
from skeeto_core_paths import locate
STUBS = r'''
#define NOMINMAX
#include <Windows.h>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cwchar>
#include <string>
#include <vector>
#include "menu/shell/skeeto_menu_chrome.h"
#include "menu/shell/skeeto_menu_page_paint.h"
#include "menu/shell/skeeto_menu_navigate.h"
#include "menu/shell/skeeto_menu_pages.h"
#include "view/skeeto_viewmodel_runtime.h"

static bool fine=false;
static int heldKey=0,sounds=0;
static DWORD testNow=1000,deadline=0;
static short KeyDown(int key){return (key==heldKey || (fine && key==VK_SHIFT)) ? (short)0x8000 : 0;}
#define GetTickCount() testNow
#define GetAsyncKeyState KeyDown

void EngClientCmd(const char*){++sounds;}
static int g_menuChoiceDigit;
int MenuChoiceDigit(){return g_menuChoiceDigit;}
void MenuClearChoice(){g_menuChoiceDigit=0;}
bool MenuSelectChoice(int digit){g_menuChoiceDigit=digit;EngClientCmd("select");return true;}
static bool g_settingsDirty=false;
void RequestDeferredSettingsSave(uint32_t at) { g_settingsDirty=true;deadline=at; }

static std::vector<std::wstring> painted;
int MenuDesignLineH(){return 26;}
int MenuHintGap(){return 6;}
int SurfWrapDesign(int y,COLORREF,const wchar_t* s,int pad){painted.emplace_back(s);return y+26+pad;}
void MenuPagePaint::Line(int,MenuRowStyle,const wchar_t* s,COLORREF)const{painted.emplace_back(s);}
void MenuPagePaint::Rule()const {}
void MenuPagePaint::Footer(){}
void MenuPagePaint::PageNav(int n){footerPages=n;}

#include "settings/skeeto_viewmodel_settings.cpp"
#include "test_support/settings_capture.h"
// Registry behaviour for one owner: field rows first, then its custom parser.
static void ViewModelSaveSettings(FILE* f) { WriteSettingFieldsForFixture(f, kViewModelFields, static_cast<int>(sizeof(kViewModelFields) / sizeof(kViewModelFields[0]))); }
static void ViewModelResetForTest() { SkeetoSettingsFieldsReset(kViewModelFields, static_cast<int>(sizeof(kViewModelFields) / sizeof(kViewModelFields[0]))); ViewModelSettingsReset(); }
static bool ViewModelLoadSetting(const char* line) {
    const char* eq = strchr(line, '=');
    char key[64]{};
    if (!eq || eq <= line || static_cast<size_t>(eq - line) >= sizeof(key)) return false;
    memcpy(key, line, eq - line);
    float step = 0.f;
    bool known = (!strcmp(key, "viewmodel_move_step") || !strcmp(key, "viewmodel_angle_step"))
        && sscanf(eq + 1, "%f", &step) == 1;
    for (const SkeetoSettingsField& field : kViewModelFields)
        if (field.key && !strcmp(field.key, key)) known = true;
    SkeetoSettingsFieldsLoad(kViewModelFields, static_cast<int>(sizeof(kViewModelFields) / sizeof(kViewModelFields[0])), key, eq + 1, true);
    ViewModelStepLoad(key, eq + 1);
    return known;
}
int g_menuSub=0,g_menuPage=kMenuPageViewModel;
static int g_navMenuSel=0;
static void MenuDiscoverySetAnchor(int){}
static int MenuPageSubCount(int page){return page==kMenuPageViewModel?3:1;}
static int NavMenuPageFirstSetting(int,int){return 0;}
static void RadarMenuEnter(){}
static void Log(const char*,...){}
static skviewmodel::Store g_vmIoStore{};
static std::atomic<int> g_vmJob{0};
static void ViewModelIoQueueSave(const skviewmodel::Store& store){g_vmIoStore=store;g_vmJob=2;}
'''
FIXTURES = r'''
static bool Near(float a,float b){return std::fabs(a-b)<.00001f;}
static bool Zero(skviewmodel::Vec v){return v.x==0&&v.y==0&&v.z==0;}
static void Setup(){
 g_vmStore={};g_vmIoStore={};g_vmBindings[0]={};g_vmBindings[1]={};
 std::strcpy(g_vmBindings[0].model,"models/a.mdl");std::strcpy(g_vmBindings[1].model,"models/a.mdl");
 g_vmBindings[0].checksum=1;g_vmBindings[1].checksum=2;
 g_vmBindings[0].profile=g_vmBindings[1].profile=-1;
 g_vmReady=g_vmWritable=true;g_vmDirty=g_vmIoBusy=g_vmSaveFailed=s_viewModelSettings.enabled=s_viewModelSettings.mirrorEnabled=s_viewModelSettings.mirrorPerModel=g_settingsDirty=g_vmHooked=fine=false;
 g_vmEditSlot=false;g_menuSub=0;g_menuPage=kMenuPageViewModel;s_viewModelSettings.moveStep=.1f;s_viewModelSettings.angleStep=1;MenuClearChoice();
 g_vmJob=0;sounds=0;g_vmStatus=ViewModelStatus::Initial;
}
static bool CheckSettings() {
 s_viewModelSettings={};
 if(g_viewModelSettings.enabled||g_viewModelSettings.mirrorEnabled||g_viewModelSettings.mirrorPerModel)return false;
 if(!Near(g_viewModelSettings.moveStep,.1f)||!Near(g_viewModelSettings.angleStep,1.f))return false;
 if(ViewModelLoadSetting("VIEWMODEL_ENABLED=1")||ViewModelLoadSetting("viewmodel_move_step=bad"))return false;
 if(!ViewModelLoadSetting("viewmodel_enabled=1")||!ViewModelLoadSetting("viewmodel_mirror=0")||
    !ViewModelLoadSetting("viewmodel_mirror_per_model=1")||!ViewModelLoadSetting("viewmodel_move_step=90")||
    !ViewModelLoadSetting("viewmodel_angle_step=-2")||!ViewModelLoadSetting("viewmodel_move_step=nan"))return false;
 FILE* file=tmpfile();
 if(!file)return false;
 ViewModelSaveSettings(file);
 rewind(file);
 s_viewModelSettings={};
 char line[128];
 int count=0;
 while(fgets(line,sizeof(line),file)){
  if(!ViewModelLoadSetting(line)){fclose(file);return false;}
  ++count;
 }
 fclose(file);
 return count==5&&g_viewModelSettings.enabled&&!g_viewModelSettings.mirrorEnabled&&g_viewModelSettings.mirrorPerModel
     &&Near(g_viewModelSettings.moveStep,5.f)&&Near(g_viewModelSettings.angleStep,.01f);
}

int main(int argc,char**argv) {
 if(argc==2&&atoi(argv[1])==14)return CheckSettings()?0:150;
 if(argc!=2)return 90;const int test=atoi(argv[1]);Setup();
 if(test==0){
 using Act=ViewModelMenuAction;
 const Act expected[]={Act::Enabled,Act::Mirror,Act::MirrorModel,Act::Axis,Act::Axis,Act::Axis,Act::Axis,Act::Axis,Act::Axis,
                       Act::MoveStep,Act::AngleStep,Act::Axis,Act::Axis,Act::Axis,Act::Axis,Act::Slot,Act::ResetPosition,Act::ResetRotation};
 using Axis=ViewModelAxis;
 const Axis axes[]={Axis::PosX,Axis::PosY,Axis::PosZ,Axis::Pitch,Axis::Yaw,Axis::Roll,Axis::PivotX,Axis::PivotY,Axis::PivotZ,Axis::Scale};
 int axis=0;
 if(ViewModelMenuPageCount()!=3||sizeof(kViewModelMenuItems)/sizeof(kViewModelMenuItems[0])!=20)return 1;
 for(int page=0;page<2;++page)for(int digit=1;digit<=9;++digit){
  const auto* item=ViewModelMenuItemAt(page,digit);
  if(!item||item->action!=expected[page*9+digit-1]||!item->fallback||!*item->fallback)return 2;
  if(static_cast<size_t>(item->label)>=kUiTextCapacity)return 3;
  if(item->action==Act::Axis && item->axis!=axes[axis++])return 9;
 }

 if(std::wcscmp(kViewModelMenuItems[0].fallback,L"持枪视角调整")!=0)return 4;
 if(ViewModelMenuItemAt(2,1)->action!=ViewModelMenuAction::ResetAll)return 5;
 if(ViewModelMenuItemAt(2,2)->action!=ViewModelMenuAction::Reload)return 5;
 for(int digit=3;digit<=9;++digit)if(ViewModelMenuItemAt(2,digit))return 6;
 const int badPages[]={-1,3,99};for(int page:badPages)if(ViewModelMenuItemAt(page,1))return 7;
 const int badDigits[]={-1,0,10,99};for(int digit:badDigits)for(int page=0;page<3;++page)if(ViewModelMenuItemAt(page,digit))return 8;
 } else if(test==1){
 // Every selectable digit executes the descriptor's action on both pages.
 const int digits[]={4,5,6,7,8,9};
 for(int digit:digits){g_menuSub=0;MenuClearChoice();ViewModelMenuKey(digit);if(MenuChoiceDigit()!=digit)return 10;}
 for(int digit=1;digit<=3;++digit){g_menuSub=1;ViewModelMenuKey(digit);if(MenuChoiceDigit()!=digit)return 11;}
 g_menuSub=0;ViewModelMenuKey(1);if(!g_viewModelSettings.enabled||!g_settingsDirty)return 12;
 ViewModelMenuKey(1);if(g_viewModelSettings.enabled)return 13;
 // Page 0 [9] really selects roll, editing while disabled still persists a profile.
 ViewModelMenuKey(9);ViewModelMenuAdjust(1);
 if(!Near(ViewModelInspect(g_vmEditSlot).pose->rotation.z,1)||!g_vmDirty||g_vmHooked||g_viewModelSettings.enabled)return 14;
 if(sounds!=12)return 15;
 } else if(test==2){
 auto*p=ViewModelEditablePose(g_vmEditSlot);p->position={1,2,3};p->rotation={4,5,6};p->pivot={7,8,9};p->scale=1.5f;p->Rebuild();g_menuSub=1;
 ViewModelMenuKey(8);if(!Zero(p->position)||!Near(p->rotation.x,4)||!Near(p->pivot.x,7)||!Near(p->scale,1.5f))return 20;
 p->position={1,2,3};ViewModelMenuKey(9);if(!Zero(p->rotation)||!Near(p->position.x,1)||!Near(p->pivot.x,7)||!Near(p->scale,1.5f))return 21;
 p->rotation={4,5,6};g_menuSub=2;ViewModelMenuKey(1);if(!Zero(p->position)||!Zero(p->rotation)||!Zero(p->pivot)||!Near(p->scale,1.f)||p->active||!g_vmDirty)return 22;
 ViewModelRequestSave();if(!g_vmIoBusy||g_vmDirty||g_vmJob.load()!=2||g_vmIoStore.count!=1)return 23;
 g_vmIoBusy=false;g_menuSub=2;ViewModelMenuKey(2);if(g_vmReady)return 24;
 } else if(test==3){
 ViewModelMenuKey(4);ViewModelMenuAdjust(1);g_menuSub=1;ViewModelMenuKey(7);
 if(g_vmEditSlot!=1)return 30;
 g_menuSub=0;ViewModelMenuKey(9);ViewModelMenuAdjust(1);
 if(g_vmStore.count!=2||!Near(g_vmStore.records[0].pose.position.x,.1f)||!Near(g_vmStore.records[1].pose.rotation.z,1))return 31;
 g_menuSub=1;ViewModelMenuKey(7);if(g_vmEditSlot||!Near(ViewModelInspect(g_vmEditSlot).pose->position.x,.1f)||!Zero(ViewModelInspect(g_vmEditSlot).pose->rotation))return 32;
 g_vmBindings[1].checksum=1;g_vmBindings[1].profile=-1;g_vmEditSlot=1;ViewModelEditablePose(g_vmEditSlot);
 if(g_vmStore.count!=2||g_vmBindings[0].profile!=g_vmBindings[1].profile)return 33;
 } else if(test==4){
 // Unreadable profile file must remain unwritten; reload can recover after fixes.
 g_vmWritable=false;g_vmStatus=ViewModelStatus::LoadError;ViewModelMenuKey(4);ViewModelMenuAdjust(1);
 if(!g_vmDirty||g_vmStatus!=ViewModelStatus::LoadError)return 40;
 g_menuSub=1;ViewModelRequestSave();if(g_vmIoBusy||g_vmJob.load()!=0||!g_vmDirty)return 41;
 g_menuSub=2;ViewModelMenuKey(2);if(g_vmReady)return 42;
 Setup();ViewModelMenuKey(4);ViewModelMenuAdjust(1);g_menuSub=2;ViewModelMenuKey(2);
 if(!g_vmReady||g_vmStatus!=ViewModelStatus::Busy)return 43;
 g_vmDirty=false;g_vmIoBusy=true;ViewModelMenuKey(2);if(!g_vmReady)return 44;
 } else if(test==5){
 g_menuSub=1;ViewModelMenuKey(1);if(!Near(g_viewModelSettings.moveStep,.1f))return 50;
 MenuClearChoice();ViewModelMenuAdjust(1);
 if(MenuChoiceDigit()||!Near(g_viewModelSettings.moveStep,.1f))return 51;
 ViewModelMenuKey(1);ViewModelMenuAdjust(-1);if(!Near(g_viewModelSettings.moveStep,.02f))return 52;
 s_viewModelSettings.moveStep=5;ViewModelMenuAdjust(1);if(!Near(g_viewModelSettings.moveStep,.001f))return 52;
 fine=true;ViewModelMenuAdjust(1);if(!Near(g_viewModelSettings.moveStep,.002f))return 53;
 ViewModelMenuAdjust(-10000);if(!Near(g_viewModelSettings.moveStep,.001f))return 54;
 fine=false;s_viewModelSettings.angleStep=15;ViewModelMenuKey(2);if(!Near(g_viewModelSettings.angleStep,15))return 55;
 ViewModelMenuAdjust(1);if(!Near(g_viewModelSettings.angleStep,.01f))return 55;
 ViewModelMenuAdjust(-1);if(!Near(g_viewModelSettings.angleStep,15))return 55;
 fine=true;s_viewModelSettings.angleStep=.01f;
 ViewModelMenuAdjust(1);if(!Near(g_viewModelSettings.angleStep,.02f))return 56;
 ViewModelMenuAdjust(100000);if(!Near(g_viewModelSettings.angleStep,15))return 57;
 g_menuSub=0;ViewModelMenuKey(9);s_viewModelSettings.angleStep=1;auto*p=ViewModelEditablePose(g_vmEditSlot);p->rotation.z=179.95f;ViewModelMenuAdjust(1);if(!Near(p->rotation.z,180))return 58;
 p->rotation.z=-179.95f;ViewModelMenuAdjust(-1);if(!Near(p->rotation.z,-180))return 59;
 g_menuSub=1;ViewModelMenuKey(4);p->pivot.y=99.99f;s_viewModelSettings.moveStep=1;ViewModelMenuAdjust(1);if(!Near(p->pivot.y,100))return 60;
 } else if(test==6){
 ViewModelMenuKey(4);ViewModelMenuAdjust(1);ViewModelMenuKey(0);
 if(g_menuPage||g_menuSub||!g_vmIoBusy||g_vmDirty||g_vmJob.load()!=2)return 61;
 Setup();const auto before=MenuChoiceDigit();ViewModelMenuKey(10);ViewModelMenuKey(-1);
 if(MenuChoiceDigit()!=before||sounds)return 62;
 g_vmReady=false;ViewModelMenuAdjust(1);if(g_vmStore.count)return 63;
 } else if(test==7){
 ViewModelMenuKey(7);MenuSubTurn(1);
 if(g_menuSub!=1||MenuChoiceDigit())return 70;
 ViewModelMenuAdjust(1);if(!Zero(ViewModelInspect(g_vmEditSlot).pose->rotation)||!Zero(ViewModelInspect(g_vmEditSlot).pose->pivot))return 71;
 ViewModelMenuKey(3);ViewModelMenuAdjust(1);
 if(!Near(ViewModelInspect(g_vmEditSlot).pose->pivot.x,.1f)||!Zero(ViewModelInspect(g_vmEditSlot).pose->rotation))return 72;
 MenuSubTurn(-1);if(g_menuSub||MenuChoiceDigit())return 73;
 } else if(test==8){
 testNow=1000;ViewModelMenuKey(4);ViewModelMenuAdjust(1);if(g_vmSaveAt!=1750)return 80;
 testNow=1500;ViewModelMenuAdjust(1);if(g_vmSaveAt!=1750)return 81;
 ViewModelRequestSave();testNow=1600;ViewModelMenuAdjust(1);if(g_vmSaveAt!=2350||!g_vmDirty)return 82;
 } else if(test==9){
 g_menuSub=0;ViewModelMenuKey(2);
 if(!g_viewModelSettings.mirrorEnabled||g_viewModelSettings.mirrorPerModel||!g_viewModelSettings.enabled||!g_settingsDirty)return 90;
 ViewModelMenuKey(2);if(g_viewModelSettings.mirrorEnabled||g_viewModelSettings.mirrorPerModel)return 91;
 } else if(test==10){
 g_menuSub=0;ViewModelMenuKey(3);auto* pose=ViewModelInspect(g_vmEditSlot).pose;
 if(!g_viewModelSettings.mirrorPerModel||!pose||!pose->mirror||!g_viewModelSettings.enabled||!g_vmDirty||!g_settingsDirty)return 100;
 const bool global=g_viewModelSettings.mirrorEnabled;ViewModelMenuKey(3);
 if(!g_viewModelSettings.mirrorPerModel||pose->mirror||g_viewModelSettings.mirrorEnabled!=global)return 101;
 ViewModelMenuKey(2);if(g_viewModelSettings.mirrorPerModel||!g_viewModelSettings.mirrorEnabled)return 102;
 } else if(test==11){
 g_vmReady=false;g_menuSub=0;ViewModelMenuKey(3);
 if(g_viewModelSettings.mirrorPerModel||g_vmDirty||g_settingsDirty)return 110;
 g_vmReady=true;g_menuSub=2;ViewModelMenuKey(2);
 if(g_vmReady||g_viewModelSettings.mirrorPerModel)return 111;
 MenuSelectChoice(2);MenuSubTurn(-1);
 if(g_menuSub!=1||MenuChoiceDigit())return 112;
 } else if(test==12){
 s_viewModelSettings.mirrorEnabled=true;s_viewModelSettings.mirrorPerModel=false;
 if(!g_viewModelSettings.GlobalMirrorActive())return 120;
 s_viewModelSettings.mirrorPerModel=true;
 if(g_viewModelSettings.GlobalMirrorActive())return 121;
 s_viewModelSettings.mirrorEnabled=false;s_viewModelSettings.mirrorPerModel=false;
 if(g_viewModelSettings.GlobalMirrorActive())return 122;
 } else if(test==13){
 std::strcpy(g_vmBindings[0].model,"models/v_models/v_smg_ncl1.mdl");
 std::strcpy(g_vmBindings[1].model,"models/v_models/v_smg_ncl2.mdl");g_vmBindings[1].checksum=1;
 auto* p=ViewModelEditablePose(g_vmEditSlot);if(!p||g_vmBindings[0].profile!=g_vmBindings[1].profile)return 130;
 p->position.x=3;g_vmEditSlot=1;
 if(ViewModelInspect(g_vmEditSlot).pose->position.x!=3||g_vmStore.count!=1)return 131;
 } else if(test==15){
 // The first edge applies once. Repeating uses the input clock, including wrap.
 ViewModelMenuKey(4);heldKey=VK_OEM_PLUS;testNow=0xfffffff0u;ViewModelHeldEditPump();
 const auto* pose=ViewModelInspect(false).pose;
 if(!pose||!Near(pose->position.x,.1f)||g_vmSaveAt!=testNow+750u)return 151;
 testNow+=79;ViewModelHeldEditPump();if(!Near(pose->position.x,.1f))return 152;
 testNow++;fine=true;ViewModelHeldEditPump();if(!Near(pose->position.x,.11f))return 153;
 heldKey=VK_SUBTRACT;ViewModelHeldEditPump();if(!Near(pose->position.x,.1f))return 154;
 g_menuPage=kMenuPageRoot;ViewModelHeldEditPump();
 g_menuPage=kMenuPageViewModel;ViewModelHeldEditPump();if(!Near(pose->position.x,.09f))return 155;
 ViewModelMenuKey(3);if(deadline!=testNow+400u||!g_vmDirty)return 156;
 ViewModelMenuKey(0);if(g_menuPage!=kMenuPageRoot||!g_vmIoBusy||g_vmDirty)return 157;
 } else if(test==16){
 MenuChrome chrome{};MenuPagePaint ui{chrome,false};
 g_vmHookFailed=g_vmMirrorConflict=g_vmMirrorFailed=true;
 ViewModelMenuKey(2);
 for(bool english:{false,true}){
  g_uiEnglish=english;
  const ViewModelStatus status[]={ViewModelStatus::MirrorError,ViewModelStatus::MirrorConflict,ViewModelStatus::HookError};
  for(int i=0;i<3;i++){
   g_vmMirrorFailed=(i==0);g_vmMirrorConflict=(i<=1);
   g_menuSub=i;painted.clear();ui.footerPages=0;ViewModelMenuPaint(ui);
   if(painted.empty()||painted.back()!=ViewModelStatusText(status[i])||ui.footerPages!=3)return 161+i;
  }
 }
 g_menuPage=kMenuPageRoot;painted.clear();ViewModelMenuPaint(ui);if(!painted.empty())return 164;
 } else return 91;
 return 0;
}
'''

class ViewmodelMenu(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        source = locate("skeeto_viewmodel_runtime.cpp").read_text(encoding="utf-8-sig")
        # Run the complete page against the production profile owner. Leave out
        # the hooks, engine bindings, and file worker. The queue copies into RAM.
        begin = source.index("static bool g_vmMirrorActive =")
        end = source.index("static void __fastcall Hooked_ViewModelCalc(", begin)
        chunks = [STUBS, source[begin:end], '#include "menu/pages/skeeto_viewmodel_menu.cpp"']
        menu_input = locate("skeeto_menu_input_runtime.cpp").read_text(encoding="utf-8-sig")

        # Viewmodel navigation must never enter the filter or leave the kill HUD.
        chunks.append("void SupplyScanFilterFreshEntry(){abort();} bool MenuPositionEditing(){return false;} void MenuSetPositionEditing(bool){abort();}")
        for name, owner in (('MenuNavigate', locate("skeeto_menu_route_dispatch.cpp").read_text(encoding="utf-8-sig")), ('MenuSubTurn', menu_input)):
            chunks.append(block(owner,rf"^(?:static )?[^;\n]*\b{name}\([^;]*?\)\s*\{{"))
        chunks.append(FIXTURES)
        cls.temp = tempfile.TemporaryDirectory(prefix="skeeto-viewmodel-menu-")
        out = Path(cls.temp.name)
        cpp = write_cpp(out / "test.cpp", "\n".join(chunks))
        cls.exe = out / "test.exe"
        compile_cpp([cpp, locate("skeeto_settings_registry.cpp"), locate("skeeto_settings_fields.cpp"),
                     locate("skeeto_ui_text.cpp")], cls.exe,
                    flags=(*CPP17, "/W4"), includes=[CORE])

    @classmethod
    def tearDownClass(cls):cls.temp.cleanup()

    def run_case(self,case):
        result=subprocess.run([str(self.exe),str(case)],capture_output=True,text=True)
        self.assertEqual(result.returncode,0,result.stdout+result.stderr)

    def test_real_descriptor_pages_and_input_bounds(self):self.run_case(0)
    def test_every_numeric_selection_and_disabled_roll_edit(self):self.run_case(1)
    def test_page_two_resets_save_and_reload_execute(self):self.run_case(2)
    def test_model_slots_keep_profiles_separate(self):self.run_case(3)
    def test_readonly_error_can_reload_without_writing(self):self.run_case(4)
    def test_steps_cycles_fine_edit_and_limits(self):self.run_case(5)
    def test_return_saves_and_invalid_input_is_inert(self):self.run_case(6)
    def test_page_turn_clears_the_previous_axis(self):self.run_case(7)
    def test_continuous_edits_do_not_postpone_auto_save(self):self.run_case(8)
    def test_global_mirror_toggle_selects_global_mode(self):self.run_case(9)
    def test_model_mirror_toggle_selects_per_model_mode(self):self.run_case(10)
    def test_mirror_modes_require_loaded_current_profile_and_menu_page_selects_action(self):self.run_case(11)
    def test_global_mirror_status_ignores_remembered_value_in_per_model_mode(self):self.run_case(12)
    def test_generated_names_share_current_model_edit(self):self.run_case(13)
    def test_ini_settings_defaults_clamps_and_roundtrip(self):self.run_case(14)
    def test_hold_repeat_shift_wrap_exit_and_deadlines(self):self.run_case(15)
    def test_paint_status_priority_and_page_gate(self):self.run_case(16)

if __name__ == "__main__":unittest.main()
