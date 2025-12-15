#ifdef _WIN32
#include <windows.h>
#include <d3d11.h>
#include <tchar.h>
#include <stdio.h>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"

#include "core/HotKeyManager.h"
#include "core/ClipboardMgr.h"
#include "db/Database.h"
#include "ui/Overlay.h"
#include "ui/Styles.h"
#include "utils/Keyboard.h"
#include <shellapi.h> 
#include <dwmapi.h>

#pragma comment(lib, "dwmapi.lib")

// ============================================================================
// CONSTANTS & GLOBALS
// ============================================================================
#define WM_TRAYICON (WM_USER + 1)

// Window dimensions
constexpr int WINDOW_WIDTH = 900;
constexpr int WINDOW_HEIGHT = 600;
constexpr int DRAG_BAR_HEIGHT = 35; // Height of the draggable title bar area

static ID3D11Device*            g_pd3dDevice = nullptr;
static ID3D11DeviceContext*     g_pd3dDeviceContext = nullptr;
static IDXGISwapChain*          g_pSwapChain = nullptr;
static ID3D11RenderTargetView*  g_mainRenderTargetView = nullptr;
static bool                     g_showOverlay = false; 
static Overlay                  g_overlay;
static HWND                     g_hwnd = nullptr;
static bool                     g_showSettings = false;

// Hotkey IDs
constexpr int HOTKEY_ID_SNIPPETS = 1; 
constexpr int HOTKEY_ID_CLIPBOARD = 2;

// ============================================================================
// FORWARD DECLARATIONS
// ============================================================================
bool CreateDeviceD3D(HWND hWnd);
void CleanupDeviceD3D();
void CreateRenderTarget();
void CleanupRenderTarget();
LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

