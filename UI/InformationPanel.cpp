#include "InformationPanel.h"

#include "imgui.h"

void DrawInformationPanel(
    int sampleCount,
    double samplingRate,
    double duration,
    double minValue,
    double maxValue
)
{
    ImGui::Text("SIGNAL INFORMATION");

    ImGui::Separator();

    ImGui::Columns(5, nullptr, false);

    ImGui::Text("Sampling Rate");
    ImGui::NextColumn();

    ImGui::Text("Samples");
    ImGui::NextColumn();

    ImGui::Text("Duration");
    ImGui::NextColumn();

    ImGui::Text("Minimum");
    ImGui::NextColumn();

    ImGui::Text("Maximum");
    ImGui::NextColumn();

    ImGui::Separator();

    ImGui::Text("%.2f Hz", samplingRate);
    ImGui::NextColumn();

    ImGui::Text("%d", sampleCount);
    ImGui::NextColumn();

    ImGui::Text("%.2f s", duration);
    ImGui::NextColumn();

    ImGui::Text("%.3f", minValue);
    ImGui::NextColumn();

    ImGui::Text("%.3f", maxValue);
    ImGui::NextColumn();

    ImGui::Columns(1);
}