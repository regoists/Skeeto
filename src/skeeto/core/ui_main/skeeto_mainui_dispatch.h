#pragma once

void MainUiConsumeExpertPending();
void MainUiQuickTestLoadoutLevelInit(const char* mapName);
void MainUiQuickTestLoadoutPump();

enum class MainUiInputPause {
	HomeOnly, WithEditor, ModeChange, LeaveMenu,
	ReseedKeys,   // Preserve a drag across binding refresh or dialog reactivation.
	CancelPress,  // Drop a click on a replaced page or quit request without re-sampling held keys.
};
void MainUiInterruptInput(MainUiInputPause reason);

// Stable values used by the mainmenu status command.
enum MainUiNotice : int {
	MainUiNoNotice = 0,
	MainUiNativeError = 1,
	MainUiInvalidInput = 2,
	MainUiQueueBusy = 3,
	MainUiProfileApplied = 4,
	MainUiIoError = 5
};

// Synchronous actions replace the current notice. Background successes leave it intact.
enum class MainUiOperation { Command, Native, HubRequest, ProfileImport };
enum class MainUiServiceResult;
void MainUiReportAction(MainUiOperation operation, bool ok);
void MainUiReportService(MainUiServiceResult result);

bool MainUiImportHomeProfile(const char* body);
void MainUiPollHomeInput();
// Last registration is also reported by Paint diagnostics on suspended frames.
extern const int& g_mainUiButtonCount;
void MainUiSelectPanel(int panel);
