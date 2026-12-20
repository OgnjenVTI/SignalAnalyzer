#pragma once

#include <vector>
#include "../Core/CSVReader.h"

bool OpenCSVFile(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels
);