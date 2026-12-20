#pragma once

#include <vector>
#include "../Core/CSVReader.h"

void DrawSignalsPanel(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    bool& showLoadError
);