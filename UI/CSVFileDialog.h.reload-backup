#pragma once

#include <vector>
#include "../Core/CSVReader.h"

enum class CSVLoadResult
{
    Cancelled,
    Loaded,
    NeedsSampleRate,
    Error
};

CSVLoadResult OpenCSVFile(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels
);

void DrawSampleRateDialog(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    double& samplingRate,
    bool& signalProcessingNeedsUpdate,
    bool& showLoadError
);
