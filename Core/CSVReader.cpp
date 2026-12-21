
#include "CSVReader.h"

#include <fstream>
#include <sstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <limits>

// ============================================================
// Helper functions
// ============================================================

// Remove whitespace from both ends
static std::string Trim(const std::string& value)
{
    const size_t first = value.find_first_not_of(" \t\r\n");

    if (first == std::string::npos)
        return "";

    const size_t last = value.find_last_not_of(" \t\r\n");

    return value.substr(first, last - first + 1);
}

// Convert string to lowercase
static std::string ToLower(std::string value)
{
    std::transform(
        value.begin(),
        value.end(),
        value.begin(),
        [](unsigned char c)
        {
            return static_cast<char>(std::tolower(c));
        });

    return value;
}

// Split a line while respecting CSV quotes
static std::vector<std::string> SplitLine(
    const std::string& line,
    char delimiter,
    bool& valid)
{
    std::vector<std::string> values;

    std::string value;
    bool insideQuotes = false;

    valid = true;

    for (size_t i = 0; i < line.size(); i++)
    {
        char c = line[i];

        if (c == '"')
        {
            if (insideQuotes && i + 1 < line.size()
                && line[i + 1] == '"')
            {
                value += '"';
                i++;
            }
            else
            {
                insideQuotes = !insideQuotes;
            }
        }
        else if (c == delimiter && !insideQuotes)
        {
            values.push_back(Trim(value));
            value.clear();
        }
        else
        {
            value += c;
        }
    }

    if (insideQuotes)
    {
        valid = false;
        return {};
    }

    values.push_back(Trim(value));

    return values;
}

// Check whether a string represents a valid number
static bool IsNumeric(const std::string& value)
{
    if (value.empty())
        return false;

    try
    {
        size_t position = 0;

        const double number = std::stod(value, &position);

        return position == value.size()
            && std::isfinite(number);
    }
    catch (...)
    {
        return false;
    }
}

// Convert string to double
static bool ParseNumber(
    const std::string& value,
    double& result,
    bool decimalComma)
{
    std::string normalized = Trim(value);

    if (normalized.empty())
        return false;

    if (decimalComma)
    {
        std::replace(
            normalized.begin(),
            normalized.end(),
            ',',
            '.');
    }

    try
    {
        size_t position = 0;

        result = std::stod(normalized, &position);

        return position == normalized.size()
            && std::isfinite(result);
    }
    catch (...)
    {
        return false;
    }
}

// Check whether a field represents a time column
static bool IsTimeColumn(const std::string& name)
{
    const std::string normalized = ToLower(Trim(name));

    return normalized == "time"
        || normalized == "timestamp"
        || normalized == "time_s"
        || normalized == "time_sec"
        || normalized == "time_seconds"
        || normalized == "time_ms"
        || normalized == "elapsed_time";
}

// Check whether the first row contains a header
static bool HasHeader(
    const std::vector<std::string>& firstRow)
{
    if (firstRow.empty())
        return false;

    for (const auto& value : firstRow)
    {
        if (!IsNumeric(value))
            return true;
    }

    return false;
}

// Detect delimiter using the first non-empty line
static char DetectDelimiter(const std::string& line)
{
    const std::vector<char> delimiters = {
        ',',
        ';',
        '\t',
        '|'
    };

    char bestDelimiter = ',';
    size_t bestColumnCount = 1;

    for (char delimiter : delimiters)
    {
        bool valid = false;

        const auto values = SplitLine(
            line,
            delimiter,
            valid);

        if (valid && values.size() > bestColumnCount)
        {
            bestColumnCount = values.size();
            bestDelimiter = delimiter;
        }
    }

    return bestDelimiter;
}

// ============================================================
// CSVReader
// ============================================================

