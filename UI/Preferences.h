#pragma once

void InitializePreferences(float baseDpiScale);
void DrawPreferencesWindow(bool* p_open);

bool IsAutoFitEnabled();
void SetAutoFitEnabled(bool enabled);

int GetPlotPalette();
void SetPlotPalette(int palette);