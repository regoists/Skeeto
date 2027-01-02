#pragma once
#include "clientux/combat/skeeto_hit_feedback.h"
#include <Windows.h>
#include <atomic>
#include "ui_main/skeeto_mainui_background.h"

#include "menu/shell/skeeto_menu_navigate.h"
extern bool g_feedbackCatalogRecoveryDone;
extern bool g_feedbackCatalogRecoveryRunning;
extern DWORD g_feedbackCatalogReadAt;
extern int g_feedbackCatalogMountState;
extern bool g_optFeedbackWorkshopRecovery;

bool DlcEngineGlobTried();
bool DlcStyleLimitPending();
bool DlcEnsureCatalog(const char* root, bool menu);
bool DlcCatalogRecoveryBegin();
int DlcCatalogRecoveryPump();
void DlcCatalogRecoveryCancel();
void DlcAllowEngineGlobAgain();
int DlcOpenSelectedStyleFiles();
bool DlcSelectedStyleMissing();
bool DlcEngineCatalogReady();
void DlcNoteGameSearchPath();
struct DlcCatalog;
const DlcCatalog* DlcGetCatalog();
int DlcLastEngineJsonCount();
int DlcLastReloadMs();
