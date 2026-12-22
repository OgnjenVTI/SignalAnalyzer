#include "MainMenu.h"

#include "imgui.h"
#include "CSVFileDialog.h"

static const char* exportResultMessage = nullptr;

void DrawMainMenu(
    bool& done,
    bool& showSignalsPanel,
    bool& showInfoPanel,
    bool& showPreferences,
    bool& showLoadError,
    CSVReader& csvReader,
    std::vector<char>& selectedChannels,
    bool& signalProcessingNeedsUpdate,
    const SignalData& currentSignal
)
{
    if (ImGui::BeginMainMenuBar())
    {
        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Open CSV...", "Ctrl+O"))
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

            ImGui::MenuItem("Save", "Ctrl+S", false, false);
            bool canExport = false;

            for (std::size_t i = 0; i < currentSignal.channels.size(); i++)
            {
                if (i < selectedChannels.size() &&
                    selectedChannels[i] &&
                    currentSignal.channels[i].samples.size() == currentSignal.xValues.size() &&
                    !currentSignal.xValues.empty())
                {
                    canExport = true;
                    break;
                }
            }

            if (ImGui::MenuItem("Extract", nullptr, false, canExport))
            {
                CSVExportResult result = ExportCurrentSignalCSV(
                    currentSignal,
                    selectedChannels
                );

                if (result == CSVExportResult::Error)
                {
                    ImGui::OpenPopup("Extract Error");
                }
            }

            ImGui::Separator();

            if (ImGui::MenuItem("Exit"))
                done = true;

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Edit"))
        {
            ImGui::MenuItem("Undo", "Ctrl+Z", false, false);
            ImGui::MenuItem("Redo", "Ctrl+Y", false, false);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("View"))
        {
            ImGui::MenuItem("Signals Panel", nullptr, &showSignalsPanel);
            ImGui::MenuItem("Signal Information", nullptr, &showInfoPanel);
            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Settings"))
        {
            if (ImGui::MenuItem("Preferences"))
                showPreferences = true;

            ImGui::EndMenu();
        }

        if (ImGui::BeginMenu("Help"))
        {
            ImGui::MenuItem("Documentation", nullptr, false, false);

            if (ImGui::MenuItem("About"))
                ImGui::OpenPopup("About SignalAnalyzer");

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    if (ImGui::BeginPopupModal(
        "About SignalAnalyzer",
        nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("SignalAnalyzer");
        ImGui::Separator();

        ImGui::Text("Digital Measurement Signal Analysis");
        ImGui::Text("Version 0.1.0");

        ImGui::Spacing();

        ImGui::Text("Developed in C++");
        ImGui::Text("Dear ImGui + ImPlot + DirectX 11");

        ImGui::Spacing();

        if (ImGui::Button("Close", ImVec2(120, 0)))
            ImGui::CloseCurrentPopup();

        ImGui::EndPopup();
    }
}
