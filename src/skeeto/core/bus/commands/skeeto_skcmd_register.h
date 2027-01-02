#pragma once

// Engine ConCommand registration shared by the early cvar commands and the
// full Skeeto command table. Definitions live in skeeto_skcmd_register.cpp.
void* RegisterEngineCommand(const char* name, void* cb, const char* help);
void RegisterSkeetoMenuCommand();
// Paint only. Registration readiness gates the attempt, never a retry after dispatch.
bool TryIssueDefaultMenuBind();
