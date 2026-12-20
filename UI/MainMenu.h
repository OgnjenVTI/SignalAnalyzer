#pragma once

#include <vector>
#include "../Core/CSVReader.h"

void DrawMainMenu(
    bool& done,
    bool& showSignalsPanel,
    bool& showInfoPanel,
    bool& showPreferences,
    bool& showLoadError,
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    bool& signalProcessingNeedsUpdate
);
