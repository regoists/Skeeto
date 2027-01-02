#pragma once

// Menu and console changes schedule a save. Loading a configuration does not.
void RadarUserChanged();
void RadarConsoleStatus();
bool RadarRequestEdit(unsigned label);
void RadarCancelEditRequest();
void RadarPumpEditRequest();
