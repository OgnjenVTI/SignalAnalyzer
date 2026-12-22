#pragma once

#include <vector>
#include "CSVReader.h"

enum class SignalDomain
{
    Time,
    Frequency
};

struct SignalData
{
    std::vector<double> xValues;
    std::vector<SignalChannel> channels;
    SignalDomain domain = SignalDomain::Time;
};

class SignalProcessing
{
public:
    void LoadOriginal(
        const std::vector<double>& timeData,
        const std::vector<SignalChannel>& channels,
        double samplingRate
    );

    void Reset();

    void AddLowPassFilter(double cutoffFrequency);
    void AddHighPassFilter(double cutoffFrequency);
    void AddBandPassFilter(double lowCutoffFrequency, double highCutoffFrequency);

    void RemoveDC();

    void Normalize();

    bool ExtractSegment(double startTime, double endTime);

    void FFT();

    const SignalData& GetCurrentSignal() const;

private:
    SignalData originalSignal;
    SignalData currentSignal;

    double samplingRate = 0.0;
};

