#include "SignalsPanel.h"

#include "imgui.h"
#include "CSVFileDialog.h"
#include <cmath>

void DrawSignalsPanel(
    CSVReader& csvReader,
    SignalProcessing& signalProcessing,
    std::vector<char>& selectedChannels,
    double& samplingRate,
    bool& showLoadError,
    bool& signalProcessingNeedsUpdate
)
{
    static double segmentStartTime = 0.0;
    static double segmentEndTime = 0.0;
    static const char* segmentError = nullptr;

    const auto& channels = csvReader.GetChannels();

    ImGui::Text("SIGNALS");
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("+ Load CSV"))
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

    ImGui::SameLine();

    ImGui::BeginDisabled(channels.empty());

    if (ImGui::Button("↻", ImVec2(80, 0)))
    {
        ReloadLastCSVFile(
            csvReader,
            selectedChannels,
            samplingRate,
            signalProcessingNeedsUpdate,
            showLoadError
        );
    }

    ImGui::EndDisabled();

    if (ImGui::IsItemHovered())
        ImGui::SetTooltip("Reload current CSV");

    ImGui::Spacing();
    ImGui::TextDisabled("CHANNELS");
    ImGui::Separator();


    const auto& currentSignal = signalProcessing.GetCurrentSignal();

    if (!channels.empty())
    {
        bool allSelected = selectedChannels.size() == channels.size();

        for (char selected : selectedChannels)
        {
            if (!selected)
            {
                allSelected = false;
                break;
            }
        }

        if (ImGui::Checkbox("Select All", &allSelected))
        {
            for (size_t i = 0; i < selectedChannels.size(); i++)
                selectedChannels[i] = allSelected ? 1 : 0;
        }
    }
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

    if (ImGui::Button("Extract Segment", ImVec2(-1, 0)))
    {
        segmentError = nullptr;

        if (currentSignal.domain == SignalDomain::Time &&
            currentSignal.xValues.size() >= 2)
        {
            segmentStartTime = currentSignal.xValues.front();
            segmentEndTime = currentSignal.xValues.back();
        }
        else
        {
            segmentError = "No time-domain signal is available.";
        }

        ImGui::OpenPopup("Extract Segment");
    }
    if (ImGui::Button("Low-Pass Filter", ImVec2(-1, 0)))
    {
        signalProcessing.AddLowPassFilter(30.0);
    }

    if (ImGui::Button("High-Pass Filter", ImVec2(-1, 0)))
    {
        signalProcessing.AddHighPassFilter(30.0);
    }
    if (ImGui::Button("Band-Pass Filter", ImVec2(-1, 0)))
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

    if (ImGui::BeginPopupModal(
        "Extract Segment",
        nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("Enter the time range:");

        if (currentSignal.domain == SignalDomain::Time &&
            !currentSignal.xValues.empty())
        {
            ImGui::Text(
                "Available range: %.6f - %.6f s",
                currentSignal.xValues.front(),
                currentSignal.xValues.back()
            );
        }

        ImGui::Spacing();

        ImGui::SetNextItemWidth(220);
        ImGui::InputDouble("Start Time (s)", &segmentStartTime, 0.0, 0.0, "%.6f");

        ImGui::SetNextItemWidth(220);
        ImGui::InputDouble("End Time (s)", &segmentEndTime, 0.0, 0.0, "%.6f");

        if (segmentError != nullptr)
        {
            ImGui::TextColored(
                ImVec4(1.0f, 0.2f, 0.2f, 1.0f),
                "%s",
                segmentError
            );
        }

        ImGui::Spacing();

        if (ImGui::Button("Extract", ImVec2(120, 0)))
        {
            if (!std::isfinite(segmentStartTime) ||
                !std::isfinite(segmentEndTime))
            {
                segmentError = "Please enter valid numeric values.";
            }
            else if (segmentStartTime >= segmentEndTime)
            {
                segmentError = "Start time must be less than end time.";
            }
            else if (currentSignal.xValues.empty() ||
                segmentStartTime < currentSignal.xValues.front() ||
                segmentEndTime > currentSignal.xValues.back())
            {
                segmentError = "Time range is outside the signal.";
            }
            else if (signalProcessing.ExtractSegment(
                segmentStartTime,
                segmentEndTime))
            {
                segmentError = nullptr;
                ImGui::CloseCurrentPopup();
            }
            else
            {
                segmentError = "Not enough samples in the selected range.";
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(120, 0)))
        {
            segmentError = nullptr;
            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}