// ============================================================================
// WINDOW VISIBILITY MANAGEMENT
// ============================================================================
void UpdateOverlayVisibility(bool show) {
    g_showOverlay = show;
    
    if (g_showOverlay) {
        int screenW = GetSystemMetrics(SM_CXSCREEN);
        int screenH = GetSystemMetrics(SM_CYSCREEN);
        int posX = (screenW - WINDOW_WIDTH) / 2;
        int posY = (int)((screenH - WINDOW_HEIGHT) * 0.2f); 

        SetWindowPos(g_hwnd, HWND_TOPMOST, posX, posY, WINDOW_WIDTH, WINDOW_HEIGHT, SWP_SHOWWINDOW);
        SetLayeredWindowAttributes(g_hwnd, 0, 245, LWA_ALPHA); 
        SetForegroundWindow(g_hwnd);
        SetFocus(g_hwnd);
        SetActiveWindow(g_hwnd);
    } else {
        // Move window off-screen (keeps DX11 context alive)
        SetWindowPos(g_hwnd, NULL, -32000, -32000, 1, 1, SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

// ============================================================================
// HOTKEY HANDLERS
// ============================================================================
void OnHotkeySnippets() {
    // Check if Right Alt (AltGr) is pressed. If so, ignore this hotkey event.
    // AltGr usually sends VK_LCONTROL + VK_RMENU. We want to allow standard Left Ctrl + Left Alt.
    if ((GetKeyState(VK_RMENU) & 0x8000)) {
        return;
    }
    
    g_overlay.SetMode(OverlayMode::Snippets);
    UpdateOverlayVisibility(true);
}

void OnHotkeyClipboard() {
    g_overlay.SetMode(OverlayMode::ClipboardHistory);
    UpdateOverlayVisibility(true);
}

void ToggleOverlay(OverlayMode mode) {
    if (g_showOverlay && g_overlay.GetMode() == mode) {
        UpdateOverlayVisibility(false);
    } else {
        g_overlay.SetMode(mode);
        UpdateOverlayVisibility(true);
    }
}

// ============================================================================
// SNIPPET SELECTION CALLBACK
// ============================================================================
void OnSnippetSelected(const std::string& content) {
    // First hide the overlay
    UpdateOverlayVisibility(false);
    
    // Set clipboard content
    ClipboardMgr::Get().SetClipboardText(content);
    
    // Wait for window to fully hide and target app to regain focus
    // Increased delay to ensure robust pasting in slower apps (e.g. terminals)
    Sleep(250);
    
    // Send Ctrl+V to paste (has internal delay too)
    SendCtrlV();
}

// ============================================================================
// SYSTEM TRAY ICON
// ============================================================================
void AddTrayIcon(HWND hwnd) {
    NOTIFYICONDATA nid = {};
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = hwnd;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    nid.uCallbackMessage = WM_TRAYICON;
    nid.hIcon = LoadIcon(GetModuleHandle(nullptr), MAKEINTRESOURCE(101)); 
    if (!nid.hIcon) nid.hIcon = LoadIcon(nullptr, IDI_APPLICATION); 
    wcscpy_s(nid.szTip, L"SuperSnippet");
    Shell_NotifyIcon(NIM_ADD, &nid);
}

void RemoveTrayIcon(HWND hwnd) {
    NOTIFYICONDATA nid = {};
    nid.cbSize = sizeof(NOTIFYICONDATA);
    nid.hWnd = hwnd;
    nid.uID = 1;
    Shell_NotifyIcon(NIM_DELETE, &nid);
}

// ============================================================================
// SETTINGS DIALOG
// ============================================================================
void RenderSettingsDialog() {
    if (!g_showSettings) return;
    
    // Center the window on the first use
    ImGuiIO& io = ImGui::GetIO();
    ImVec2 center = ImVec2(io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f);
    ImGui::SetNextWindowPos(center, ImGuiCond_Appearing, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(500, 480), ImGuiCond_FirstUseEver);
    
    if (ImGui::Begin("Hotkey Settings", &g_showSettings, ImGuiWindowFlags_NoCollapse)) {
        ImGui::Text("Global Hotkeys (work from any application):");
        ImGui::Separator();
        ImGui::Spacing();
        
        ImGui::TextDisabled("Open Snippets:");
        ImGui::SameLine(200);
        ImGui::Text("Ctrl + Alt + G");
        
        ImGui::TextDisabled("Open Clipboard History:");
        ImGui::SameLine(200);
        ImGui::Text("Ctrl + Alt + H");
        
        ImGui::Spacing();
        ImGui::Text("When Overlay is Open:");
        ImGui::Separator();
        ImGui::Spacing();
        
        ImGui::TextDisabled("Navigate List:");
        ImGui::SameLine(200);
        ImGui::Text("Up / Down Arrow");
        
        ImGui::TextDisabled("Paste Selected:");
        ImGui::SameLine(200);
        ImGui::Text("Enter / Double-click");
        
        ImGui::TextDisabled("Create New Snippet:");
        ImGui::SameLine(200);
        ImGui::Text("Tab");
        
        ImGui::TextDisabled("Edit Snippet:");
        ImGui::SameLine(200);
        ImGui::Text("E (when search empty)");
        
        ImGui::TextDisabled("Delete Item:");
        ImGui::SameLine(200);
        ImGui::Text("Delete");
        
        ImGui::TextDisabled("Close Overlay:");
        ImGui::SameLine(200);
        ImGui::Text("Escape");
        
        ImGui::Spacing();
        ImGui::Text("In Create/Edit Mode:");
        ImGui::Separator();
        ImGui::Spacing();
        
        ImGui::TextDisabled("Save Snippet:");
        ImGui::SameLine(200);
        ImGui::Text("Ctrl + Enter");
        
        ImGui::TextDisabled("Cancel:");
        ImGui::SameLine(200);
        ImGui::Text("Escape");
        
        ImGui::Spacing();
        ImGui::Separator();
        ImGui::TextDisabled("Note: Custom hotkeys coming in a future version.");
        
        ImGui::Spacing();
        if (ImGui::Button("Close", ImVec2(100, 30))) {
            g_showSettings = false;
        }
    }
    ImGui::End();
}

// ============================================================================
// MAIN ENTRY POINT
// ============================================================================
int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, PWSTR pCmdLine, int nCmdShow)
{
    // Initialize database
    if (!Database::Get().Init("supersnippet.db")) return 1;

    // Create Windows window
    WNDCLASSEXW wc = { sizeof(wc), CS_CLASSDC, WndProc, 0L, 0L, GetModuleHandle(nullptr), 
                       nullptr, nullptr, nullptr, nullptr, L"SuperSnippet", nullptr };
    RegisterClassExW(&wc);
    
    // Window initially off-screen
    g_hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW | WS_EX_LAYERED, 
                             wc.lpszClassName, L"SuperSnippet Overlay", WS_POPUP, 
                             -32000, -32000, 1, 1, nullptr, nullptr, wc.hInstance, nullptr);

    SetLayeredWindowAttributes(g_hwnd, 0, 245, LWA_ALPHA); 

    if (!CreateDeviceD3D(g_hwnd)) {
        CleanupDeviceD3D();
        UnregisterClassW(wc.lpszClassName, wc.hInstance);
        return 1;
    }

    AddTrayIcon(g_hwnd);
    ShowWindow(g_hwnd, SW_SHOW); 
    UpdateWindow(g_hwnd);

    // ImGui Setup
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO(); (void)io;
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;

    SetupStyle();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_pd3dDevice, g_pd3dDeviceContext);

    // Initialize Overlay
    g_overlay.Init();

    // Clipboard Manager
    ClipboardMgr::Get().Init(g_hwnd);
    ClipboardMgr::Get().SetOnClipboardChange([](const std::string& text){ 
        Database::Get().AddClipboardEntry(text); 
    });

    // Hotkeys
    HotKeyManager::Get().Init(g_hwnd);
    HotKeyManager::Get().Register(HOTKEY_ID_SNIPPETS, MOD_CONTROL | MOD_ALT, 'G', OnHotkeySnippets);
    HotKeyManager::Get().Register(HOTKEY_ID_CLIPBOARD, MOD_CONTROL | MOD_ALT, 'H', OnHotkeyClipboard);

    // Overlay callbacks
    g_overlay.SetOnSelect(OnSnippetSelected);

    // Main Loop
    bool done = false;
    while (!done) {
        MSG msg;
        while (::PeekMessage(&msg, nullptr, 0U, 0U, PM_REMOVE)) {
            TranslateMessage(&msg);
            DispatchMessage(&msg);
            if (msg.message == WM_QUIT) done = true;
        }
        if (done) break;

        // If no overlay or settings visible, sleep to save CPU
        if (!g_showOverlay && !g_showSettings) {
            Sleep(10);
            continue; 
        }

        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        
        if (g_showOverlay) {
            ImGui::SetNextWindowPos(ImVec2(0, 0));
            ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
            g_overlay.Render(&g_showOverlay);
        }
        
        if (g_showSettings) {
            RenderSettingsDialog();
        }
        
        if (!g_showOverlay && !g_showSettings) {
            UpdateOverlayVisibility(false);
            ImGui::EndFrame(); 
        } else {
            ImGui::Render();
            const float clear_color[4] = { 0.12f, 0.12f, 0.12f, 1.0f }; 
            g_pd3dDeviceContext->OMSetRenderTargets(1, &g_mainRenderTargetView, nullptr);
            g_pd3dDeviceContext->ClearRenderTargetView(g_mainRenderTargetView, clear_color);
            ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
            g_pSwapChain->Present(1, 0);
        }
    }
    
    // Cleanup
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    CleanupDeviceD3D();
    RemoveTrayIcon(g_hwnd); 
    DestroyWindow(g_hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);

    return 0;
}

