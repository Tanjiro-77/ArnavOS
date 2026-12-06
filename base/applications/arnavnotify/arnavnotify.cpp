/*
 * PROJECT:     ArnavNotify
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Notification Center, Focus Mode & AI Daily System Briefing
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <stdio.h>

#define IDC_FEED_EDIT   101
#define IDC_BTN_FOCUS   102
#define IDC_BTN_BRIEF   103
#define IDC_BTN_REFRESH 104

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

static HWND g_hFeed = NULL;
static HFONT g_hFont = NULL;
static BOOL g_FocusMode = FALSE;

static void RefreshNotifications(void)
{
    MEMORYSTATUSEX ms;
    ULARGE_INTEGER freeBytes;
    WCHAR buf[1024];

    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    freeBytes.QuadPart = 0;
    GetDiskFreeSpaceExW(L"C:\\", &freeBytes, NULL, NULL);

    BOOL aiAlive = WaitNamedPipeW(L"\\\\.\\pipe\\ArnavAI", 30);

    _snwprintf(buf, _countof(buf) - 1,
               L"Focus Mode (Do Not Disturb): %s\r\n"
               L"----------------------------------------\r\n"
               L"[System] ArnavOS 1.0.0-release running smoothly.\r\n"
               L"[Memory] %lu%% RAM in use (%llu MB free).\r\n"
               L"[Storage] Drive C:\\ has %llu MB available.\r\n"
               L"[ArnavAI] Service pipe is %s.\r\n"
               L"[Network] WlanSvc Wi-Fi support enabled.",
               g_FocusMode ? L"ON" : L"OFF",
               ms.dwMemoryLoad, ms.ullAvailPhys / (1024ULL * 1024ULL),
               freeBytes.QuadPart / (1024ULL * 1024ULL),
               aiAlive ? L"CONNECTED" : L"STANDBY");
    buf[_countof(buf) - 1] = L'\0';
    SetWindowTextW(g_hFeed, buf);
}

static void RunAiBriefing(void)
{
    HMODULE hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
        LPCWSTR ans = pfn ? pfn(L"Give a quick system health briefing for RAM, CPU, and ArnavAI status") : NULL;
        if (ans)
        {
            WCHAR out[2048];
            _snwprintf(out, _countof(out) - 1, L"[ArnavAI Briefing]\r\n%s", ans);
            out[_countof(out) - 1] = L'\0';
            SetWindowTextW(g_hFeed, out);
        }
        FreeLibrary(hAi);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            g_hFeed = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                      WS_CHILD | WS_VISIBLE | ES_MULTILINE | ES_READONLY | WS_VSCROLL,
                                      12, 12, 356, 230, hwnd, (HMENU)IDC_FEED_EDIT, NULL, NULL);
            {
                HWND b1 = CreateWindowW(L"BUTTON", L"Focus Mode", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        12, 252, 112, 28, hwnd, (HMENU)IDC_BTN_FOCUS, NULL, NULL);
                HWND b2 = CreateWindowW(L"BUTTON", L"AI Briefing", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        132, 252, 114, 28, hwnd, (HMENU)IDC_BTN_BRIEF, NULL, NULL);
                HWND b3 = CreateWindowW(L"BUTTON", L"Refresh", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        254, 252, 114, 28, hwnd, (HMENU)IDC_BTN_REFRESH, NULL, NULL);
                HWND ctrls[] = { g_hFeed, b1, b2, b3 };
                for (int i = 0; i < 4; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            RefreshNotifications();
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_BTN_FOCUS)
            {
                g_FocusMode = !g_FocusMode;
                RefreshNotifications();
            }
            else if (LOWORD(wParam) == IDC_BTN_BRIEF)
                RunAiBriefing();
            else if (LOWORD(wParam) == IDC_BTN_REFRESH)
                RefreshNotifications();
            break;
        case WM_DESTROY:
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
    wc.lpszClassName = L"ArnavNotifyClass";
    RegisterClassW(&wc);

    int x = GetSystemMetrics(SM_CXSCREEN) - 400;
    if (x < 20) x = 20;
    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"ArnavNotifyClass",
                                L"ArnavOS Notifications & Focus",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                x, 60, 394, 326, NULL, NULL, hInstance, NULL);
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
