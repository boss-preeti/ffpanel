#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cmath>
#include <cstring>
#include <string>
#include <vector>
#include <random>
#include <algorithm>
#include "mem.hpp"
#include "guest.hpp"
#include "offsets.hpp"
#include "overlay.hpp"
#include "features.hpp"
#include "license.hpp"

bool menu_init(HINSTANCE);
void menu_render();
void menu_shutdown();

struct Vec3 { float x, y, z; };

struct Enemy {
    uintptr_t obj;
    Vec3 pos, head;
    int  hp, team;
    float sx, sy, bh;
};
static std::vector<Enemy> g_en;

static bool world_to_screen(const float m[16], const Vec3& p, int sw, int sh,
                            float& sx, float& sy) {
    float w = m[12]*p.x + m[13]*p.y + m[14]*p.z + m[15];
    if (w < 0.01f) return false;
    float x = (m[0]*p.x + m[1]*p.y + m[2]*p.z + m[3]) / w;
    float y = (m[4]*p.x + m[5]*p.y + m[6]*p.z + m[7]) / w;
    sx = (sw * 0.5f) * (1.0f + x);
    sy = (sh * 0.5f) * (1.0f - y);
    return true;
}

static std::mt19937 g_rng(std::random_device{}());
static float fr(float lo, float hi) {
    std::uniform_real_distribution<float> d(lo, hi);
    return d(g_rng);
}
static float g_jx = fr(-1.0f, 1.0f), g_jy = fr(-1.0f, 1.0f);
static double g_last_aim = 0.0;

