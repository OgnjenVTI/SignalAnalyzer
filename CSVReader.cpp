
#include "CSVReader.h"

#include <fstream>
#include <sstream>
#include <stdexcept>

// Loads CSV file
bool CSVReader::LoadFile(const std::string& filePath)
{
    std::ifstream file(filePath);

    if (!file.is_open())
        return false;

    timeData.clear();
    channels.clear();

    std::string line;

    // Read header
    if (!std::getline(file, line))
        return false;

    std::stringstream headerStream(line);
    std::string columnName;

    std::vector<std::string> headers;

    while (std::getline(headerStream, columnName, ','))
    {
        headers.push_back(columnName);
    }

    if (headers.size() < 2 || headers[0] != "Time")
        return false;

    // Create channels
    for (size_t i = 1; i < headers.size(); i++)
    {
        SignalChannel channel;
        channel.name = headers[i];

        channels.push_back(channel);
    }

    // Read data rows
    while (std::getline(file, line))
    {
        std::stringstream lineStream(line);
        std::string value;

        std::vector<double> row;

        while (std::getline(lineStream, value, ','))
        {
            try
            {
                row.push_back(std::stod(value));
            }
            catch (...)
            {
                return false;
            }
        }

        if (row.size() != headers.size())
            return false;

        timeData.push_back(row[0]);

        for (size_t i = 1; i < row.size(); i++)
        {
            channels[i - 1].samples.push_back(row[i]);
        }
    }

    return !timeData.empty();
}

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
    return static_cast<int>(timeData.size());
}

// Returns channel count
int CSVReader::GetChannelCount() const
{
    return static_cast<int>(channels.size());
}
