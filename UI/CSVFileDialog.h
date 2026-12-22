#pragma once

#include <vector>
#include "../Core/CSVReader.h"
#include "../Core/SignalProcessing.h"

enum class CSVLoadResult
{
    Cancelled,
    Loaded,
    NeedsSampleRate,
    Error
};

enum class CSVExportResult
{
    Cancelled,
    Exported,
    Error
};

CSVLoadResult OpenCSVFile(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels
);

CSVExportResult ExportCurrentSignalCSV(
    const SignalData& signal,
    const std::vector<char>& selectedChannels
);

bool ReloadLastCSVFile(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    double& samplingRate,
    bool& signalProcessingNeedsUpdate,
    bool& showLoadError
);

void DrawSampleRateDialog(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    double& samplingRate,
    bool& signalProcessingNeedsUpdate,
    bool& showLoadError
);