int WINAPI wWinMain(HINSTANCE hi, HINSTANCE, PWSTR, int) {
    {
        std::string hw = compute_hwid();
        wchar_t p[MAX_PATH]; GetModuleFileNameW(nullptr, p, MAX_PATH);
        std::wstring dir = p; dir = dir.substr(0, dir.find_last_of(L"\\/"));
        std::wstring hp = dir + L"\\HWID.txt";
        HANDLE f = CreateFileW(hp.c_str(), GENERIC_WRITE, 0, nullptr,
                               CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
        if (f != INVALID_HANDLE_VALUE) {
            DWORD wr = 0;
            WriteFile(f, hw.c_str(), (DWORD)hw.size(), &wr, nullptr);
            CloseHandle(f);
        }
        if (!license_check()) {
            std::wstring msg = L"HWID:\n" +
                std::wstring(hw.begin(), hw.end()) +
                L"\n\nlicense.txt missing or invalid.\n"
                L"Send this HWID to get a key.\n"
                L"https://discord.gg/MSpTXJffwm\n\n"
                L"(HWID.txt saved next to ffpanel.exe)";
            MessageBoxW(nullptr, msg.c_str(), L"CJ & Uwc \u2122", MB_ICONINFORMATION);
            return 2;
        }
    }

    config_load();

    if (!menu_init(hi)) {
        MessageBoxW(nullptr, L"Menu init failed.", L"CJ & Uwc \u2122", MB_ICONERROR);
        return 1;
    }

    Process p;
    const wchar_t* cands[] = {
        L"HD-Player.exe",
        L"dnplayer.exe",
        L"LdVBoxHeadless.exe",
        L"HD-PlayerConsole.exe",
        L"MEmuPlayer.exe",
        L"GP-Games.exe",
    };
    for (auto* exe : cands) {
        if (p.open(exe)) break;
    }
    if (!p.alive()) {
        MessageBoxW(nullptr,
            L"No emulator running.\n"
            L"Start BlueStacks / LDPlayer / Google Play Games with Free Fire, then run again.",
            L"CJ & Uwc \u2122", MB_ICONWARNING);
        menu_shutdown();
        return 1;
    }

    GuestMemory gm;
    if (!gm.locate(p)) {
        MessageBoxW(nullptr, L"Guest memory not located.",
                    L"CJ & Uwc \u2122", MB_ICONERROR);
        menu_shutdown();
        return 1;
    }

    Overlay ov;
    if (!ov.create()) {
        MessageBoxW(nullptr, L"Overlay failed.", L"CJ & Uwc \u2122", MB_ICONERROR);
        menu_shutdown();
        return 1;
    }

    while (g_running && !(GetAsyncKeyState(VK_END) & 1)) {
        if (GetAsyncKeyState(VK_F1) & 1) g_esp = !g_esp;
        if (GetAsyncKeyState(VK_F2) & 1) g_aim = !g_aim;
        if (GetAsyncKeyState(VK_F3) & 1) config_save();

        if (!gm.hostBase || !gm.il2cppBase) gm.locate(p);

        g_en.clear();
        // FILL: player walk from Il2CppDumper script.json (8 offsets)
        // uintptr_t playerManagerClass = 0x...;
        // uintptr_t playerClass        = 0x...;
        // uintptr_t listFieldOffset    = 0x...;
        // uintptr_t localFieldOffset   = 0x...;
        // uintptr_t posOffset          = 0x...;
        // uintptr_t headOffset         = 0x...;
        // uintptr_t hpOffset           = 0x...;
        // uintptr_t teamOffset         = 0x...;
        // uintptr_t deadOffset         = 0x...;

        ov.clear();

        if (g_esp) {
            int sw = ov.w, sh = ov.h;
            for (auto& e : g_en) {
                if (e.bh < 4.0f) continue;
                int r = 255 - (e.hp * 255 / 100);
                int g = (e.hp * 255 / 100);
                COLORREF col = RGB(r, g, 0);
                int bw = (int)(e.bh * 0.55f);
                int bx = (int)(e.sx - bw * 0.5f);
                int by = (int)(e.sy - e.bh);

                if (g_esp_box) ov.box(bx, by, bw, (int)e.bh, col);
                if (g_esp_health) {
                    int barH = (int)(e.bh * (e.hp / 100.0f));
                    ov.fill(bx - 4, by + (int)e.bh - barH, 2, barH, col);
                }
                if (g_esp_name) {
                    char buf[64];
                    snprintf(buf, sizeof(buf), "hp:%d", e.hp);
                    ov.text(bx, by - 16, buf, col);
                }
                if (g_esp_line) {
                    ov.line(sw / 2, sh, (int)e.sx, (int)e.sy, col);
                }
                if (g_esp_dist) {
                    float dx = e.pos.x, dy = e.pos.y;
                    float d = sqrtf(dx*dx + dy*dy) / 100.0f;
                    char buf[32];
                    snprintf(buf, sizeof(buf), "%.0fm", d);
                    ov.text(bx, by + (int)e.bh + 2, buf, col);
                }
            }
        }
        ov.present();

        if (g_aim && !g_en.empty()) {
            float cx = ov.w * 0.5f, cy = ov.h * 0.5f;
            Enemy* best = nullptr;
            float bestD = g_aim_fov * g_aim_fov;
            for (auto& e : g_en) {
                float dx = e.sx - cx;
                float dy = (e.sy - e.bh * 0.7f) - cy;
                float d2 = dx * dx + dy * dy;
                if (d2 < bestD) { bestD = d2; best = &e; }
            }
            double now = (double)GetTickCount64() / 1000.0;
            if (best && g_last_aim != 0.0 && (now - g_last_aim) >= 0.25) {
                float dx = best->sx - cx;
                float dy = (best->sy - best->bh * 0.7f) - cy;
                float len = sqrtf(dx * dx + dy * dy);
                if (len > 3.0f) { float k = 3.0f / len; dx *= k; dy *= k; }
                dx *= g_aim_smooth; dy *= g_aim_smooth;
                dx += g_jx * 0.5f + fr(-0.3f, 0.3f);
                dy += g_jy * 0.5f + fr(-0.3f, 0.3f);
                if (fabsf(dx) >= 1.5f || fabsf(dy) >= 1.5f) {
                    INPUT in{};
                    in.type = INPUT_MOUSE;
                    in.mi.dx = (LONG)dx;
                    in.mi.dy = (LONG)dy;
                    in.mi.dwFlags = MOUSEEVENTF_MOVE;
                    SendInput(1, &in, sizeof(in));
                }
            }
            if (!best) g_last_aim = 0.0;
            else if (g_last_aim == 0.0) g_last_aim = now;
        }

        menu_render();
        Sleep(1);
    }

    menu_shutdown();
    return 0;
}
