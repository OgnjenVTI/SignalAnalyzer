#include "SignalsPanel.h"

#include "imgui.h"
#include "CSVFileDialog.h"

void DrawSignalsPanel(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    bool& showLoadError
)
{
    ImGui::Text("SIGNALS");
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("+ Load CSV", ImVec2(-1, 0)))
    {
        if (!OpenCSVFile(csvReader, selectedChannels))
            showLoadError = true;
    }

    ImGui::Spacing();
    ImGui::TextDisabled("CHANNELS");
    ImGui::Separator();

    const auto& channels = csvReader.GetChannels();

    for (int i = 0; i < static_cast<int>(channels.size()); i++)
    {
        bool selected = selectedChannels[i] != 0;

        if (ImGui::Checkbox(channels[i].name.c_str(), &selected))
        {
            selectedChannels[i] = selected ? 1 : 0;
        }
    }

    ImGui::Spacing();
    ImGui::TextDisabled("PROCESSING");
    ImGui::Separator();

    ImGui::BeginDisabled(channels.empty());

    ImGui::Button("Extract Segment", ImVec2(-1, 0));
    ImGui::Button("Filter Signal", ImVec2(-1, 0));
    ImGui::Button("Normalize", ImVec2(-1, 0));
    ImGui::Button("FFT Analysis", ImVec2(-1, 0));

    ImGui::EndDisabled();
}