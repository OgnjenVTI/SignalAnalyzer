#include "SignalsPanel.h"

#include "imgui.h"
#include "CSVFileDialog.h"

void DrawSignalsPanel(
    CSVReader& csvReader,
    SignalProcessing& signalProcessing,
    std::vector<char>& selectedChannels,
    bool& showLoadError,
    bool& signalProcessingNeedsUpdate
)
{
    ImGui::Text("SIGNALS");
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("+ Load CSV", ImVec2(-1, 0)))
    {
        CSVLoadResult result = OpenCSVFile(
            csvReader,
            selectedChannels
        );

        if (result == CSVLoadResult::Loaded)
        {
            signalProcessingNeedsUpdate = true;
            showLoadError = false;
        }
        else if (result == CSVLoadResult::Error)
        {
            showLoadError = true;
        }
    }

    ImGui::Spacing();
    ImGui::TextDisabled("CHANNELS");
    ImGui::Separator();

    const auto& channels = csvReader.GetChannels();

    ImGui::BeginChild(
        "ChannelList",
        ImVec2(0, -ImGui::GetFrameHeightWithSpacing() * 10.0f),
        true
    );

    for (int i = 0; i < static_cast<int>(channels.size()); i++)
    {
        bool selected = selectedChannels[i] != 0;

        if (ImGui::Checkbox(channels[i].name.c_str(), &selected))
        {
            selectedChannels[i] = selected ? 1 : 0;
        }
    }

    ImGui::EndChild();

    ImGui::Spacing();
    ImGui::TextDisabled("PROCESSING");
    ImGui::Separator();

    ImGui::BeginDisabled(channels.empty());

    ImGui::Button("Extract Segment", ImVec2(-1, 0));
    if (ImGui::Button("Low-Pass Filter (30 Hz)", ImVec2(-1, 0)))
    {
        signalProcessing.AddLowPassFilter(30.0);
    }

    if (ImGui::Button("High-Pass Filter (30 Hz)", ImVec2(-1, 0)))
    {
        signalProcessing.AddHighPassFilter(30.0);
    }
    if (ImGui::Button("Band-Pass Filter (10-100 Hz)", ImVec2(-1, 0)))
    {
        signalProcessing.AddBandPassFilter(10.0, 100.0);
    }

    if (ImGui::Button("Normalize", ImVec2(-1, 0)))
    {
        signalProcessing.Normalize();
    }
    if (ImGui::Button("Remove DC", ImVec2(-1, 0)))
    {
        signalProcessing.RemoveDC();
    }

    if (ImGui::Button("Reset Processing", ImVec2(-1, 0)))
    {
        signalProcessing.Reset();
    }

    if (ImGui::Button("FFT Analysis", ImVec2(-1, 0)))
    {
        signalProcessing.FFT();
    }

    ImGui::EndDisabled();
}
