#include "features.hpp"
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <string>

bool  g_esp = true, g_esp_box = true, g_esp_health = true, g_esp_name = true;
bool  g_esp_line = false, g_esp_dist = true;
bool  g_aim = false;
float g_aim_fov = 90.0f, g_aim_smooth = 0.35f;
bool  g_running = true;

static std::wstring cfg_path() {
    wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH);
    std::wstring s = p; s = s.substr(0, s.find_last_of(L"\\/"));
    return s + L"\\config.ini";
}

void config_save() {
    FILE* f = _wfopen(cfg_path().c_str(), L"w");
    if (!f) return;
    fprintf(f, "esp=%d\nesp_box=%d\nesp_health=%d\nesp_name=%d\n"
               "esp_line=%d\nesp_dist=%d\naim=%d\nfov=%.1f\nsmooth=%.2f\n",
            g_esp, g_esp_box, g_esp_health, g_esp_name,
            g_esp_line, g_esp_dist, g_aim, g_aim_fov, g_aim_smooth);
    fclose(f);
}

void config_load() {
    FILE* f = _wfopen(cfg_path().c_str(), L"r");
    if (!f) return;
    int b[7] = {0};
    fscanf_s(f, "esp=%d\nesp_box=%d\nesp_health=%d\nesp_name=%d\n"
                "esp_line=%d\nesp_dist=%d\naim=%d\nfov=%f\nsmooth=%f\n",
             &b[0], &b[1], &b[2], &b[3], &b[4], &b[5], &b[6],
             &g_aim_fov, &g_aim_smooth);
    g_esp = b[0]; g_esp_box = b[1]; g_esp_health = b[2]; g_esp_name = b[3];
    g_esp_line = b[4]; g_esp_dist = b[5]; g_aim = b[6];
    fclose(f);
}
