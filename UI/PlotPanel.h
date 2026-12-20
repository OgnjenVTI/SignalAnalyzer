#pragma once

#include "../Core/SignalProcessing.h"
#include <vector>

void DrawPlotPanel(
    const SignalData& signal,
    const std::vector<char>& selectedChannels
);