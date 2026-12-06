/*
 * PROJECT:     ArnavClock
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Windows 11 Focus Timer & macOS World Clock + Stopwatch
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <stdio.h>

#define IDC_WORLD_TXT   101
#define IDC_STOP_TXT    102
#define IDC_TIMER_TXT   103
#define IDC_BTN_SW_TOG  104
#define IDC_BTN_SW_RST  105
#define IDC_BTN_POMO25  106
#define IDC_BTN_BREAK5  107
#define IDC_BTN_TMR_RST 108
#define IDT_TICK        1

static HWND g_hWorld = NULL;
static HWND g_hStop = NULL;
static HWND g_hTimer = NULL;
static HFONT g_hFont = NULL;
static HFONT g_hBigFont = NULL;

static BOOL g_SwRunning = FALSE;
static DWORD g_SwTicks = 0;
static BOOL g_TimerRunning = FALSE;
static INT g_TimerSecs = 25 * 60;

static void FormatTimeWithOffset(const SYSTEMTIME* utc, int offsetMins, WCHAR* out, size_t cch)
{
    FILETIME ft;
    ULARGE_INTEGER ui;
    SYSTEMTIME adj;
    SystemTimeToFileTime(utc, &ft);
    ui.LowPart = ft.dwLowDateTime;
    ui.HighPart = ft.dwHighDateTime;
    ui.QuadPart += (LONGLONG)offsetMins * 60LL * 10000000LL;
    ft.dwLowDateTime = ui.LowPart;
    ft.dwHighDateTime = ui.HighPart;
    FileTimeToSystemTime(&ft, &adj);
    _snwprintf(out, cch - 1, L"%02u:%02u:%02u", adj.wHour, adj.wMinute, adj.wSecond);
    out[cch - 1] = L'\0';
}

static void UpdateClockDisplays(HWND hwnd)
{
    SYSTEMTIME stLocal, stUtc;
    WCHAR sLoc[32], sUtc[32], sNy[32], sTok[32], sInd[32];
    WCHAR worldBuf[320], swBuf[96], tmrBuf[96];

    GetLocalTime(&stLocal);
    GetSystemTime(&stUtc);
    _snwprintf(sLoc, _countof(sLoc) - 1, L"%02u:%02u:%02u", stLocal.wHour, stLocal.wMinute, stLocal.wSecond);
    sLoc[_countof(sLoc) - 1] = L'\0';

    FormatTimeWithOffset(&stUtc, 0, sUtc, _countof(sUtc));
    FormatTimeWithOffset(&stUtc, -300, sNy, _countof(sNy));
    FormatTimeWithOffset(&stUtc, 330, sInd, _countof(sInd));
    FormatTimeWithOffset(&stUtc, 540, sTok, _countof(sTok));

    _snwprintf(worldBuf, _countof(worldBuf) - 1,
               L"Local: %s  |  UTC: %s\r\n"
               L"New York (-5): %s  |  India (+5:30): %s  |  Tokyo (+9): %s",
               sLoc, sUtc, sNy, sInd, sTok);
    worldBuf[_countof(worldBuf) - 1] = L'\0';
    SetWindowTextW(g_hWorld, worldBuf);

    _snwprintf(swBuf, _countof(swBuf) - 1, L"Stopwatch: %02lu:%02lu:%02lu",
               g_SwTicks / 3600, (g_SwTicks / 60) % 60, g_SwTicks % 60);
    swBuf[_countof(swBuf) - 1] = L'\0';
    SetWindowTextW(g_hStop, swBuf);

    _snwprintf(tmrBuf, _countof(tmrBuf) - 1, L"Focus Timer: %02d:%02d (%s)",
               g_TimerSecs / 60, g_TimerSecs % 60, g_TimerRunning ? L"Active" : L"Paused");
    tmrBuf[_countof(tmrBuf) - 1] = L'\0';
    SetWindowTextW(g_hTimer, tmrBuf);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            g_hBigFont = CreateFontW(17, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            g_hWorld = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                     16, 14, 468, 44, hwnd, (HMENU)IDC_WORLD_TXT, NULL, NULL);
            g_hStop = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                    16, 72, 230, 26, hwnd, (HMENU)IDC_STOP_TXT, NULL, NULL);
            g_hTimer = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                     256, 72, 230, 26, hwnd, (HMENU)IDC_TIMER_TXT, NULL, NULL);

            {
                HWND b1 = CreateWindowW(L"BUTTON", L"Start/Pause SW", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        16, 108, 112, 32, hwnd, (HMENU)IDC_BTN_SW_TOG, NULL, NULL);
                HWND b2 = CreateWindowW(L"BUTTON", L"Reset SW", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        134, 108, 96, 32, hwnd, (HMENU)IDC_BTN_SW_RST, NULL, NULL);
                HWND b3 = CreateWindowW(L"BUTTON", L"25m Focus", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                        256, 108, 86, 32, hwnd, (HMENU)IDC_BTN_POMO25, NULL, NULL);
                HWND b4 = CreateWindowW(L"BUTTON", L"5m Break", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        348, 108, 76, 32, hwnd, (HMENU)IDC_BTN_BREAK5, NULL, NULL);
                HWND b5 = CreateWindowW(L"BUTTON", L"Stop", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        430, 108, 54, 32, hwnd, (HMENU)IDC_BTN_TMR_RST, NULL, NULL);
                HWND ctrls[] = { g_hWorld, b1, b2, b3, b4, b5 };
                for (int i = 0; i < 6; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
                SendMessageW(g_hStop, WM_SETFONT, (WPARAM)g_hBigFont, TRUE);
                SendMessageW(g_hTimer, WM_SETFONT, (WPARAM)g_hBigFont, TRUE);
            }
            UpdateClockDisplays(hwnd);
            SetTimer(hwnd, IDT_TICK, 1000, NULL);
            break;
        case WM_TIMER:
            if (wParam == IDT_TICK)
            {
                if (g_SwRunning) g_SwTicks++;
                if (g_TimerRunning && g_TimerSecs > 0)
                {
                    g_TimerSecs--;
                    if (g_TimerSecs == 0)
                    {
                        g_TimerRunning = FALSE;
                        UpdateClockDisplays(hwnd);
                        MessageBoxW(hwnd, L"Focus Session complete!", L"ArnavClock", MB_OK | MB_ICONINFORMATION);
                        break;
                    }
                }
                UpdateClockDisplays(hwnd);
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_BTN_SW_TOG) g_SwRunning = !g_SwRunning;
            else if (LOWORD(wParam) == IDC_BTN_SW_RST) { g_SwRunning = FALSE; g_SwTicks = 0; }
            else if (LOWORD(wParam) == IDC_BTN_POMO25) { g_TimerSecs = 25 * 60; g_TimerRunning = TRUE; }
            else if (LOWORD(wParam) == IDC_BTN_BREAK5) { g_TimerSecs = 5 * 60; g_TimerRunning = TRUE; }
            else if (LOWORD(wParam) == IDC_BTN_TMR_RST) { g_TimerRunning = FALSE; g_TimerSecs = 0; }
            UpdateClockDisplays(hwnd);
            break;
        case WM_DESTROY:
            KillTimer(hwnd, IDT_TICK);
            if (g_hBigFont) DeleteObject(g_hBigFont);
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
    wc.lpszClassName = L"ArnavClockClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"ArnavClockClass",
                                L"ArnavClock - World Clock, Stopwatch & Focus Timer",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                140, 140, 512, 190, NULL, NULL, hInstance, NULL);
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
