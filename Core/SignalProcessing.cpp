#include "SignalProcessing.h"

#include <cmath>
#include <algorithm>
#include <complex>
#include <stdexcept>


void SignalProcessing::LoadOriginal(
    const std::vector<double>& xData,
    const std::vector<SignalChannel>& channels,
    double samplingRate,
    SignalDomain domain,
    bool hasExplicitXAxis
)
{
    if (channels.empty())
        throw std::invalid_argument(
            "No signal channels provided.");

    const size_t sampleCount = channels[0].samples.size();

    if (sampleCount == 0)
        throw std::invalid_argument(
            "Signal contains no samples.");

    for (const auto& channel : channels)
    {
        if (channel.samples.size() != sampleCount)
            throw std::invalid_argument(
                "Signal channels have different sample counts.");
    }

    if (!xData.empty() && xData.size() != sampleCount)
        throw std::invalid_argument(
            "X-axis data and signal sample counts do not match.");

    if (domain == SignalDomain::Frequency && xData.empty())
        throw std::invalid_argument(
            "Frequency-domain data requires an X axis.");

    double effectiveSamplingRate = samplingRate;

    if (domain == SignalDomain::Time && !xData.empty() && sampleCount > 1)
    {
        const double duration = xData.back() - xData.front();

        if (std::isfinite(duration) && duration > 0.0)
            effectiveSamplingRate = (sampleCount - 1) / duration;
    }

    if (domain == SignalDomain::Time &&
        (!std::isfinite(effectiveSamplingRate) ||
         effectiveSamplingRate <= 0.0))
    {
        throw std::invalid_argument(
            "Sampling rate must be greater than zero.");
    }

    this->samplingRate =
        (domain == SignalDomain::Time) ? effectiveSamplingRate : 0.0;

    originalSignal.channels = channels;
    originalSignal.domain = domain;
    originalSignal.hasExplicitXAxis = hasExplicitXAxis;

    if (!xData.empty())
    {
        originalSignal.xValues = xData;
    }
    else
    {
        originalSignal.xValues.resize(sampleCount);

        for (size_t i = 0; i < sampleCount; i++)
        {
            originalSignal.xValues[i] =
                static_cast<double>(i) / this->samplingRate;
        }
    }

    currentSignal = originalSignal;
}

void SignalProcessing::Reset()
{
    currentSignal = originalSignal;
}

void SignalProcessing::AddLowPassFilter(double cutoffFrequency)
{
    if (currentSignal.domain != SignalDomain::Time)
        return;

    if (samplingRate <= 0.0 ||
        cutoffFrequency <= 0.0 ||
        cutoffFrequency >= samplingRate / 2.0)
        return;

    // Second-order Butterworth filter coefficients.
    constexpr double Q = 0.7071067811865476;

    const double omega = 2.0 * 3.14159265358979323846 *
                         cutoffFrequency / samplingRate;

    const double cosOmega = std::cos(omega);
    const double sinOmega = std::sin(omega);
    const double alpha = sinOmega / (2.0 * Q);

    const double a0 = 1.0 + alpha;

    const double b0 = ((1.0 - cosOmega) / 2.0) / a0;
    const double b1 = (1.0 - cosOmega) / a0;
    const double b2 = b0;

    const double a1 = (-2.0 * cosOmega) / a0;
    const double a2 = (1.0 - alpha) / a0;

    // Apply the filter independently to every channel.
    for (auto& channel : currentSignal.channels)
    {
        auto& samples = channel.samples;

        if (samples.empty())
            continue;

        // Initialize history to the first sample to avoid
        // an unnecessary startup transient for constant input.
        double x1 = samples.front();
        double x2 = samples.front();
        double y1 = samples.front();
        double y2 = samples.front();

        for (double& sample : samples)
        {
            const double x0 = sample;

            const double y0 =
                b0 * x0 +
                b1 * x1 +
                b2 * x2 -
                a1 * y1 -
                a2 * y2;

            sample = y0;

            x2 = x1;
            x1 = x0;

            y2 = y1;
            y1 = y0;
        }
    }
}
void SignalProcessing::AddHighPassFilter(double cutoffFrequency)
{
    if (currentSignal.domain != SignalDomain::Time)
        return;

    if (samplingRate <= 0.0 ||
        cutoffFrequency <= 0.0 ||
        cutoffFrequency >= samplingRate / 2.0)
        return;

    // Second-order Butterworth filter coefficients.
    constexpr double Q = 0.7071067811865476;

    const double omega = 2.0 * 3.14159265358979323846 *
                         cutoffFrequency / samplingRate;

    const double cosOmega = std::cos(omega);
    const double sinOmega = std::sin(omega);
    const double alpha = sinOmega / (2.0 * Q);

    const double a0 = 1.0 + alpha;

    const double b0 = ((1.0 + cosOmega) / 2.0) / a0;
    const double b1 = -(1.0 + cosOmega) / a0;
    const double b2 = b0;

    const double a1 = (-2.0 * cosOmega) / a0;
    const double a2 = (1.0 - alpha) / a0;

    // Apply the filter independently to every channel.
    for (auto& channel : currentSignal.channels)
    {
        auto& samples = channel.samples;

        if (samples.empty())
            continue;

        double x1 = samples.front();
        double x2 = samples.front();
        double y1 = 0.0;
        double y2 = 0.0;

        for (double& sample : samples)
        {
            const double x0 = sample;

            const double y0 =
                b0 * x0 +
                b1 * x1 +
                b2 * x2 -
                a1 * y1 -
                a2 * y2;

            sample = y0;

            x2 = x1;
            x1 = x0;

            y2 = y1;
            y1 = y0;
        }
    }
}

