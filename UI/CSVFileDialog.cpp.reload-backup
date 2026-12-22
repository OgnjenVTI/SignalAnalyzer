#include "CSVFileDialog.h"

#include "imgui.h"

#include <windows.h>
#include <commdlg.h>
#include <cmath>

#pragma comment(lib, "Comdlg32.lib")

namespace
{
    CSVReader pendingCSVReader;

    bool hasPendingCSV = false;
    bool sampleRatePopupOpened = false;
    double enteredSampleRate = 0.0;
    bool invalidSampleRate = false;

    void SelectFirstChannel(
        const CSVReader& reader,
        std::vector<char>& selectedChannels
    )
    {
        selectedChannels.assign(
            reader.GetChannelCount(),
            false
        );

        if (!selectedChannels.empty())
            selectedChannels[0] = true;
    }
}

CSVLoadResult OpenCSVFile(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels
)
{
    char filePath[MAX_PATH] = {};

    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter =
        "CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags =
        OFN_PATHMUSTEXIST |
        OFN_FILEMUSTEXIST |
        OFN_NOCHANGEDIR;

    if (GetOpenFileNameA(&ofn))
    {
        CSVReader newCSVReader;

        if (!newCSVReader.LoadFile(filePath))
            return CSVLoadResult::Error;

        // CSV contains a time column.
        // Commit immediately.
        if (!newCSVReader.GetTimeData().empty())
        {
            csvReader = newCSVReader;
            SelectFirstChannel(csvReader, selectedChannels);

            return CSVLoadResult::Loaded;
        }

        // CSV has no time column.
        // Keep it pending until the user enters a sample rate.
        pendingCSVReader = newCSVReader;
        hasPendingCSV = true;

        enteredSampleRate = 0.0;
        invalidSampleRate = false;

        sampleRatePopupOpened = false;

        return CSVLoadResult::NeedsSampleRate;
    }

    if (CommDlgExtendedError() == 0)
        return CSVLoadResult::Cancelled;

    return CSVLoadResult::Error;
}

void DrawSampleRateDialog(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    double& samplingRate,
    bool& signalProcessingNeedsUpdate,
    bool& showLoadError
)
{
    if (!hasPendingCSV)
        return;

    // Open the popup only once for the pending CSV.
    if (!sampleRatePopupOpened)
    {
        ImGui::OpenPopup("Sample Rate Required");
        sampleRatePopupOpened = true;
    }

    ImGui::SetNextWindowSize(
        ImVec2(380, 0),
        ImGuiCond_Appearing
    );

    if (ImGui::BeginPopupModal(
        "Sample Rate Required",
        nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text(
            "This CSV file does not contain a time column."
        );

        ImGui::Text(
            "Please enter the sampling rate:"
        );

        ImGui::Spacing();

        ImGui::SetNextItemWidth(220);

        ImGui::InputDouble(
            "Sample Rate (Hz)",
            &enteredSampleRate,
            0.0,
            0.0,
            "%.6f"
        );

        if (invalidSampleRate)
        {
            ImGui::TextColored(
                ImVec4(1.0f, 0.2f, 0.2f, 1.0f),
                "Enter a valid value greater than zero."
            );
        }

        ImGui::Spacing();

        if (ImGui::Button("OK", ImVec2(120, 0)))
        {
            if (std::isfinite(enteredSampleRate) &&
                enteredSampleRate > 0.0)
            {
                // Commit the new CSV.
                csvReader = pendingCSVReader;

                SelectFirstChannel(
                    csvReader,
                    selectedChannels
                );

                samplingRate = enteredSampleRate;

                signalProcessingNeedsUpdate = true;
                showLoadError = false;

                hasPendingCSV = false;
                invalidSampleRate = false;

                ImGui::CloseCurrentPopup();
            }
            else
            {
                invalidSampleRate = true;
            }
        }

        ImGui::SameLine();

        if (ImGui::Button("Cancel", ImVec2(120, 0)))
        {
            // Discard the pending CSV.
            hasPendingCSV = false;
            invalidSampleRate = false;

            ImGui::CloseCurrentPopup();
        }

        ImGui::EndPopup();
    }
}

