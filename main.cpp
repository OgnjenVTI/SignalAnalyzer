#define NOMINMAX
#define WIN32_LEAN_AND_MEAN

#include <windows.h>

#include <string>
#include <vector>   

#include "imgui.h"

// INTER FONTS
ImFont* fontRegular = nullptr;
ImFont* fontMedium = nullptr;
ImFont* fontSemiBold = nullptr;
ImFont* fontBold = nullptr;
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "implot.h"

#include "Core/CSVReader.h"
#include "UI/PlotPanel.h"
#include "UI/InformationPanel.h"
#include "UI/UIStyle.h"
#include "UI/SignalsPanel.h"
#include "UI/MainMenu.h"
#include "Core/SignalProcessing.h"
#include "UI/CSVFileDialog.h"

#include <d3d11.h>
#include <algorithm>
#include <cmath>
#include <cstdio>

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
SignalProcessing signalProcessing;

std::vector<char> selectedChannels;

double samplingRate = 0.0;

bool showLoadError = false;
bool signalProcessingNeedsUpdate = false;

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


// INTER FONT LOADING
fontRegular = io.Fonts->AddFontFromFileTTF(
    "Fonts/Inter_18pt-Regular.ttf",
    18.0f
);

fontMedium = io.Fonts->AddFontFromFileTTF(
    "Fonts/Inter_18pt-Medium.ttf",
    18.0f
);

fontSemiBold = io.Fonts->AddFontFromFileTTF(
    "Fonts/Inter_18pt-SemiBold.ttf",
    18.0f
);

fontBold = io.Fonts->AddFontFromFileTTF(
    "Fonts/Inter_18pt-Bold.ttf",
    18.0f
);

if (!fontRegular || !fontMedium || !fontSemiBold || !fontBold)
{
    MessageBoxA(
        hwnd,
        "Failed to load Inter fonts.",
        "Font loading error",
        MB_ICONERROR
    );

    return 1;
}

io.FontDefault = fontRegular;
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

        double duration = 0.0;
        double minValue = 0.0;
        double maxValue = 0.0;

        if (sampleCount > 1 && channelCount > 0)
        {
            // Calculate sampling rate and duration only for time-domain data.
            if (csvReader.IsFrequencyDomain())
            {
                duration = 0.0;
                samplingRate = 0.0;
            }
            else if (timeData.size() == static_cast<size_t>(sampleCount))
            {
                duration = timeData.back() - timeData.front();

                if (duration > 0.0)
                    samplingRate = (sampleCount - 1) / duration;
            }
            else if (samplingRate > 0.0)
            {
                duration = (sampleCount - 1) / samplingRate;
            }

            // Calculate minimum and maximum values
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
        // Update signal processing data after loading a new CSV

        if (signalProcessingNeedsUpdate)
        {
            signalProcessing.LoadOriginal(
                timeData,
                channels,
                samplingRate,
                csvReader.IsFrequencyDomain()
                    ? SignalDomain::Frequency
                    : SignalDomain::Time,
                csvReader.HasExplicitXAxis()
            );

            signalProcessingNeedsUpdate = false;
        }

		// ----------------------------------------------------
        // Main menu
        // ----------------------------------------------------

        DrawMainMenu(
            done,
            showSignalsPanel,
            showInfoPanel,
            showPreferences,
            showLoadError,
            csvReader,
            selectedChannels,
            signalProcessingNeedsUpdate,
            signalProcessing.GetCurrentSignal()
        );

        // ----------------------------------------------------
        // Sample Rate dialog
        // ----------------------------------------------------

        DrawSampleRateDialog(
            csvReader,
            selectedChannels,
            samplingRate,
            signalProcessingNeedsUpdate,
            showLoadError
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

        const float leftPanelWidth = 400.0f;
        const float informationPanelHeight = 300.0f;

        // Signals panel

        if (showSignalsPanel)
        {
            ImGui::BeginChild(
                "SignalsPanel",
                ImVec2(leftPanelWidth, 0),
                true
            );

            DrawSignalsPanel(
                csvReader,
                signalProcessing,
                selectedChannels,
                samplingRate,
                showLoadError,
                signalProcessingNeedsUpdate
            );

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
            DrawPlotPanel(signalProcessing.GetCurrentSignal(), selectedChannels);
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