// Second-order IIR Band-Pass filter.
void SignalProcessing::AddBandPassFilter(
    double lowCutoffFrequency,
    double highCutoffFrequency
)
{
    if (currentSignal.domain != SignalDomain::Time)
        return;

    if (samplingRate <= 0.0 ||
        lowCutoffFrequency <= 0.0 ||
        highCutoffFrequency <= lowCutoffFrequency ||
        highCutoffFrequency >= samplingRate / 2.0)
        return;

    const double centerFrequency =
        std::sqrt(lowCutoffFrequency * highCutoffFrequency);

    const double bandwidth =
        highCutoffFrequency - lowCutoffFrequency;

    const double Q = centerFrequency / bandwidth;

    const double omega = 2.0 * 3.14159265358979323846 *
                         centerFrequency / samplingRate;

    const double cosOmega = std::cos(omega);
    const double sinOmega = std::sin(omega);
    const double alpha = sinOmega / (2.0 * Q);

    const double a0 = 1.0 + alpha;

    const double b0 = alpha / a0;
    const double b1 = 0.0;
    const double b2 = -alpha / a0;

    const double a1 = (-2.0 * cosOmega) / a0;
    const double a2 = (1.0 - alpha) / a0;

    // Apply the filter independently to every channel.
    for (auto& channel : currentSignal.channels)
    {
        auto& samples = channel.samples;

        if (samples.empty())
            continue;

        double x1 = samples.front();
        double x2 = samples.front();
        double y1 = 0.0;
        double y2 = 0.0;

        for (double& sample : samples)
        {
            const double x0 = sample;

            const double y0 =
                b0 * x0 +
                b1 * x1 +
                b2 * x2 -
                a1 * y1 -
                a2 * y2;

            sample = y0;

            x2 = x1;
            x1 = x0;

            y2 = y1;
            y1 = y0;
        }
    }
}

// Remove the mean value independently from every channel.
void SignalProcessing::RemoveDC()
{
    if (currentSignal.domain != SignalDomain::Time)
        return;

    for (auto& channel : currentSignal.channels)
    {
        auto& samples = channel.samples;

        if (samples.empty())
            continue;

        double sum = 0.0;

        for (double sample : samples)
        {
            sum += sample;
        }

        const double mean = sum / samples.size();

        for (double& sample : samples)
        {
            sample -= mean;
        }
    }
}
void SignalProcessing::Normalize()
{
    if (currentSignal.domain != SignalDomain::Time)
        return;

    double peakValue = 0.0;

    // Find the maximum absolute value across all channels.
    for (const auto& channel : currentSignal.channels)
    {
        for (double sample : channel.samples)
        {
            peakValue = std::max(peakValue, std::abs(sample));
        }
    }

    if (peakValue == 0.0)
        return;

    // Normalize all channels using the same reference value.
    for (auto& channel : currentSignal.channels)
    {
        for (double& sample : channel.samples)
        {
            sample /= peakValue;
        }
    }
}



