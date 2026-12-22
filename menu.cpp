#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d11.h>
#include <dxgi.h>
#include <shellapi.h>
#include <cstdio>
#include "imgui.h"
#include "imgui_impl_win32.h"
#include "imgui_impl_dx11.h"
#include "features.hpp"
#include "license.hpp"

#pragma comment(lib, "d3d11.lib")
#pragma comment(lib, "dxgi.lib")
#pragma comment(lib, "shell32.lib")

static ID3D11Device*           g_dev = nullptr;
static ID3D11DeviceContext*    g_ctx = nullptr;
static IDXGISwapChain*         g_swap = nullptr;
static ID3D11RenderTargetView* g_rtv = nullptr;
static HWND                    g_hwnd = nullptr;
static bool                    g_open = true;

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

static LRESULT WINAPI wnd_proc(HWND h, UINT m, WPARAM w, LPARAM l) {
    if (ImGui_ImplWin32_WndProcHandler(h, m, w, l)) return true;
    if (m == WM_SIZE && g_dev) {
        if (g_rtv) { g_rtv->Release(); g_rtv = nullptr; }
        if (g_swap && w != 0 && l != 0) {
            g_swap->ResizeBuffers(0, (UINT)l, (UINT)HIWORD(l), DXGI_FORMAT_UNKNOWN, 0);
            ID3D11Texture2D* bb = nullptr;
            g_swap->GetBuffer(0, IID_PPV_ARGS(&bb));
            if (bb) { g_dev->CreateRenderTargetView(bb, nullptr, &g_rtv); bb->Release(); }
        }
    }
    if (m == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(h, m, w, l);
}

static void style_dark() {
    ImGuiStyle& s = ImGui::GetStyle();
    s.WindowRounding = 6; s.FrameRounding = 4; s.GrabRounding = 4;
    s.WindowPadding = ImVec2(14, 14); s.FramePadding = ImVec2(10, 6);
    s.ItemSpacing = ImVec2(10, 8);
    s.Colors[ImGuiCol_WindowBg]       = ImVec4(0.06f, 0.06f, 0.07f, 0.96f);
    s.Colors[ImGuiCol_TitleBg]        = ImVec4(0.04f, 0.04f, 0.05f, 1.00f);
    s.Colors[ImGuiCol_TitleBgActive]  = ImVec4(0.10f, 0.10f, 0.12f, 1.00f);
    s.Colors[ImGuiCol_FrameBg]        = ImVec4(0.12f, 0.12f, 0.14f, 1.00f);
    s.Colors[ImGuiCol_FrameBgHovered] = ImVec4(0.18f, 0.18f, 0.22f, 1.00f);
    s.Colors[ImGuiCol_FrameBgActive]  = ImVec4(0.22f, 0.22f, 0.28f, 1.00f);
    s.Colors[ImGuiCol_Button]         = ImVec4(0.14f, 0.14f, 0.18f, 1.00f);
    s.Colors[ImGuiCol_ButtonHovered]  = ImVec4(0.22f, 0.22f, 0.30f, 1.00f);
    s.Colors[ImGuiCol_ButtonActive]   = ImVec4(0.28f, 0.28f, 0.38f, 1.00f);
    s.Colors[ImGuiCol_CheckMark]      = ImVec4(0.62f, 0.45f, 1.00f, 1.00f);
    s.Colors[ImGuiCol_SliderGrab]     = ImVec4(0.62f, 0.45f, 1.00f, 1.00f);
    s.Colors[ImGuiCol_SliderGrabActive]= ImVec4(0.72f, 0.55f, 1.00f, 1.00f);
}

bool menu_init(HINSTANCE hi) {
    WNDCLASSEXW wc{ sizeof(wc) };
    wc.lpfnWndProc = wnd_proc;
    wc.hInstance   = hi;
    wc.lpszClassName = L"cj_uwc_menu";
    wc.hCursor = LoadCursor(nullptr, IDC_ARROW);
    RegisterClassExW(&wc);

    g_hwnd = CreateWindowExW(0, wc.lpszClassName, L"CJ & Uwc \u2122  \u2014  Panel",
        WS_POPUP | WS_VISIBLE | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX,
        100, 100, 480, 600, nullptr, nullptr, hi, nullptr);
    if (!g_hwnd) return false;

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 2;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = g_hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    if (D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &sd, &g_swap, &g_dev, nullptr, &g_ctx) < 0)
        return false;

    ID3D11Texture2D* bb = nullptr;
    g_swap->GetBuffer(0, IID_PPV_ARGS(&bb));
    g_dev->CreateRenderTargetView(bb, nullptr, &g_rtv);
    bb->Release();

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    style_dark();
    ImGui_ImplWin32_Init(g_hwnd);
    ImGui_ImplDX11_Init(g_dev, g_ctx);
    return true;
}

