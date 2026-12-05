/*
 * PROJECT:     ArnavOS Desktop Widgets
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Live Clock, RAM Monitor, and Spotlight Wallpaper Widget
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <stdio.h>

#define IDC_INFO_LABEL  101
#define IDC_NEXT_WALL   102
#define IDT_REFRESH     1

static HWND g_hInfo = NULL;
static HFONT g_hFont = NULL;
static int g_WallpaperIndex = 1;

static void RefreshWidgetText(void)
{
    SYSTEMTIME st;
    MEMORYSTATUSEX ms;
    WCHAR buf[256];

    GetLocalTime(&st);
    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);

    ULONGLONG totalMB = ms.ullTotalPhys / (1024ULL * 1024ULL);
    ULONGLONG availMB = ms.ullAvailPhys / (1024ULL * 1024ULL);

    _snwprintf(buf, _countof(buf) - 1,
               L"ArnavOS Widgets\r\n"
               L"Time: %02u:%02u:%02u (%04u-%02u-%02u)\r\n"
               L"RAM: %lu%% used (%llu / %llu MB free)\r\n"
               L"ArnavAI: Win+Space | Spotlight #%02d",
               st.wHour, st.wMinute, st.wSecond, st.wYear, st.wMonth, st.wDay,
               ms.dwMemoryLoad, availMB, totalMB, g_WallpaperIndex);
    buf[_countof(buf) - 1] = L'\0';
    SetWindowTextW(g_hInfo, buf);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            g_hFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            g_hInfo = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                    14, 14, 272, 92, hwnd, (HMENU)IDC_INFO_LABEL, NULL, NULL);
            {
                HWND hBtn = CreateWindowW(L"BUTTON", L"Next Spotlight Wallpaper",
                                          WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          14, 114, 272, 28, hwnd, (HMENU)IDC_NEXT_WALL, NULL, NULL);
                SendMessageW(hBtn, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            SendMessageW(g_hInfo, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            RefreshWidgetText();
            SetTimer(hwnd, IDT_REFRESH, 1000, NULL);
            break;
        case WM_TIMER:
            if (wParam == IDT_REFRESH)
                RefreshWidgetText();
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_NEXT_WALL)
            {
                WCHAR rawPath[MAX_PATH], wpPath[MAX_PATH];
                g_WallpaperIndex = (g_WallpaperIndex % 12) + 1;
                _snwprintf(rawPath, _countof(rawPath) - 1,
                           L"%%SystemRoot%%\\Web\\Wallpaper\\ArnavOS_Wallpaper_%02d.bmp", g_WallpaperIndex);
                rawPath[_countof(rawPath) - 1] = L'\0';
                ExpandEnvironmentStringsW(rawPath, wpPath, _countof(wpPath));
                SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, wpPath, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
                RefreshWidgetText();
            }
            break;
        case WM_DESTROY:
            KillTimer(hwnd, IDT_REFRESH);
            if (g_hFont) DeleteObject(g_hFont);
            PostQuitMessage(0);
            break;
        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ArnavWidgetsClass";

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        WS_EX_TOOLWINDOW,
        L"ArnavWidgetsClass",
        L"ArnavOS Widgets",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        24, 60, 316, 190,
        NULL, NULL, hInstance, NULL);

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}
