#include "PlotPanel.h"

#include "imgui.h"
#include "implot.h"

void DrawPlotPanel(
    const std::vector<double>& timeData,
    const std::vector<SignalChannel>& channels,
    const std::vector<char>& selectedChannels
)
{
    ImGui::Text("SIGNAL VISUALIZATION");
    ImGui::Separator();

    if (timeData.size() < 2)
        return;

    if (ImPlot::BeginPlot(
        "##SignalPlot",
        ImVec2(-1, -1),
        ImPlotFlags_NoTitle
    ))
    {
        ImPlot::SetupAxes("Time (s)", "Amplitude");
        ImPlot::SetupAxisLimits(
            ImAxis_X1,
            timeData.front(),
            timeData.back(),
            ImGuiCond_Once
        );

        ImPlot::SetupLegend(
            ImPlotLocation_NorthEast,
            ImPlotLegendFlags_None
        );

        for (size_t i = 0; i < channels.size(); i++)
        {
            if (i >= selectedChannels.size() || !selectedChannels[i])
                continue;

            if (channels[i].samples.size() != timeData.size())
                continue;

            ImPlot::PlotLine(
                channels[i].name.c_str(),
                timeData.data(),
                channels[i].samples.data(),
                static_cast<int>(timeData.size())
            );
        }

        ImPlot::EndPlot();
    }
}