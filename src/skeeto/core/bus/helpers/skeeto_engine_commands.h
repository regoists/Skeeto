#pragma once

void ConEcho(const char* s);
int CmdArgC(const int* cmd);
const char* CmdArg(const int* cmd, int i);
void EngClientCmd(const char* cmd);
void EngClientCmdUnrestricted(const char* cmd);
const char* EngLookupBinding(const char* binding);