// ============================================================================
// DIRECTX 11 BOILERPLATE
// ============================================================================
bool CreateDeviceD3D(HWND hWnd) {
    DXGI_SWAP_CHAIN_DESC sd;
    ZeroMemory(&sd, sizeof(sd));
    sd.BufferCount = 2;
    sd.BufferDesc.Width = 0;
    sd.BufferDesc.Height = 0;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferDesc.RefreshRate.Numerator = 60;
    sd.BufferDesc.RefreshRate.Denominator = 1;
    sd.Flags = DXGI_SWAP_CHAIN_FLAG_ALLOW_MODE_SWITCH;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hWnd;
    sd.SampleDesc.Count = 1;
    sd.SampleDesc.Quality = 0;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    UINT createDeviceFlags = 0;
    D3D_FEATURE_LEVEL featureLevel;
    const D3D_FEATURE_LEVEL featureLevelArray[2] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
    HRESULT res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 
                    createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, 
                    &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    if (res == DXGI_ERROR_UNSUPPORTED) {
        res = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 
                    createDeviceFlags, featureLevelArray, 2, D3D11_SDK_VERSION, 
                    &sd, &g_pSwapChain, &g_pd3dDevice, &featureLevel, &g_pd3dDeviceContext);
    }
    if (res != S_OK) return false;

    CreateRenderTarget();
    return true;
}

