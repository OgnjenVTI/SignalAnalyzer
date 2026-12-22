#pragma once

#include <vector>
#include "../Core/CSVReader.h"
#include "../Core/SignalProcessing.h"

void DrawMainMenu(
    bool& done,
    bool& showSignalsPanel,
    bool& showInfoPanel,
    bool& showPreferences,
    bool& showLoadError,
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    bool& signalProcessingNeedsUpdate,
    const SignalData& currentSignal
);
