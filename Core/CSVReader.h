#pragma once

#include <string>
#include <vector>

struct SignalChannel
{
    std::string name;
    std::vector<double> samples;
};

class CSVReader
{
public:

    bool LoadFile(const std::string& filePath);

    const std::vector<double>& GetTimeData() const;
    const std::vector<SignalChannel>& GetChannels() const;

    int GetSampleCount() const;
    int GetChannelCount() const;

private:

    std::vector<double> timeData;
    std::vector<SignalChannel> channels;
};
