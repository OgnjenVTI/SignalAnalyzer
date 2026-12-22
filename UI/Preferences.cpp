#include "Preferences.h"

#include "imgui.h"
#include "implot.h"

#include <algorithm>
#include <cfloat>
#include <fstream>
#include <string>

namespace
{
    constexpr const char* PREFERENCES_FILE = "preferences.ini";

    enum Theme
    {
        Theme_Dark = 0,
        Theme_Light
    };

    int selectedTheme = Theme_Dark;
    int selectedPalette = 0;

    float uiScale = 1.0f;
    ImGuiStyle baseStyle;
    bool baseStyleCaptured = false;

    bool autoFit = true;
    bool initialized = false;
    bool saved = false;

    void ApplyTheme()
    {
        ImGuiStyle& style = ImGui::GetStyle();

        if (selectedTheme == Theme_Light)
            ImGui::StyleColorsLight(&style);
        else
            ImGui::StyleColorsDark(&style);
    }

    void ApplyScaling()
    {
        if (!baseStyleCaptured)
            return;

        const float newScale = std::clamp(uiScale, 0.75f, 1.50f);

        ImGuiStyle& style = ImGui::GetStyle();

        // Restore the original DPI-adjusted baseline.
        style = baseStyle;

        // Apply the selected application theme after restoring the baseline.
        if (selectedTheme == Theme_Light)
            ImGui::StyleColorsLight(&style);
        else
            ImGui::StyleColorsDark(&style);

        // Scale dimensions and spacing.
        style.ScaleAllSizes(newScale);
        style.FontScaleMain = newScale;
    }

    void SavePreferences()
    {
        std::ofstream file(PREFERENCES_FILE);

        if (!file)
        {
            saved = false;
            return;
        }

        file << "SignalAnalyzerPreferences 3\n";
        file << selectedTheme << "\n";
        file << uiScale << "\n";
        file << selectedPalette << "\n";
        file << (autoFit ? 1 : 0) << "\n";

        saved = file.good();
    }

    void LoadPreferences()
    {
        std::ifstream file(PREFERENCES_FILE);

        if (!file)
            return;

        std::string signature;
        int version = 0;
        int loadedTheme = Theme_Dark;
        float loadedScale = 1.0f;
        int loadedPalette = 0;
        int loadedAutoFit = 1;

        if (!(file >> signature
                   >> version
                   >> loadedTheme
                   >> loadedScale
                   >> loadedPalette
                   >> loadedAutoFit))
        {
            return;
        }

        if (signature != "SignalAnalyzerPreferences" ||
            (version != 2 && version != 3) ||
            loadedTheme < Theme_Dark ||
            loadedTheme > Theme_Light ||
            loadedScale < 0.75f ||
            loadedScale > 1.50f ||
            loadedPalette < 0 ||
            loadedPalette > (version == 2 ? 5 : 6) ||
            (loadedAutoFit != 0 && loadedAutoFit != 1))
        {
            return;
        }

        selectedTheme = loadedTheme;
        uiScale = loadedScale;
        selectedPalette = loadedPalette;
        autoFit = loadedAutoFit != 0;
    }

    void ResetPreferences()
    {
        selectedTheme = Theme_Dark;
        selectedPalette = 0;
        uiScale = 1.0f;
        autoFit = true;

        ApplyTheme();
        ApplyScaling();

        saved = false;
    }
}

void InitializePreferences(float baseDpiScale)
{
    if (initialized)
        return;

    // main.cpp has already applied Windows DPI scaling.
    // Save that style as the permanent scaling baseline.
    baseStyle = ImGui::GetStyle();
    baseStyleCaptured = true;

    LoadPreferences();

    ApplyTheme();
    ApplyScaling();

    initialized = true;
}

bool IsAutoFitEnabled()
{
    return autoFit;
}

void SetAutoFitEnabled(bool enabled)
{
    autoFit = enabled;
    saved = false;
}

int GetPlotPalette()
{
    return selectedPalette;
}

void SetPlotPalette(int palette)
{
    selectedPalette = std::clamp(palette, 0, 5);
    saved = false;
}

void DrawPreferencesWindow(bool* p_open)
{
    if (!initialized || p_open == nullptr || !*p_open)
        return;

    const float windowScale = std::clamp(uiScale, 0.75f, 1.50f);

    // A larger base window ensures that all controls fit.
    constexpr float baseWindowWidth = 1000.0f;
    constexpr float baseWindowHeight = 800.0f;

    static float previousWindowScale = -1.0f;

    if (previousWindowScale != windowScale)
    {
        ImGui::SetNextWindowSize(
            ImVec2(
                baseWindowWidth * windowScale,
                baseWindowHeight * windowScale
            ),
            ImGuiCond_Always
        );

        previousWindowScale = windowScale;
    }

    ImGui::SetNextWindowSizeConstraints(
        ImVec2(
            baseWindowWidth * windowScale,
            baseWindowHeight * windowScale
        ),
        ImVec2(10000.0f, 10000.0f)
    );

    if (ImGui::Begin("Preferences", p_open))
    {
        // INTERFACE

        ImGui::Text("INTERFACE");
        ImGui::Separator();

        const char* themes[] = {
            "Dark",
            "Light"
        };

        if (ImGui::Combo(
            "Application Theme",
            &selectedTheme,
            themes,
            IM_ARRAYSIZE(themes)
        ))
        {
            ApplyScaling();
            saved = false;
        }

        ImGui::Spacing();

        float uiScalePercent = uiScale * 100.0f;

        ImGui::SetNextItemWidth(260.0f * windowScale);

        if (ImGui::SliderFloat(
            "UI Scaling",
            &uiScalePercent,
            75.0f,
            150.0f,
            "%.0f%%",
            ImGuiSliderFlags_AlwaysClamp
        ))
        {
            uiScale = uiScalePercent / 100.0f;
            ApplyScaling();
            saved = false;
        }

        ImGui::Spacing();
        ImGui::Spacing();

        // GRAPH COLORS

        ImGui::Text("GRAPH COLORS");
        ImGui::Separator();

        const char* palettes[] = {
            "Default",
            "Deep",
            "High Contrast",
            "Pastel",
            "Vibrant",
            "Grayscale",
        };

        if (ImGui::Combo(
            "Channel Colors",
            &selectedPalette,
            palettes,
            IM_ARRAYSIZE(palettes)
        ))
        {
            saved = false;
        }

        ImGui::Spacing();
        ImGui::Spacing();

        // PLOT BEHAVIOR

        ImGui::Text("PLOT BEHAVIOR");
        ImGui::Separator();

        if (ImGui::Checkbox("Auto Fit", &autoFit))
            saved = false;

        ImGui::Spacing();
        ImGui::Separator();
        ImGui::Spacing();

        // BUTTONS

        const float saveButtonWidth = 120.0f * windowScale;
        const float resetButtonWidth = 300.0f * windowScale;

        if (ImGui::Button("Save", ImVec2(saveButtonWidth, 0)))
            SavePreferences();

        ImGui::SameLine();

        if (ImGui::Button(
            "Reset to Defaults",
            ImVec2(resetButtonWidth, 0)            
        ))
        {
            ResetPreferences();
        }

        if (saved)
        {
            ImGui::Spacing();
            ImGui::TextDisabled("Settings saved.");
        }
    }

    ImGui::End();
}