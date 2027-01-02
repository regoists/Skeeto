#pragma once

// The action identity is the resolved slot and its originating flyout. Only
// Paint dispatch changes it, including before a rejected action is traced.
struct MainUiActionSource {
	int action = -1;
	int flyout = -1;
};
extern const MainUiActionSource& g_mainUiActionSource;

// Temporary dialogs may take foreground input. A stock-home request stays
// in native mode. Consume these transitions synchronously on Paint.
bool MainUiAcceptAction(int action);
enum class MainUiDestination { StockHome, Dialog, ServerBrowser };
enum class MainUiPopupSource { Dialog, Controller, CustomCommand };
void MainUiHandOff(MainUiDestination target);
void MainUiExpectPopup(MainUiPopupSource source);
void MainUiPanelFault(const char* gate = nullptr, const char* failure = nullptr);

// Synchronous Paint actions. The caller already owns an explicit menu edge
// or a validated browser reactivation. Never schedule these from a worker.
bool MainUiOpenNative(const char* command);
bool MainUiOpenLobbyPreset(const char* parameter);
bool MainUiNativeFailure(const char* stage);
