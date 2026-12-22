#include "CSVFileDialog.h"

#include "imgui.h"

#include <windows.h>
#include <commdlg.h>
#include <cmath>
#include <fstream>
#include <iomanip>
#include <locale>

#pragma comment(lib, "Comdlg32.lib")

namespace
{
    CSVReader pendingCSVReader;

    std::string pendingFilePath;
    std::string lastLoadedFilePath;
    double lastLoadedSamplingRate = 0.0;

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

            lastLoadedFilePath = filePath;
            lastLoadedSamplingRate = 0.0;

            return CSVLoadResult::Loaded;
        }

        // CSV has no time column.
        // Keep it pending until the user enters a sample rate.
        pendingCSVReader = newCSVReader;
        pendingFilePath = filePath;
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


// ============================================================
// Export current signal to CSV
// ============================================================

CSVExportResult ExportCurrentSignalCSV(
    const SignalData& signal,
    const std::vector<char>& selectedChannels
)
{
    if (signal.xValues.empty() || signal.channels.empty())
        return CSVExportResult::Error;

    std::vector<size_t> channelsToExport;

    for (size_t i = 0; i < signal.channels.size(); i++)
    {
        if (i < selectedChannels.size() && selectedChannels[i])
        {
            if (signal.channels[i].samples.size() != signal.xValues.size())
                return CSVExportResult::Error;

            channelsToExport.push_back(i);
        }
    }

    if (channelsToExport.empty())
        return CSVExportResult::Error;

    char filePath[MAX_PATH] = {};

    OPENFILENAMEA ofn = {};
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = nullptr;
    ofn.lpstrFile = filePath;
    ofn.nMaxFile = MAX_PATH;
    ofn.lpstrFilter =
        "CSV Files (*.csv)\0*.csv\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrDefExt = "csv";
    ofn.Flags =
        OFN_PATHMUSTEXIST |
        OFN_OVERWRITEPROMPT |
        OFN_NOCHANGEDIR;

    if (!GetSaveFileNameA(&ofn))
    {
        if (CommDlgExtendedError() == 0)
            return CSVExportResult::Cancelled;

        return CSVExportResult::Error;
    }

    std::ofstream file(filePath);

    if (!file.is_open())
        return CSVExportResult::Error;

    file.imbue(std::locale::classic());
    file << std::setprecision(17);

    const bool includeXAxis =
        signal.hasExplicitXAxis ||
        signal.domain == SignalDomain::Frequency;

    auto writeField = [&file](const std::string& value)
    {
        const bool needsQuotes =
            value.find_first_of(",\"\r\n") != std::string::npos;

        if (needsQuotes)
        {
            file << '"';

            for (char c : value)
            {
                if (c == '"')
                    file << "\"\"";
                else
                    file << c;
            }

            file << '"';
        }
        else
        {
            file << value;
        }
    };

    // Header
    bool firstField = true;

    if (includeXAxis)
    {
        const std::string xHeader =
            signal.domain == SignalDomain::Frequency
                ? "Frequency (Hz)"
                : "Time (s)";

        writeField(xHeader);
        firstField = false;
    }

    for (size_t index : channelsToExport)
    {
        if (!firstField)
            file << ',';

        firstField = false;
        writeField(signal.channels[index].name);
    }

    file << '\n';

    // Data
    for (size_t row = 0; row < signal.xValues.size(); row++)
    {
        firstField = true;

        if (includeXAxis)
        {
            file << signal.xValues[row];
            firstField = false;
        }

        for (size_t index : channelsToExport)
        {
            if (!firstField)
                file << ',';

            firstField = false;
            file << signal.channels[index].samples[row];
        }

        file << '\n';

        if (!file.good())
        {
            file.close();
            return CSVExportResult::Error;
        }
    }

    file.close();

    if (!file)
        return CSVExportResult::Error;

    return CSVExportResult::Exported;
}

bool ReloadLastCSVFile(
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    double& samplingRate,
    bool& signalProcessingNeedsUpdate,
    bool& showLoadError
)
{
    if (lastLoadedFilePath.empty())
        return false;

    CSVReader newCSVReader;

    if (!newCSVReader.LoadFile(lastLoadedFilePath))
    {
        showLoadError = true;
        return false;
    }

    if (newCSVReader.GetTimeData().empty())
    {
        if (lastLoadedSamplingRate <= 0.0)
        {
            showLoadError = true;
            return false;
        }

        samplingRate = lastLoadedSamplingRate;
    }
    else
    {
        lastLoadedSamplingRate = 0.0;
    }

    csvReader = newCSVReader;

    SelectFirstChannel(
        csvReader,
        selectedChannels
    );

    signalProcessingNeedsUpdate = true;
    showLoadError = false;

    return true;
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
            "This CSV file does not contain a recognized Time or Frequency column."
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

                lastLoadedFilePath = pendingFilePath;
                lastLoadedSamplingRate = enteredSampleRate;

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

