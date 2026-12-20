#include <windows.h>
#include <commdlg.h>
#include <string>
#include <vector>   

#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "implot.h"
#include "CSVReader.h"

#include <d3d11.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#pragma comment(lib, "Comdlg32.lib")

// ============================================================
// DirectX 11 resources
// ============================================================

static ID3D11Device* g_pd3dDevice = nullptr;
static ID3D11DeviceContext* g_pd3dDeviceContext = nullptr;
static IDXGISwapChain* g_pSwapChain = nullptr;
static ID3D11RenderTargetView* g_mainRenderTargetView = nullptr;

static bool g_SwapChainOccluded = false;
static UINT g_ResizeWidth = 0;
static UINT g_ResizeHeight = 0;

// ============================================================
// Function declarations
// ============================================================

bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
bool CreateRenderTarget();
void CleanupRenderTarget();

LRESULT WINAPI WndProc(
    HWND hWnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
);

CSVReader csvReader;

std::vector<char> selectedChannels;
bool showLoadError = false;

bool OpenCSVFile();

void SetupStyle();
void DrawMainMenu(bool& done,
    bool& showSignalsPanel,
    bool& showInfoPanel,
    bool& showPreferences);

void DrawSignalsPanel();
void DrawPlotPanel(
    const std::vector<double>& timeData,
    const std::vector<SignalChannel>& channels,
    const std::vector<char>& selectedChannels
);

void DrawInformationPanel(
    int sampleCount,
    double samplingRate,
    double duration,
    double minValue,
    double maxValue
);

// ============================================================
// Application entry point
// ============================================================