bool CSVReader::LoadFile(const std::string& filePath)
{
    // Clear previous data
    timeData.clear();
    channels.clear();

    std::ifstream file(filePath, std::ios::binary);

    if (!file.is_open())
        return false;

    // --------------------------------------------------------
    // Read file lines
    // --------------------------------------------------------

    std::vector<std::string> lines;

    std::string line;

    while (std::getline(file, line))
    {
        line = Trim(line);

        if (!line.empty())
            lines.push_back(line);
    }

    file.close();

    if (lines.empty())
        return false;

    // --------------------------------------------------------
    // Remove UTF-8 BOM
    // --------------------------------------------------------

    if (lines[0].size() >= 3
        && static_cast<unsigned char>(lines[0][0]) == 0xEF
        && static_cast<unsigned char>(lines[0][1]) == 0xBB
        && static_cast<unsigned char>(lines[0][2]) == 0xBF)
    {
        lines[0].erase(0, 3);
    }

    // --------------------------------------------------------
    // Detect delimiter
    // --------------------------------------------------------

    const char delimiter = DetectDelimiter(lines[0]);

    // --------------------------------------------------------
    // Parse first row
    // --------------------------------------------------------

    bool valid = false;

    const auto firstRow = SplitLine(
        lines[0],
        delimiter,
        valid);

    if (!valid || firstRow.empty())
        return false;

    const size_t columnCount = firstRow.size();

    if (columnCount == 0)
        return false;

    // --------------------------------------------------------
    // Detect header
    // --------------------------------------------------------

    const bool hasHeader = HasHeader(firstRow);

    // Decimal comma is supported when it does not conflict
    // with the selected delimiter.
    const bool decimalComma =
        delimiter == ';' || delimiter == '\t' || delimiter == '|';

    // --------------------------------------------------------
    // Identify time column
    // --------------------------------------------------------

    int timeColumn = -1;

    if (hasHeader)
    {
        for (size_t i = 0; i < firstRow.size(); i++)
        {
            if (IsTimeColumn(firstRow[i]))
            {
                if (timeColumn != -1)
                    return false;

                timeColumn = static_cast<int>(i);
            }
        }
    }

    // --------------------------------------------------------
    // Create channels
    // --------------------------------------------------------

    for (size_t i = 0; i < columnCount; i++)
    {
        if (static_cast<int>(i) == timeColumn)
            continue;

        SignalChannel channel;

        if (hasHeader)
        {
            channel.name = firstRow[i];

            if (channel.name.empty())
                channel.name = "Channel " +
                std::to_string(channels.size() + 1);
        }
        else
        {
            channel.name = "Channel " +
                std::to_string(channels.size() + 1);
        }

        channels.push_back(channel);
    }

    if (channels.empty())
        return false;

    // --------------------------------------------------------
    // Determine first data row
    // --------------------------------------------------------

    const size_t firstDataRow = hasHeader ? 1 : 0;

    if (firstDataRow >= lines.size())
    {
        channels.clear();
        return false;
    }

    // --------------------------------------------------------
    // Read data
    // --------------------------------------------------------

    for (size_t rowIndex = firstDataRow;
        rowIndex < lines.size();
        rowIndex++)
    {
        bool rowValid = false;

        const auto row = SplitLine(
            lines[rowIndex],
            delimiter,
            rowValid);

        // Check row structure
        if (!rowValid || row.size() != columnCount)
        {
            timeData.clear();
            channels.clear();
            return false;
        }

        std::vector<double> numericRow;

        numericRow.reserve(columnCount);

        // Convert all values to double
        for (const auto& value : row)
        {
            double number = 0.0;

            if (!ParseNumber(value, number, decimalComma))
            {
                timeData.clear();
                channels.clear();
                return false;
            }

            numericRow.push_back(number);
        }

        // Read actual time values if available
        if (timeColumn >= 0)
        {
            timeData.push_back(
                numericRow[static_cast<size_t>(timeColumn)]);
        }

        // Read signal channels
        size_t channelIndex = 0;

        for (size_t columnIndex = 0;
            columnIndex < numericRow.size();
            columnIndex++)
        {
            if (static_cast<int>(columnIndex) == timeColumn)
                continue;

            channels[channelIndex].samples.push_back(
                numericRow[columnIndex]);

            channelIndex++;
        }
    }

    // --------------------------------------------------------
    // Validate final data
    // --------------------------------------------------------

    if (channels.empty())
        return false;

    if (channels[0].samples.empty())
    {
        timeData.clear();
        channels.clear();
        return false;
    }

    const size_t expectedSamples =
        channels[0].samples.size();

    for (const auto& channel : channels)
    {
        if (channel.samples.size() != expectedSamples)
        {
            timeData.clear();
            channels.clear();
            return false;
        }
    }

    if (!timeData.empty() &&
        timeData.size() != expectedSamples)
    {
        timeData.clear();
        channels.clear();
        return false;
    }

    return true;
}

// ============================================================
// Getters
// ============================================================

// Returns time data
const std::vector<double>& CSVReader::GetTimeData() const
{
    return timeData;
}

// Returns channels
const std::vector<SignalChannel>& CSVReader::GetChannels() const
{
    return channels;
}

// Returns sample count
int CSVReader::GetSampleCount() const
{
    if (channels.empty())
        return 0;

    return static_cast<int>(channels[0].samples.size());
}

// Returns channel count
int CSVReader::GetChannelCount() const
{
    return static_cast<int>(channels.size());
}
