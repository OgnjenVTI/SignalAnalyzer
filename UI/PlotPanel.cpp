#include "PlotPanel.h"

#include "imgui.h"
#include "implot.h"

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

        ImPlot::SetupAxisLimits(
            ImAxis_X1,
            signal.xValues.front(),
            signal.xValues.back(),
            ImGuiCond_Once
        );

        ImPlot::SetupLegend(
            ImPlotLocation_NorthEast,
            ImPlotLegendFlags_None
        );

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
                static_cast<int>(signal.xValues.size())
            );
        }

        ImPlot::EndPlot();
    }
}