int main(int, char**)
{
    // --------------------------------------------------------
    // Window initialization
    // --------------------------------------------------------

    ImGui_ImplWin32_EnableDpiAwareness();

    float mainScale =
        ImGui_ImplWin32_GetDpiScaleForMonitor(
            MonitorFromPoint(
                POINT{ 0, 0 },
                MONITOR_DEFAULTTOPRIMARY
            )
        );

    WNDCLASSEXW wc = {};
    wc.cbSize = sizeof(wc);
    wc.style = CS_CLASSDC;
    wc.lpfnWndProc = WndProc;
    wc.hInstance = GetModuleHandle(nullptr);
    wc.lpszClassName = L"SignalAnalyzerWindow";

    RegisterClassExW(&wc);

    HWND hwnd = CreateWindowW(
        wc.lpszClassName,
        L"SignalAnalyzer",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT,
        CW_USEDEFAULT,
        static_cast<int>(1280 * mainScale),
        static_cast<int>(800 * mainScale),
        nullptr,
        nullptr,
        wc.hInstance,
        nullptr
    );

    if (!CreateDeviceD3D(hwnd))
    {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    ShowWindow(hwnd, SW_SHOWMAXIMIZED);
    UpdateWindow(hwnd);

    // --------------------------------------------------------
    // ImGui and ImPlot initialization
    // --------------------------------------------------------

    IMGUI_CHECKVERSION();

    ImGui::CreateContext();
    ImPlot::CreateContext();

    ImGuiIO& io = ImGui::GetIO();

    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    SetupStyle();

    ImGui::GetStyle().ScaleAllSizes(mainScale);
    ImGui::GetStyle().FontScaleDpi = mainScale;

    ImGui_ImplWin32_Init(hwnd);
    ImGui_ImplDX11_Init(
        g_pd3dDevice,
        g_pd3dDeviceContext
    );

    // --------------------------------------------------------
    // Application state
    // --------------------------------------------------------

    bool done = false;

    bool showSignalsPanel = true;
    bool showInfoPanel = true;
    bool showPreferences = false;

    // --------------------------------------------------------
    // Main application loop
    // --------------------------------------------------------

    while (!done)
    {
        // Process Windows messages

        MSG msg;

        while (PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE))
        {
            TranslateMessage(&msg);
            DispatchMessage(&msg);

            if (msg.message == WM_QUIT)
                done = true;
        }

        if (done)
            break;

        // Handle minimized window

        if (g_SwapChainOccluded &&
            g_pSwapChain->Present(0, DXGI_PRESENT_TEST) == DXGI_STATUS_OCCLUDED)
        {
            Sleep(10);
            continue;
        }

        g_SwapChainOccluded = false;

        // Handle window resizing

        if (g_ResizeWidth != 0 && g_ResizeHeight != 0)
        {
            CleanupRenderTarget();

            HRESULT resizeResult = g_pSwapChain->ResizeBuffers(
                0,
                g_ResizeWidth,
                g_ResizeHeight,
                DXGI_FORMAT_UNKNOWN,
                0
            );

            g_ResizeWidth = 0;
            g_ResizeHeight = 0;

            if (FAILED(resizeResult) || !CreateRenderTarget())
            {
                done = true;
                continue;
            }
        }

        // Start new ImGui frame

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();

        ImGui::NewFrame();

        // --------------------------------------------------------
        // Loaded CSV data
        // --------------------------------------------------------

        const auto& timeData = csvReader.GetTimeData();
        const auto& channels = csvReader.GetChannels();

        int sampleCount = csvReader.GetSampleCount();
        int channelCount = csvReader.GetChannelCount();

        double samplingRate = 0.0;
        double duration = 0.0;
        double minValue = 0.0;
        double maxValue = 0.0;

        if (sampleCount > 1 && channelCount > 0)
        {
            duration = timeData.back() - timeData.front();

            if (duration > 0.0)
                samplingRate = (sampleCount - 1) / duration;

            bool firstSelectedChannel = true;

            for (int i = 0; i < channelCount; i++)
            {
                if (i >= selectedChannels.size() || !selectedChannels[i])
                    continue;

                const auto& signalData = channels[i].samples;

                if (signalData.empty())
                    continue;

                const auto minMax = std::minmax_element(
                    signalData.begin(),
                    signalData.end()
                );

                if (firstSelectedChannel)
                {
                    minValue = *minMax.first;
                    maxValue = *minMax.second;
                    firstSelectedChannel = false;
                }
                else
                {
                    minValue = (minValue < *minMax.first)
                        ? minValue
                        : *minMax.first;

                    maxValue = (maxValue > *minMax.second)
                        ? maxValue
                        : *minMax.second;
                }
            }
        }

        // ----------------------------------------------------
        // Main menu
        // ----------------------------------------------------

        DrawMainMenu(
            done,
            showSignalsPanel,
            showInfoPanel,
            showPreferences
        );

        // ----------------------------------------------------
        // CSV load error popup
        // ----------------------------------------------------

        if (showLoadError)
        {
            ImGui::OpenPopup("CSV Load Error");
            showLoadError = false;
        }

        if (ImGui::BeginPopupModal(
            "CSV Load Error",
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize))
        {
            ImGui::Text("Failed to load CSV file.");
            ImGui::Text("Please check the file format.");

            if (ImGui::Button("OK", ImVec2(120, 0)))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }

        // ----------------------------------------------------
        // Main workspace
        // ----------------------------------------------------

        ImGuiViewport* viewport = ImGui::GetMainViewport();

        ImGui::SetNextWindowPos(viewport->WorkPos);
        ImGui::SetNextWindowSize(viewport->WorkSize);

        ImGui::Begin(
            "Workspace",
            nullptr,
            ImGuiWindowFlags_NoTitleBar |
            ImGuiWindowFlags_NoResize |
            ImGuiWindowFlags_NoMove |
            ImGuiWindowFlags_NoCollapse |
            ImGuiWindowFlags_NoBringToFrontOnFocus
        );

        ImVec2 availableSize = ImGui::GetContentRegionAvail();

        const float leftPanelWidth = 220.0f;
        const float informationPanelHeight = 155.0f;

        // Signals panel

        if (showSignalsPanel)
        {
            ImGui::BeginChild(
                "SignalsPanel",
                ImVec2(leftPanelWidth, 0),
                true
            );

            DrawSignalsPanel();

            ImGui::EndChild();

            ImGui::SameLine();
        }

        // Main content area

        ImGui::BeginChild(
            "MainContent",
            ImVec2(0, 0),
            false
        );

        ImVec2 contentSize = ImGui::GetContentRegionAvail();

        float plotHeight = contentSize.y;

        if (showInfoPanel)
            plotHeight -= informationPanelHeight + ImGui::GetStyle().ItemSpacing.y;

        // Plot panel

        ImGui::BeginChild(
            "PlotPanel",
            ImVec2(0, plotHeight),
            true
        );

        if (sampleCount > 1 && channelCount > 0)
        {
            DrawPlotPanel(
                timeData,
                channels,
                selectedChannels
            );
        }
        else
        {
            ImGui::TextDisabled("Load a CSV file to visualize signals.");
        }

        ImGui::EndChild();

        // Information panel

        if (showInfoPanel)
        {
            ImGui::BeginChild(
                "InformationPanel",
                ImVec2(0, 0),
                true
            );

            DrawInformationPanel(
                sampleCount,
                samplingRate,
                duration,
                minValue,
                maxValue
            );

            ImGui::EndChild();
        }

        ImGui::EndChild();

        ImGui::End();

        // ----------------------------------------------------
        // Preferences window
        // ----------------------------------------------------

        if (showPreferences)
        {
            ImGui::OpenPopup("Preferences");
            showPreferences = false;
        }

        if (ImGui::BeginPopupModal(
            "Preferences",
            nullptr,
            ImGuiWindowFlags_AlwaysAutoResize
        ))
        {
            ImGui::Text("Application settings");
            ImGui::Separator();

            ImGui::Text("SignalAnalyzer");
            ImGui::Text("Version 0.1.0");

            ImGui::Spacing();

            if (ImGui::Button("Close", ImVec2(120, 0)))
                ImGui::CloseCurrentPopup();

            ImGui::EndPopup();
        }

        // ----------------------------------------------------
        // Rendering
        // ----------------------------------------------------

        ImGui::Render();

        const float clearColor[4] =
        {
            0.08f,
            0.09f,
            0.11f,
            1.0f
        };

        g_pd3dDeviceContext->OMSetRenderTargets(
            1,
            &g_mainRenderTargetView,
            nullptr
        );

        g_pd3dDeviceContext->ClearRenderTargetView(
            g_mainRenderTargetView,
            clearColor
        );

        ImGui_ImplDX11_RenderDrawData(
            ImGui::GetDrawData()
        );

        HRESULT hr = g_pSwapChain->Present(1, 0);

        g_SwapChainOccluded = (hr == DXGI_STATUS_OCCLUDED);
    }

    // --------------------------------------------------------
    // Cleanup
    // --------------------------------------------------------

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();

    ImPlot::DestroyContext();
    ImGui::DestroyContext();

    CleanupDeviceD3D();

    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// ============================================================
// Application styling
// ============================================================

void SetupStyle()
{
    ImGui::StyleColorsDark();

    ImGuiStyle& style = ImGui::GetStyle();

    style.WindowRounding = 5.0f;
    style.ChildRounding = 5.0f;
    style.FrameRounding = 4.0f;
    style.PopupRounding = 4.0f;
    style.ScrollbarRounding = 4.0f;
    style.GrabRounding = 4.0f;

    style.WindowPadding = ImVec2(10, 10);
    style.FramePadding = ImVec2(8, 5);
    style.ItemSpacing = ImVec2(8, 7);

    style.WindowBorderSize = 1.0f;
    style.FrameBorderSize = 0.0f;
}

// ============================================================
// OpenCSVFile implementation
// ============================================================


bool OpenCSVFile()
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
        if (csvReader.LoadFile(filePath))
        {
            selectedChannels.assign(
                csvReader.GetChannelCount(),
                false
            );

            if (!selectedChannels.empty())
                selectedChannels[0] = true;

            return true;
        }

        return false;
    }

    return true;
}