void menu_render() {
    MSG msg;
    while (PeekMessageW(&msg, nullptr, 0, 0, PM_REMOVE)) {
        TranslateMessage(&msg); DispatchMessageW(&msg);
    }

    ImGui_ImplDX11_NewFrame();
    ImGui_ImplWin32_NewFrame();
    ImGui::NewFrame();

    ImGui::SetNextWindowPos(ImVec2(20, 20), ImGuiCond_FirstUseEver);
    ImGui::SetNextWindowSize(ImVec2(440, 560), ImGuiCond_FirstUseEver);
    ImGui::Begin("CJ & Uwc \u2122", &g_open,
                 ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoResize);

    if (ImGui::BeginTabBar("tabs")) {
        if (ImGui::BeginTabItem("Visual")) {
            ImGui::TextDisabled("ESP");
            ImGui::Separator();
            ImGui::Checkbox("Enable ESP", &g_esp);
            ImGui::Checkbox("Box", &g_esp_box);
            ImGui::Checkbox("Health bar", &g_esp_health);
            ImGui::Checkbox("Name", &g_esp_name);
            ImGui::Checkbox("Snapline", &g_esp_line);
            ImGui::Checkbox("Distance", &g_esp_dist);
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Aimbot")) {
            ImGui::TextDisabled("Aimbot");
            ImGui::Separator();
            ImGui::Checkbox("Enable", &g_aim);
            ImGui::SliderFloat("FOV", &g_aim_fov, 20.0f, 400.0f, "%.0f px");
            ImGui::SliderFloat("Smooth", &g_aim_smooth, 0.05f, 1.0f, "%.2f");
            ImGui::TextWrapped("Smooth < 0.2 looks robotic. Keep above 0.30 for main.");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Settings")) {
            if (ImGui::Button("Save config", ImVec2(200, 30))) config_save();
            ImGui::SameLine();
            if (ImGui::Button("Load config", ImVec2(200, 30))) config_load();
            ImGui::Separator();
            ImGui::TextDisabled("Hotkeys");
            ImGui::Text("F1  \u2014  toggle ESP");
            ImGui::Text("F2  \u2014  toggle Aimbot");
            ImGui::Text("F3  \u2014  save config");
            ImGui::Text("END \u2014  exit panel");
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("About")) {
            ImGui::Text("CJ & Uwc \u2122");
            ImGui::Separator();
            ImGui::TextWrapped("Panel for Free Fire PC (emulator). External read-only, "
                               "no injection, no root. Safe by construction.");
            ImGui::Spacing();
            std::string hw = compute_hwid();
            ImGui::Text("HWID:");
            ImGui::TextWrapped("%s", hw.c_str());
            ImGui::Text("License: valid");
            ImGui::Spacing();
            ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0.34f, 0.36f, 0.90f, 1.0f));
            ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4(0.44f, 0.46f, 1.0f, 1.0f));
            if (ImGui::Button("Join Discord  \u2014  support & updates", ImVec2(400, 44))) {
                ShellExecuteA(nullptr, "open", "https://discord.gg/MSpTXJffwm",
                              nullptr, nullptr, SW_SHOWNORMAL);
            }
            ImGui::PopStyleColor(2);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }

    ImGui::End();
    ImGui::Render();

    const float col[4] = { 0.06f, 0.06f, 0.07f, 1.0f };
    g_ctx->OMSetRenderTargets(1, &g_rtv, nullptr);
    g_ctx->ClearRenderTargetView(g_rtv, col);
    ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
    g_swap->Present(1, 0);
}

void menu_shutdown() {
    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    if (g_rtv) g_rtv->Release();
    if (g_swap) g_swap->Release();
    if (g_ctx) g_ctx->Release();
    if (g_dev) g_dev->Release();
    if (g_hwnd) DestroyWindow(g_hwnd);
}
