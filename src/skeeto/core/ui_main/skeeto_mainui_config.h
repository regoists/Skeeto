// Main-menu UI persistence only. Startup worker loads before readiness; interactive imports apply on Paint.
// Fixed buffers and copied worker jobs; no game-HUD settings or engine calls.
#pragma once
// One serial Paint-owned scratch area; consumers copy before returning. Startup
// uses it before the early Paint bridge is installed and never overlaps Paint.
static char g_mainUiConfigBody[kMainUiProfileBytes]{};
static MainUiConfigValues MainUiConfigValuesRead(){return {g_optMainMenuUi?1:0,g_mainUiAccent,g_mainUiBackdrop,g_mainUiQuickMode,g_mainUiQuickDifficulty,g_optMainUiRememberServers?1:0,g_optMainUiServerQuery?1:0,g_optMainUiBattleArchive?1:0,g_mainUiBackdropFollow?1:0,g_mainUiBackdropRgb,g_mainUiButtonLimit,g_mainUiShowHints,g_mainUiShowVersion,g_mainUiShowGameName,g_mainUiTextAutoScale,g_mainUiShowLogo,g_mainUiShowAccentLine,g_mainUiShortcuts.fixed?1:0};}
static bool MainUiConfigCapture(char* body) {
 return MainUiConfigWriteProfile(body, MainUiConfigValuesRead());
}
static bool MainUiConfigApply(char* body,bool startup=false) {
 MainUiConfigValues v{};
 if(!MainUiConfigReadProfile(body, v))return false;
 g_mainUiBackdropFollow=v.backdropFollow!=0;g_mainUiBackdropRgb=v.backdropRgb;g_mainUiAccent=v.accent;g_mainUiBackdrop=v.backdrop;g_mainUiQuickMode=v.mode;g_mainUiQuickDifficulty=v.difficulty;
 g_optMainUiRememberServers=v.recent!=0;g_optMainUiServerQuery=v.query!=0;g_optMainUiBattleArchive=v.battles!=0;
 g_mainUiButtonLimit=v.limit;
 g_mainUiShowHints=v.hints!=0;g_mainUiShowVersion=v.version!=0;g_mainUiShowGameName=v.gameName!=0;
 g_mainUiShowLogo=v.logo!=0;g_mainUiShowAccentLine=v.accentLine!=0;g_mainUiTextAutoScale=v.textAutoScale!=0;g_mainUiShortcuts.capture=-1;g_mainUiHotkeySeed=true;
 // Importing an otherwise disabled preset must not hide the UI mid-interaction.
 if(startup){g_optMainMenuUi=v.enabled!=0;g_mainUiShortcuts.fixed=v.fixedShortcuts!=0;}
 else {g_mainUiFlyout=-1;g_mainUiPanel=0;g_mainUiPressed=-1;g_mainUiFocus=208;g_mainUiInputSeed=true;MainUiSettingsChanged();}
 ++g_mainUiTextRevision;return true;
}
static void MainUiConfigStartupLoad(){
 char* body=g_mainUiConfigBody;int status=MainUiServicesReadCurrent(body,kMainUiProfileBytes);
 if(status<0||(status>0&&!MainUiConfigApply(body,true))){g_mainUiNotice=5;MainUiServicesMarkCurrentInvalid();}
}
static void MainUiConfigPersistPump(){
 if(!g_mainUiConfigDirty||(LONG)(GetTickCount()-g_mainUiConfigSaveAt)<0)return;
 char* body=g_mainUiConfigBody;if(MainUiConfigCapture(body)&&MainUiServicesSaveCurrent(body))g_mainUiConfigDirty=false;else g_mainUiConfigSaveAt=GetTickCount()+200u;
}
