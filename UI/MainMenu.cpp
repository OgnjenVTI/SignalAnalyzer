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
    // Defer opening the About popup until the main menu bar has closed.
    bool openAboutPopup = false;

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
                    ImGui::OpenPopup("Extract Error");
            }

            ImGui::Separator();

            if (ImGui::MenuItem("Exit"))
                done = true;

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
            if (ImGui::MenuItem("About"))
                openAboutPopup = true;

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    // OpenPopup and BeginPopupModal now use the same root UI context.
    if (openAboutPopup)
        ImGui::OpenPopup("About SignalAnalyzer");

    if (ImGui::BeginPopupModal(
        "About SignalAnalyzer",
        nullptr,
        ImGuiWindowFlags_AlwaysAutoResize))
    {
        ImGui::Text("SignalAnalyzer");
        ImGui::Separator();

        ImGui::Text("Signal Visualization and Processing Software");
        ImGui::Text("Version 0.1.0");

        ImGui::Spacing();

        ImGui::TextWrapped(
            "Software for importing, visualizing, analyzing and "
            "processing measurement signals."
        );

        ImGui::Spacing();

        ImGui::Text("Features:");
        ImGui::BulletText("CSV data import and export");
        ImGui::BulletText("Signal filtering and normalization");
        ImGui::BulletText("DC component removal");
        ImGui::BulletText("Segment extraction");
        ImGui::BulletText("FFT analysis");

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        ImGui::Text("Technology: C++20 | Dear ImGui | ImPlot | DirectX 11");

        ImGui::Spacing();

        ImGui::Text("Author: Inženjer mašinstva Ognjen Babić");
        ImGui::Text("Faculty of Mechanical Engineering, University of Belgrade");
        ImGui::Text("Military Technical Institute");
        ImGui::Text("Department of Experimental Aerodynamics and Prototypes");
        ImGui::Spacing();

        if (ImGui::Button("Close", ImVec2(120, 0)))
            ImGui::CloseCurrentPopup();

        ImGui::EndPopup();
    }
}