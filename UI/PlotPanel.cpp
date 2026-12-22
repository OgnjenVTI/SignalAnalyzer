#include "PlotPanel.h"

#include "imgui.h"
#include "implot.h"
#include "Preferences.h"

void DrawPlotPanel(
    const SignalData& signal,
    const std::vector<char>& selectedChannels
)
{
    ImGui::Text("SIGNAL VISUALIZATION");
    ImGui::Separator();

    if (signal.xValues.size() < 2)
        return;

    if (ImPlot::BeginPlot(
        "##SignalPlot",
        ImVec2(-1, -1),
        ImPlotFlags_NoTitle
    ))
    {
        const char* xAxisLabel =
            signal.domain == SignalDomain::Time
                ? "Time (s)"
                : "Frequency (Hz)";

        ImPlot::SetupAxes(xAxisLabel, "Amplitude");

        const ImPlotAxisFlags axisFlags =
            IsAutoFitEnabled()
                ? ImPlotAxisFlags_AutoFit
                : 0;

        ImPlot::SetupAxis(ImAxis_X1, xAxisLabel, axisFlags);
        ImPlot::SetupAxis(ImAxis_Y1, "Amplitude", axisFlags);

        ImPlot::SetupLegend(
            ImPlotLocation_NorthEast,
            ImPlotLegendFlags_None
        );

        static const ImVec4 defaultColors[] = {
            ImVec4(0.27f, 0.49f, 0.79f, 1.0f),
            ImVec4(0.90f, 0.54f, 0.27f, 1.0f),
            ImVec4(0.29f, 0.68f, 0.49f, 1.0f),
            ImVec4(0.78f, 0.36f, 0.45f, 1.0f),
            ImVec4(0.59f, 0.45f, 0.81f, 1.0f),
            ImVec4(0.35f, 0.72f, 0.78f, 1.0f)
        };

        static const ImVec4 deepColors[] = {
            ImVec4(0.16f, 0.32f, 0.62f, 1.0f),
            ImVec4(0.80f, 0.31f, 0.20f, 1.0f),
            ImVec4(0.12f, 0.55f, 0.42f, 1.0f),
            ImVec4(0.62f, 0.25f, 0.39f, 1.0f),
            ImVec4(0.42f, 0.31f, 0.68f, 1.0f),
            ImVec4(0.15f, 0.58f, 0.68f, 1.0f)
        };

        static const ImVec4 highContrastColors[] = {
            ImVec4(0.00f, 0.75f, 1.00f, 1.0f),
            ImVec4(1.00f, 0.35f, 0.10f, 1.0f),
            ImVec4(0.20f, 0.90f, 0.35f, 1.0f),
            ImVec4(1.00f, 0.85f, 0.00f, 1.0f),
            ImVec4(0.90f, 0.30f, 0.95f, 1.0f),
            ImVec4(0.00f, 0.95f, 0.85f, 1.0f)
        };

        static const ImVec4 pastelColors[] = {
            ImVec4(0.55f, 0.70f, 0.90f, 1.0f),
            ImVec4(0.95f, 0.68f, 0.55f, 1.0f),
            ImVec4(0.58f, 0.80f, 0.68f, 1.0f),
            ImVec4(0.88f, 0.62f, 0.68f, 1.0f),
            ImVec4(0.72f, 0.65f, 0.88f, 1.0f),
            ImVec4(0.62f, 0.80f, 0.82f, 1.0f)
        };

        static const ImVec4 vibrantColors[] = {
            ImVec4(0.10f, 0.45f, 1.00f, 1.0f),
            ImVec4(1.00f, 0.20f, 0.30f, 1.0f),
            ImVec4(0.10f, 0.80f, 0.35f, 1.0f),
            ImVec4(1.00f, 0.65f, 0.00f, 1.0f),
            ImVec4(0.70f, 0.20f, 1.00f, 1.0f),
            ImVec4(0.00f, 0.80f, 0.85f, 1.0f)
        };

        static const ImVec4 grayscaleColors[] = {
            ImVec4(0.95f, 0.95f, 0.95f, 1.0f),
            ImVec4(0.72f, 0.72f, 0.72f, 1.0f),
            ImVec4(0.52f, 0.52f, 0.52f, 1.0f),
            ImVec4(0.85f, 0.85f, 0.85f, 1.0f),
            ImVec4(0.62f, 0.62f, 0.62f, 1.0f),
            ImVec4(0.40f, 0.40f, 0.40f, 1.0f)
        };
const ImVec4* colors = defaultColors;

        switch (GetPlotPalette())
        {
        case 1: colors = deepColors; break;
        case 2: colors = highContrastColors; break;
        case 3: colors = pastelColors; break;
        case 4: colors = vibrantColors; break;
        case 5: colors = grayscaleColors; break;
        default: break;
        }

        for (size_t i = 0; i < signal.channels.size(); i++)
        {
            if (i >= selectedChannels.size() || !selectedChannels[i])
                continue;

            const auto& channel = signal.channels[i];

            if (channel.samples.size() != signal.xValues.size())
                continue;

            ImPlot::PlotLine(
                channel.name.c_str(),
                signal.xValues.data(),
                channel.samples.data(),
                static_cast<int>(signal.xValues.size()),
                {
                    ImPlotProp_LineColor,
                    colors[i % 6]
                }
            );
        }

        ImPlot::EndPlot();
    }
}