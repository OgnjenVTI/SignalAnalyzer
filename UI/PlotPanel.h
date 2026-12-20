#pragma once

#include <vector>
#include "../Core/CSVReader.h"

void DrawPlotPanel(
    const std::vector<double>& timeData,
    const std::vector<SignalChannel>& channels,
    const std::vector<char>& selectedChannels
);