void CleanupDeviceD3D() {
    CleanupRenderTarget();
    if (g_pSwapChain) { g_pSwapChain->Release(); g_pSwapChain = nullptr; }
    if (g_pd3dDeviceContext) { g_pd3dDeviceContext->Release(); g_pd3dDeviceContext = nullptr; }
    if (g_pd3dDevice) { g_pd3dDevice->Release(); g_pd3dDevice = nullptr; }
}

void CreateRenderTarget() {
    ID3D11Texture2D* pBackBuffer;
    g_pSwapChain->GetBuffer(0, IID_PPV_ARGS(&pBackBuffer));
    g_pd3dDevice->CreateRenderTargetView(pBackBuffer, nullptr, &g_mainRenderTargetView);
    pBackBuffer->Release();
}

void CleanupRenderTarget() {
    if (g_mainRenderTargetView) { g_mainRenderTargetView->Release(); g_mainRenderTargetView = nullptr; }
}

// ============================================================================
// WINDOW PROCEDURE
// ============================================================================
extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam);

LRESULT WINAPI WndProc(HWND hWnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    if (ImGui_ImplWin32_WndProcHandler(hWnd, msg, wParam, lParam)) return true;
    if (ClipboardMgr::Get().ProcessWin32Message(msg, wParam, lParam)) return 0;
    if (HotKeyManager::Get().ProcessWin32Message(msg, wParam, lParam)) return 0;

    switch (msg) {
    // Handle window dragging via WM_NCHITTEST
    // This makes the top 30 pixels of the window act like a title bar
    case WM_NCHITTEST: {
        LRESULT hit = DefWindowProcW(hWnd, msg, wParam, lParam);
        if (hit == HTCLIENT) {
            POINT pt = { LOWORD(lParam), HIWORD(lParam) };
            ScreenToClient(hWnd, &pt);
            if (pt.y < DRAG_BAR_HEIGHT) {
                return HTCAPTION; // Allow dragging from top area
            }
        }
        return hit;
    }
    
    case WM_TRAYICON:
        if (lParam == WM_LBUTTONDOWN) {
            ToggleOverlay(OverlayMode::Snippets);
        } else if (lParam == WM_RBUTTONDOWN) {
            HMENU hMenu = CreatePopupMenu();
            AppendMenu(hMenu, MF_STRING, 1001, L"Open Snippets");
            AppendMenu(hMenu, MF_STRING, 1002, L"Open Clipboard History");
            AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenu(hMenu, MF_STRING, 1003, L"Hotkey Settings...");
            AppendMenu(hMenu, MF_SEPARATOR, 0, NULL);
            AppendMenu(hMenu, MF_STRING, 1004, L"Exit SuperSnippet");
            
            POINT p; 
            GetCursorPos(&p);
            SetForegroundWindow(g_hwnd);
            int selection = TrackPopupMenu(hMenu, TPM_RETURNCMD | TPM_NONOTIFY, p.x, p.y, 0, g_hwnd, NULL);
            
            switch (selection) {
                case 1001: ToggleOverlay(OverlayMode::Snippets); break;
                case 1002: ToggleOverlay(OverlayMode::ClipboardHistory); break;
                case 1003: 
                    g_showSettings = true;
                    UpdateOverlayVisibility(true);
                    break;
                case 1004: PostQuitMessage(0); break;
            }
            DestroyMenu(hMenu);
        }
        return 0;
        
    case WM_SIZE:
        if (g_pd3dDevice != nullptr && wParam != SIZE_MINIMIZED) {
            CleanupRenderTarget();
            g_pSwapChain->ResizeBuffers(0, (UINT)LOWORD(lParam), (UINT)HIWORD(lParam), DXGI_FORMAT_UNKNOWN, 0);
            CreateRenderTarget();
        }
        return 0;
        
    case WM_SYSCOMMAND:
        if ((wParam & 0xfff0) == SC_KEYMENU) return 0;
        break;
        
    case WM_DESTROY: 
        PostQuitMessage(0); 
        return 0;
    }
    return ::DefWindowProcW(hWnd, msg, wParam, lParam);
}

#else
// Linux/MacOS stub
int main() { return 0; }
#endif