bool SignalProcessing::ExtractSegment(
    double startTime,
    double endTime
)
{
    if (currentSignal.domain != SignalDomain::Time)
        return false;

    if (!std::isfinite(startTime) ||
        !std::isfinite(endTime) ||
        startTime >= endTime)
        return false;

    const auto& time = currentSignal.xValues;

    if (time.size() < 2 ||
        startTime < time.front() ||
        endTime > time.back())
        return false;

    auto first = std::lower_bound(time.begin(), time.end(), startTime);
    auto last = std::upper_bound(time.begin(), time.end(), endTime);

    const size_t firstIndex =
        static_cast<size_t>(std::distance(time.begin(), first));

    const size_t lastIndex =
        static_cast<size_t>(std::distance(time.begin(), last));

    if (lastIndex - firstIndex < 2)
        return false;

    SignalData segment;
    segment.domain = SignalDomain::Time;
    segment.hasExplicitXAxis = currentSignal.hasExplicitXAxis;
    segment.xValues.assign(first, last);

    // Shift the extracted time axis so that it starts at zero.
    const double timeOffset = segment.xValues.front();

    for (double& timeValue : segment.xValues)
    {
        timeValue -= timeOffset;
    }

    for (const auto& channel : currentSignal.channels)
    {
        if (channel.samples.size() != time.size())
            return false;

        SignalChannel extractedChannel;
        extractedChannel.name = channel.name;

        extractedChannel.samples.assign(
            channel.samples.begin() + firstIndex,
            channel.samples.begin() + lastIndex
        );

        segment.channels.push_back(std::move(extractedChannel));
    }

    currentSignal = std::move(segment);
    originalSignal = currentSignal;

    return true;
}
void SignalProcessing::FFT()
{
    if (currentSignal.domain != SignalDomain::Time)
        return;

    const size_t sampleCount = currentSignal.xValues.size();

    if (sampleCount < 2 || samplingRate <= 0.0)
        return;

    // Verify that all channels have the same number of samples.
    for (const auto& channel : currentSignal.channels)
    {
        if (channel.samples.size() != sampleCount)
            return;
    }

    // FFT requires uniformly sampled data.
    const double expectedTimeStep = 1.0 / samplingRate;
    const double tolerance = expectedTimeStep * 1e-4;

    for (size_t i = 1; i < sampleCount; i++)
    {
        const double timeStep =
            currentSignal.xValues[i] - currentSignal.xValues[i - 1];

        if (!(std::abs(timeStep - expectedTimeStep) <= tolerance))
            return;
    }

    // Find the next power of two for radix-2 FFT.
    size_t fftSize = 1;

    while (fftSize < sampleCount)
        fftSize *= 2;

    const size_t halfSize = fftSize / 2;

    std::vector<double> frequencies(halfSize + 1);

    for (size_t k = 0; k <= halfSize; k++)
    {
        frequencies[k] =
            static_cast<double>(k) * samplingRate / fftSize;
    }

    const double pi = 3.14159265358979323846;

    // Process every channel independently.
    for (auto& channel : currentSignal.channels)
    {
        std::vector<std::complex<double>> data(fftSize, { 0.0, 0.0 });

        for (size_t i = 0; i < sampleCount; i++)
            data[i] = std::complex<double>(channel.samples[i], 0.0);

        // Bit-reversal permutation.
        size_t j = 0;

        for (size_t i = 1; i < fftSize; i++)
        {
            size_t bit = fftSize >> 1;

            while (j & bit)
            {
                j ^= bit;
                bit >>= 1;
            }

            j ^= bit;

            if (i < j)
                std::swap(data[i], data[j]);
        }

        // Iterative Cooley-Tukey FFT.
        for (size_t length = 2; length <= fftSize; length *= 2)
        {
            const double angle = -2.0 * pi / length;

            const std::complex<double> root(
                std::cos(angle),
                std::sin(angle)
            );

            for (size_t i = 0; i < fftSize; i += length)
            {
                std::complex<double> factor(1.0, 0.0);

                for (size_t k = 0; k < length / 2; k++)
                {
                    const auto even = data[i + k];
                    const auto odd = data[i + k + length / 2] * factor;

                    data[i + k] = even + odd;
                    data[i + k + length / 2] = even - odd;

                    factor *= root;
                }
            }
        }

        // Convert the FFT result into a one-sided amplitude spectrum.
        std::vector<double> amplitudes(halfSize + 1);

        for (size_t k = 0; k <= halfSize; k++)
        {
            double amplitude = std::abs(data[k]) / sampleCount;

            // Double positive-frequency amplitudes,
            // except DC and Nyquist.
            if (k != 0 && k != halfSize)
                amplitude *= 2.0;

            amplitudes[k] = amplitude;
        }

        channel.samples = std::move(amplitudes);
    }

    currentSignal.xValues = std::move(frequencies);
    currentSignal.domain = SignalDomain::Frequency;
    currentSignal.hasExplicitXAxis = false;
}
const SignalData& SignalProcessing::GetCurrentSignal() const
{
    return currentSignal;
}


