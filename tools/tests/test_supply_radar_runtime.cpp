// Compile the real adapter and exercise the radar lifecycle, live layout editing and artwork decode without a game.
#include "navigation/skeeto_navigation.cpp"
#include <cstdio>
static int calls=0,checks=0,failures=0;
static int laserModelCalls=0,precachedLaser=-1;
int LaserRoundModelKey(){++laserModelCalls;return precachedLaser;}
void* g_engine=nullptr;void* g_entlist=nullptr;
std::atomic<unsigned> g_campaignMapEpoch{0};
void Log(const char*,...){}
int SurfTextWFont(unsigned long,const wchar_t*){return 0;}
void* EntGet(int){++calls;return nullptr;}
void* EntNetworkable(int){++calls;return nullptr;}
void* EntFromHandle(int){++calls;return nullptr;}
int EntHighestIndex(){++calls;return 0;}
int EngLocal(){++calls;return 1;}
bool EngInGame(){++calls;return false;}
bool ListenCampaignFlowPercent(int*){return false;}
const wchar_t* const g_uiEnglishText[static_cast<std::size_t>(UiId::Count)]{};
void SurfColor(int,int,int,int){}
void SurfFill(int,int,int,int){}
void SurfTextAt(unsigned long,int,int,COLORREF,const wchar_t*){}
void SurfDrawTextured(int,int,int,int,int){}
bool SkeetoNavUploadRgba(int,const unsigned char*,int,int){return false;}
bool SkeetoNavTraceLine(const float*,const float*,unsigned,void*,void*,unsigned){return false;}
static void Check(bool value,const char* name){++checks;if(!value){++failures;std::printf("FAIL %s\n",name);}}
using namespace supplyradar;
static void DefaultsAndIsolation(){
    skeeto_nav::RadarResetDefaults();calls=0;
    Tick(100);
    Check(!skeeto_nav::RadarEnabled()&&calls==0,"disabled tick touches no engine/entity producer");
    Check(options::values[options::Enable]==0&&!options::values[options::ItemBase+32]&&options::values[options::ItemBase+34],"defaults: master off, new world supplies off");
    skeeto_nav::RadarSet(0,1);
    Check(skeeto_nav::RadarEnabled()&&mapPending,"enabling requests a map start on the next tick");
    publishedCount=1;phase=1;live=true;
    skeeto_nav::RadarSet(0,-1); // normalized to 0: must clean up exactly like an explicit off
    Check(!skeeto_nav::RadarEnabled()&&!live&&!phase&&!publishedCount&&!mapPending,"normalized close clears the display, scan and pending start");
    Check(!skeeto_nav::RadarItemSupported(10)&&skeeto_nav::RadarItemSupported(22)&&skeeto_nav::RadarItemSupported(23)&&skeeto_nav::RadarItemSupported(32)&&skeeto_nav::RadarItemSupported(34)&&!skeeto_nav::RadarItemSupported(30),"supported labels include pistols and world supplies");
    Check(std::wcslen(skeeto_nav::RadarItemName(34))>0&&std::wcslen(skeeto_nav::RadarItemName(1))>0,"every label has a name");
    Check(!ScanSetting(options::Opacity)&&!ScanSetting(options::Direction)&&!ScanSetting(options::LayoutBase)&&ScanSetting(options::Range)&&ScanSetting(options::ItemBase+3)&&ScanSetting(options::MapMetadata),"only entity-selection settings reset the scan");
}
static void LaserPrecache(){
    skeeto_nav::RadarResetDefaults();ClearMap();
    const auto id=unsigned(supplyradar::items::Label::Laser);
    options::Set(options::ItemBase+id,0);
    PrepareLaserModel(100);
    Check(laserModelCalls==0,"laser filter off never probes the precache");
    options::Set(options::ItemBase+id,1);
    PrepareLaserModel(100);precachedLaser=123;
    PrepareLaserModel(299);
    Check(laserModelCalls==1&&UpgradeLabel(123)==supplyradar::items::Label::None,"unresolved key retries at a bounded cadence without labeling unknown models");
    PrepareLaserModel(300);PrepareLaserModel(600);
    Check(laserModelCalls==2&&UpgradeLabel(123)==supplyradar::items::Label::Laser,"confirmed pickup index works even without model-name lookup");
    Check(UpgradeLabel(124)==supplyradar::items::Label::None,"other upgrade models are not classified as lasers");
    ClearMap();precachedLaser=321;PrepareLaserModel(301);
    Check(laserModelCalls==3&&UpgradeLabel(123)==supplyradar::items::Label::None&&UpgradeLabel(321)==supplyradar::items::Label::Laser,"new map invalidates the model index and retry timer");
    ClearMap();skeeto_nav::RadarResetDefaults();
}
static ClientClass scanClass{};
static int liveLookups=0;
static bool scanDormant=false;
static ClientClass* __fastcall ScanClass(void*,void*){return &scanClass;}
static bool __fastcall ScanDormant(void*,void*){return scanDormant;}
static void* netMethods[8]={nullptr,(void*)&ScanClass,nullptr,nullptr,nullptr,nullptr,nullptr,(void*)&ScanDormant};
static void** fakeNetworkable=netMethods;
static void* __fastcall ScanNetworkable(void*,void*,int){return &fakeNetworkable;}
static void* __fastcall ScanEntity(void*,void*,int){++liveLookups;return nullptr;}
static void* scanMethods[4]={(void*)&ScanNetworkable,nullptr,nullptr,(void*)&ScanEntity};
static void** fakeEntityList=scanMethods;
static void FilteredDiscovery(){
    skeeto_nav::RadarResetDefaults();ClearMap();entities=&fakeEntityList;liveLookups=0;
    Candidate found{};
    const int medical=options::ItemBase+unsigned(supplyradar::items::Label::Medical);
    scanClass.name="CFirstAidKit";options::Set(medical,0);
    Check(!Inspect(40,found)&&liveLookups==0,"disabled fixed-label supplies never resolve an entity");
    options::Set(medical,1);
    Check(!Inspect(40,found)&&liveLookups==1,"enabled fixed-label supplies still resolve the current entity");
    scanDormant=true;
    Check(!Inspect(40,found)&&liveLookups==1,"dormant filter remains in effect");
    scanDormant=false;
    const int laser=options::ItemBase+unsigned(supplyradar::items::Label::Laser);
    options::Set(laser,0);
    options::Set(options::ItemBase+unsigned(supplyradar::items::Label::ExplosiveAmmo),0);
    options::Set(options::ItemBase+unsigned(supplyradar::items::Label::IncendiaryAmmo),0);
    scanClass.name="CBaseUpgradeItem";
    Check(!Inspect(40,found)&&liveLookups==1,"upgrades skip live lookup when all three labels are disabled");
    options::Set(laser,1);
    Check(!Inspect(40,found)&&liveLookups==2,"laser still reaches the live lookup and model classifier");
    scanClass.name="CWeaponSpawn";
    Check(!Inspect(40,found)&&liveLookups==3,"weapon spawn still resolves the live weapon id before filtering");
    entities=nullptr;ClearMap();skeeto_nav::RadarResetDefaults();
}
static void SetBoxes(unsigned id,layout::Box box,layout::Box plate){layout::boxes[id]=layout::automaticBoxes[id]=box;layout::panelBoxes[id]=plate;layout::visualBoxes[id]=box;}
static void LiveEditing(){
    skeeto_nav::RadarResetDefaults();skeeto_nav::RadarSet(0,1);mapPending=false;
    layout::width=1280;layout::height=720;SyncLayoutFromSettings();settingsChanged=false;
    // Selected card 1 starts at x=100, plate 104..196; card 2's plate left edge sits 5 px to the right of it.
    layout::Begin(1); // Begin clears the plates; the painted frame then fills them in
    SetBoxes(1,{100,100,100,40},{104,104,92,16});SetBoxes(2,{300,300,100,40},{109,300,92,16});
    Check(layout::active&&layout::selected==1,"edit starts on the requested item");
    ApplyEditKey(VK_RIGHT);
    Check(layout::items[1].custom==1&&layout::boxes[1].x==105,"arrow key snaps the plate edge to the peer within tolerance");
    Check(layout::GuideVisible(layout::guideX,true),"a snapped axis leaves an alignment guide");
    Check(options::values[options::LayoutBase+4]==0&&!settingsChanged,"draft moves stay out of settings until Enter");
    int draftX=layout::items[1].x;
    ApplyEditKey(VK_OEM_PLUS);
    Check(layout::items[1].scale==105&&options::values[options::LayoutBase+7]==100&&!settingsChanged,"resize stays in the draft too");
    Check(layout::items[1].custom==1&&layout::items[1].x>0&&draftX>0,"position survives a resize");
    // Ctrl (free move) bypasses snapping: one pixel only.
    SetBoxes(1,{100,100,100,40},{104,104,92,16});layout::items[1]={1,draftX,0,105};layout::ResetCursor();
    layout::Key(VK_RIGHT,false,true);
    Check(layout::boxes[1].x==101,"free move ignores alignment");
    // Enter commits the draft; Esc restores the backup.
    int commitX=layout::items[1].x;
    ApplyEditKey(VK_RETURN);
    Check(!layout::active&&options::values[options::LayoutBase+4]==1&&options::values[options::LayoutBase+5]==commitX,"Enter commits the draft layout");
    Check(options::values[options::LayoutBase+7]==105&&settingsChanged,"commit requests a settings save");
    settingsChanged=false;
    int before=options::values[options::LayoutBase+5];
    layout::Begin(1);SetBoxes(1,{100,100,100,40},{104,104,92,16});SetBoxes(2,{300,300,100,40},{109,300,92,16});
    ApplyEditKey(VK_RIGHT);ApplyEditKey(VK_ESCAPE);
    Check(!layout::active&&options::values[options::LayoutBase+5]==before&&layout::items[1].x==before,"Esc cancels and restores the prior layout");
    // Reset key clears the draft item; commit writes the defaults.
    layout::Begin(1);ApplyEditKey('R');
    Check(layout::items[1].custom==0&&options::values[options::LayoutBase+4]==1,"R resets the draft without writing yet");
    EndEdit(true);
    Check(options::values[options::LayoutBase+4]==0&&options::values[options::LayoutBase+7]==100,"commit after R writes the defaults");
    Check(skeeto_nav::ConsumeSettingsChanged()&&!skeeto_nav::ConsumeSettingsChanged(),"save notification is consumed once");
    layout::Begin(1);editCursorShown=true;ClearMap();
    Check(!layout::active&&!live,"map cleanup cancels editing");
    Tick(GetTickCount());
    Check(!editCursorShown,"map cleanup also releases the edit cursor");
    skeeto_nav::RadarResetDefaults();
}
static void MenuDrivenEditStart(){
    // The menu click closes the menu and requests the edit in the same poll, before Tick can set live again.
    skeeto_nav::RadarResetDefaults();skeeto_nav::RadarSet(0,1);mapPending=false;
    layout::width=1280;layout::height=720;
    inSession=true;radarReady=true;live=false;playerValid=true;menuShown=true;
    skeeto_nav::RadarBeginEdit(1);
    Check(layout::active&&layout::selected==1,"edit starts while live is still false from the open menu");
    Check(skeeto_nav::RadarEditing(),"adapter reports editing");
    EndEdit();radarReady=false;
    skeeto_nav::RadarBeginEdit(1);
    Check(!layout::active,"edit is refused when the radar is not configured");
    radarReady=true;configured=true;playerValid=false;
    Check(std::wcscmp(skeeto_nav::RadarStatus(),UiText(UiId::RadarStatusWaiting,L"等待有效玩家"))==0,"status waits for a valid player");
    playerValid=true;live=false;menuShown=true;
    Check(std::wcscmp(skeeto_nav::RadarStatus(),UiText(UiId::RadarStatusWaiting,L"等待有效玩家"))!=0,"an open menu alone does not report a missing player");
    menuShown=false;inSession=false;radarReady=false;live=false;playerValid=false;skeeto_nav::RadarResetDefaults();
}
static void ArtworkAndFonts(){
    unsigned ticks=0,largest=0;
    while(!pixels&&!artFailed&&++ticks<200){unsigned before=decodeOutput;ArtworkStep();if(decodeOutput-before>largest)largest=decodeOutput-before;}
    Check(pixels&&!artFailed&&decodeOutput==classic_hud_artwork::Count*classic_hud_artwork::Stride,"all classic HUD artwork decodes without external assets");
    Check(ticks>2&&largest<=64*1024+4*65535,"artwork decoding is chunked per tick");
    Check(hud_digit_font::Load()&&hud_numeric_font::Load()&&hud_heart_font::Load()&&hud_cat_font::Load(),"private HUD fonts register");
    fontBank[14]=123;uiFontBank[14]=321;radarFontBank[1][14]=456;supplyradar::font=123;
    skeeto_nav::InvalidateFonts();
    Check(!fontBank[14]&&!uiFontBank[14]&&!radarFontBank[1][14]&&!supplyradar::font&&supplyradar::textureDirty,"font invalidation drops handles and rebuilds textures lazily");
    ReleaseArtwork();
    Check(!pixels&&!decodeOutput&&!decodeInput,"closing releases artwork and partial decoding");
    UnloadFonts();
}
static void StatsLine(){
    char text[400]{};unsigned n=skeeto_nav::RadarStats(text,sizeof text);
    Check(n>20&&n<sizeof text&&std::strstr(text,"radar ready=")&&std::strstr(text,"work avg/peak="),"diagnostic line reports state and cost");
}
int main(){DefaultsAndIsolation();LaserPrecache();FilteredDiscovery();LiveEditing();MenuDrivenEditStart();ArtworkAndFonts();StatsLine();std::printf("%d runtime checks, %d failures\n",checks,failures);return failures?1:0;}