// ============================================================
// Main menu
// ============================================================

void DrawMainMenu(
    bool& done,
    bool& showSignalsPanel,
    bool& showInfoPanel,
    bool& showPreferences
)
{
    if (ImGui::BeginMainMenuBar())
    {
        // File

        if (ImGui::BeginMenu("File"))
        {
            if (ImGui::MenuItem("Open CSV...", "Ctrl+O"))
            {
                if (!OpenCSVFile())
                    showLoadError = true;
            }
            ImGui::MenuItem("Save", "Ctrl+S", false, false);
            ImGui::MenuItem("Export", nullptr, false, false);

            ImGui::Separator();

            if (ImGui::MenuItem("Exit"))
                done = true;

            ImGui::EndMenu();
        }

        // Edit

        if (ImGui::BeginMenu("Edit"))
        {
            ImGui::MenuItem("Undo", "Ctrl+Z", false, false);
            ImGui::MenuItem("Redo", "Ctrl+Y", false, false);

            ImGui::EndMenu();
        }

        // View

        if (ImGui::BeginMenu("View"))
        {
            ImGui::MenuItem(
                "Signals Panel",
                nullptr,
                &showSignalsPanel
            );

            ImGui::MenuItem(
                "Signal Information",
                nullptr,
                &showInfoPanel
            );

            ImGui::EndMenu();
        }

        // Settings

        if (ImGui::BeginMenu("Settings"))
        {
            if (ImGui::MenuItem("Preferences"))
                showPreferences = true;

            ImGui::EndMenu();
        }

        // Help

        if (ImGui::BeginMenu("Help"))
        {
            ImGui::MenuItem("Documentation", nullptr, false, false);

            if (ImGui::MenuItem("About"))
                ImGui::OpenPopup("About SignalAnalyzer");

            ImGui::EndMenu();
        }

        ImGui::EndMainMenuBar();
    }

    // About popup

    if (ImGui::BeginPopupModal(
        "About SignalAnalyzer",
        nullptr,
        ImGuiWindowFlags_AlwaysAutoResize
    ))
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

// ============================================================
// Signals panel
// ============================================================

void DrawSignalsPanel()
{
    ImGui::Text("SIGNALS");
    ImGui::Separator();
    ImGui::Spacing();

    if (ImGui::Button("+ Load CSV", ImVec2(-1, 0)))
    {
        if (!OpenCSVFile())
            showLoadError = true;
    }

    ImGui::Spacing();
    ImGui::TextDisabled("CHANNELS");
    ImGui::Separator();

    const auto& channels = csvReader.GetChannels();

    for (int i = 0; i < static_cast<int>(channels.size()); i++)
    {
        bool selected = selectedChannels[i] != 0;

        if (ImGui::Checkbox(
            channels[i].name.c_str(),
            &selected))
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

// ============================================================
// Signal plot
// ============================================================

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
        ImPlot::SetupAxes(
            "Time (s)",
            "Amplitude"
        );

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
            if (i >= selectedChannels.size() ||
                !selectedChannels[i])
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

// ============================================================
// Signal information panel
// ============================================================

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

// ============================================================
// DirectX 11 initialization
// ============================================================

bool CreateDeviceD3D(HWND hWnd)
{
    DXGI_SWAP_CHAIN_DESC sd = {};

    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;

    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;

    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;

    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;

    D3D_FEATURE_LEVEL featureLevel;

    const D3D_FEATURE_LEVEL featureLevelArray[] =
    {
        D3D_FEATURE_LEVEL_11_0,
        D3D_FEATURE_LEVEL_10_0
    };

    HRESULT res = D3D11CreateDeviceAndSwapChain(
        nullptr,
        D3D_DRIVER_TYPE_HARDWARE,
        nullptr,
        createDeviceFlags,
        featureLevelArray,
        2,
        D3D11_SDK_VERSION,
        &sd,
        &g_pSwapChain,
        &g_pd3dDevice,
        &featureLevel,
        &g_pd3dDeviceContext
    );

    if (res == DXGI_ERROR_UNSUPPORTED)
    {
        res = D3D11CreateDeviceAndSwapChain(
            nullptr,
            D3D_DRIVER_TYPE_WARP,
            nullptr,
            createDeviceFlags,
            featureLevelArray,
            2,
            D3D11_SDK_VERSION,
            &sd,
            &g_pSwapChain,
            &g_pd3dDevice,
            &featureLevel,
            &g_pd3dDeviceContext
        );
    }

    if (FAILED(res))
        return false;

    return CreateRenderTarget();
}

// ============================================================
// DirectX 11 render target
// ============================================================

bool CreateRenderTarget()
{
    ID3D11Texture2D* pBackBuffer = nullptr;

    HRESULT hr = g_pSwapChain->GetBuffer(
        0,
        IID_PPV_ARGS(&pBackBuffer)
    );

    if (FAILED(hr) || pBackBuffer == nullptr)
        return false;

    hr = g_pd3dDevice->CreateRenderTargetView(
        pBackBuffer,
        nullptr,
        &g_mainRenderTargetView
    );

    pBackBuffer->Release();

    return SUCCEEDED(hr);
}

void CleanupRenderTarget()
{
    if (g_mainRenderTargetView)
    {
        g_mainRenderTargetView->Release();
        g_mainRenderTargetView = nullptr;
    }
}

// ============================================================
// DirectX 11 cleanup
// ============================================================

void CleanupDeviceD3D()
{
    CleanupRenderTarget();

    if (g_pSwapChain)
    {
        g_pSwapChain->Release();
        g_pSwapChain = nullptr;
    }

    if (g_pd3dDeviceContext)
    {
        g_pd3dDeviceContext->Release();
        g_pd3dDeviceContext = nullptr;
    }

    if (g_pd3dDevice)
    {
        g_pd3dDevice->Release();
        g_pd3dDevice = nullptr;
    }
}

// ============================================================
// Win32 message handler
// ============================================================

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(
    HWND hWnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
);

LRESULT WINAPI WndProc(
    HWND hWnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
)
{
    if (ImGui_ImplWin32_WndProcHandler(
        hWnd,
        msg,
        wParam,
        lParam
    ))
    {
        return true;
    }

    switch (msg)
    {
    case WM_SIZE:

        if (wParam != SIZE_MINIMIZED)
        {
            g_ResizeWidth = LOWORD(lParam);
            g_ResizeHeight = HIWORD(lParam);
        }

        return 0;

    case WM_SYSCOMMAND:

        if ((wParam & 0xfff0) == SC_KEYMENU)
            return 0;

        break;

    case WM_DESTROY:

        PostQuitMessage(0);
        return 0;
    }

    return DefWindowProcW(
        hWnd,
        msg,
        wParam,
        lParam
    );
}
