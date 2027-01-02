#pragma once

#include "view/skeeto_skviewmodel.h"

#include <cstddef>

enum class ViewModelStatus {
    Initial, Loading, Ready, Saving, Saved, Edited, LoadError, SaveError, HookError,
    Capacity, Busy, MirrorError, MirrorConflict
};
enum class ViewModelAxis { PosX, PosY, PosZ, Pitch, Yaw, Roll, PivotX, PivotY, PivotZ, Scale };
enum class ViewModelReset { Position, Rotation, All };

// Paint only. The binding and profile stay owned by the runtime.
struct ViewModelPreview {
    const wchar_t* label;
    const skviewmodel::Pose* pose;
    ViewModelStatus status;
    float Value(ViewModelAxis axis) const;
};

ViewModelPreview ViewModelInspect(bool secondary);
void ViewModelAdjustPose(bool secondary, ViewModelAxis axis, int direction, bool fine);
void ViewModelToggleModelMirror(bool secondary);
void ViewModelResetPose(bool secondary, ViewModelReset part);
void ViewModelRequestReload();
void ViewModelRequestSave();
void ViewModelGamePump(bool editing);

void ViewModelConsoleMirror(int* cmd);

void ViewModelFormatProcessStats(char* line, size_t cap);
void ViewModelFormatMirrorStats(char* line, size_t cap);
void ViewModelFormatScaleStats(char* line, size_t cap);

void ViewModelScaleBones(float (*bones)[3][4], const unsigned* flags, int count, int mask,
    skviewmodel::Vec origin, float scale);
bool ViewModelConflictsWithBuildSlot(void** slot, int buildVmtIndex);
bool ViewModelUpstreamIsBuildHook(void* upstream);