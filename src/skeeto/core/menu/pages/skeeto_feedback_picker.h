#pragma once
#include <Windows.h>

struct MenuPagePaint;

// Poll the dialog and play queued previews before the game's HUD pass.
void FeedbackPickerPump();
void FeedbackPickerPreviewPump();

void FeedbackPickerDigit(int digit);
bool FeedbackPickerKey(DWORD vk);
int FeedbackPickerPageCount();
void FeedbackPickerPreparePage();
void FeedbackPickerPaint(MenuPagePaint& ui);
