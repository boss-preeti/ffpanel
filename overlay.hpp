#pragma once
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <dwmapi.h>
#include <vector>
#include <string>

struct Overlay {
    HWND  hwnd = nullptr;
    HDC   memdc = nullptr;
    HBITMAP bmp = nullptr;
    void* bits = nullptr;
    int   w = 0, h = 0;

    bool create() {
        w = GetSystemMetrics(SM_CXSCREEN);
        h = GetSystemMetrics(SM_CYSCREEN);

        WNDCLASSEXW wc{ sizeof(wc) };
        wc.lpfnWndProc   = DefWindowProcW;
        wc.hInstance     = GetModuleHandleW(nullptr);
        wc.lpszClassName = L"ffpanel_ov";
        RegisterClassExW(&wc);

        hwnd = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW,
            wc.lpszClassName, L"", WS_POPUP,
            0, 0, w, h, nullptr, nullptr, wc.hInstance, nullptr);
        if (!hwnd) return false;

        HDC screen = GetDC(nullptr);
        memdc = CreateCompatibleDC(screen);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize        = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth       = w;
        bi.bmiHeader.biHeight      = -h;
        bi.bmiHeader.biPlanes      = 1;
        bi.bmiHeader.biBitCount    = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        bmp = CreateDIBSection(memdc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        SelectObject(memdc, bmp);
        ReleaseDC(nullptr, screen);

        ShowWindow(hwnd, SW_SHOW);
        return true;
    }

    void clear() { memset(bits, 0, (size_t)w * h * 4); }

    void present() {
        POINT s{0,0}, d{0,0};
        SIZE  sz{ w, h };
        BLENDFUNCTION bf{ AC_SRC_OVER, 0, 255, AC_SRC_ALPHA };
        UpdateLayeredWindow(hwnd, GetDC(nullptr), &d, &sz, memdc, &s, 0, &bf, ULW_ALPHA);
    }

    void box(int x, int y, int bw, int bh, COLORREF c) {
        HBRUSH b = CreateSolidBrush(c);
        RECT r{ x, y, x + bw, y + bh };
        FrameRect(memdc, &r, b);
        DeleteObject(b);
    }

    void fill(int x, int y, int bw, int bh, COLORREF c) {
        HBRUSH b = CreateSolidBrush(c);
        RECT r{ x, y, x + bw, y + bh };
        FillRect(memdc, &r, b);
        DeleteObject(b);
    }

    void line(int x1, int y1, int x2, int y2, COLORREF c) {
        HPEN p = CreatePen(PS_SOLID, 1, c);
        HGDIOBJ old = SelectObject(memdc, p);
        MoveToEx(memdc, x1, y1, nullptr);
        LineTo(memdc, x2, y2);
        SelectObject(memdc, old);
        DeleteObject(p);
    }

    void text(int x, int y, const char* s, COLORREF c) {
        SetBkMode(memdc, TRANSPARENT);
        SetTextColor(memdc, c);
        RECT r{ x, y, x + 240, y + 20 };
        DrawTextA(memdc, s, -1, &r, DT_LEFT | DT_TOP | DT_NOPREFIX);
    }

    ~Overlay() {
        if (bmp) DeleteObject(bmp);
        if (memdc) DeleteDC(memdc);
        if (hwnd) DestroyWindow(hwnd);
    }
};
