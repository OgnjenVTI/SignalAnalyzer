#pragma once

#include <vector>
#include "../Core/CSVReader.h"
#include "../Core/SignalProcessing.h"

void DrawSignalsPanel(
    CSVReader& csvReader,
    SignalProcessing& signalProcessing,
    std::vector<char>& selectedChannels,
    double& samplingRate,
    bool& showLoadError,
    bool& signalProcessingNeedsUpdate
);
