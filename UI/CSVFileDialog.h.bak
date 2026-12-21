#pragma once

#include <vector>
#include "../Core/CSVReader.h"

enum class CSVLoadResult
{
    Cancelled,
    Loaded,
    Error
};

CSVLoadResult OpenCSVFile(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels
);
