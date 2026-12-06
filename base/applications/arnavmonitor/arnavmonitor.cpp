/*
 * PROJECT:     ArnavMonitor
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Live System, Disk, and ArnavAI/Ollama Health Monitor
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_STATS_TXT    101
#define IDC_BTN_START_AI 102
#define IDC_BTN_OLLAMA   103
#define IDC_BTN_TASKMGR  104
#define IDT_MON_TIMER    1

static HWND g_hStats = NULL;
static HFONT g_hFont = NULL;
static ULONGLONG g_PrevIdle = 0, g_PrevKernel = 0, g_PrevUser = 0;

static ULONG GetCpuPct(void)
{
    FILETIME ftIdle, ftKernel, ftUser;
    if (!GetSystemTimes(&ftIdle, &ftKernel, &ftUser)) return 0;
    ULARGE_INTEGER uI, uK, uU;
    uI.LowPart = ftIdle.dwLowDateTime; uI.HighPart = ftIdle.dwHighDateTime;
    uK.LowPart = ftKernel.dwLowDateTime; uK.HighPart = ftKernel.dwHighDateTime;
    uU.LowPart = ftUser.dwLowDateTime; uU.HighPart = ftUser.dwHighDateTime;
    ULONGLONG dI = uI.QuadPart - g_PrevIdle;
    ULONGLONG dK = uK.QuadPart - g_PrevKernel;
    ULONGLONG dU = uU.QuadPart - g_PrevUser;
    g_PrevIdle = uI.QuadPart; g_PrevKernel = uK.QuadPart; g_PrevUser = uU.QuadPart;
    ULONGLONG tot = dK + dU;
    return tot ? (ULONG)(((tot - dI) * 100ULL) / tot) : 0;
}

static void RefreshStats(void)
{
    MEMORYSTATUSEX ms;
    SYSTEM_INFO si;
    ULARGE_INTEGER freeBytes, totalBytes;
    WCHAR buf[1024];

    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    GetSystemInfo(&si);

    freeBytes.QuadPart = 0; totalBytes.QuadPart = 0;
    GetDiskFreeSpaceExW(L"C:\\", &freeBytes, &totalBytes, NULL);

    BOOL pipeAlive = WaitNamedPipeW(L"\\\\.\\pipe\\ArnavAI", 50);
    ULONGLONG ramGB = ms.ullTotalPhys / (1024ULL * 1024ULL * 1024ULL);
    LPCWSTR model = (ramGB >= 16) ? L"llama3.1:8b" : ((ramGB >= 7) ? L"llama3.2:3b" : L"qwen2.5:1.5b");

    _snwprintf(buf, _countof(buf) - 1,
               L"ArnavOS 1.0.0-release Health Monitor\r\n"
               L"----------------------------------------\r\n"
               L"CPU Cores: %lu  |  CPU Load: %lu%%\r\n"
               L"RAM: %lu%% used (%llu MB free / %llu MB total)\r\n"
               L"Drive C:\\ Free: %llu MB / %llu MB\r\n"
               L"Uptime: %lu minutes\r\n"
               L"ArnavAI Pipe (\\\\.\\pipe\\ArnavAI): %s\r\n"
               L"Recommended Ollama Model: %s",
               si.dwNumberOfProcessors, GetCpuPct(),
               ms.dwMemoryLoad, ms.ullAvailPhys / (1024ULL * 1024ULL), ms.ullTotalPhys / (1024ULL * 1024ULL),
               freeBytes.QuadPart / (1024ULL * 1024ULL), totalBytes.QuadPart / (1024ULL * 1024ULL),
               GetTickCount() / 60000,
               pipeAlive ? L"ONLINE" : L"OFFLINE (Start aisvc)",
               model);
    buf[_countof(buf) - 1] = L'\0';
    SetWindowTextW(g_hStats, buf);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            g_hFont = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            g_hStats = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                     14, 14, 410, 176, hwnd, (HMENU)IDC_STATS_TXT, NULL, NULL);
            HWND b1 = CreateWindowW(L"BUTTON", L"Start aisvc", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    14, 200, 128, 30, hwnd, (HMENU)IDC_BTN_START_AI, NULL, NULL);
            HWND b2 = CreateWindowW(L"BUTTON", L"Install Ollama", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    150, 200, 134, 30, hwnd, (HMENU)IDC_BTN_OLLAMA, NULL, NULL);
            HWND b3 = CreateWindowW(L"BUTTON", L"Task Manager", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                    292, 200, 132, 30, hwnd, (HMENU)IDC_BTN_TASKMGR, NULL, NULL);

            HWND ctrls[] = { g_hStats, b1, b2, b3 };
            for (int i = 0; i < 4; ++i)
                SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            RefreshStats();
            SetTimer(hwnd, IDT_MON_TIMER, 1000, NULL);
            break;
        }
        case WM_TIMER:
            if (wParam == IDT_MON_TIMER) RefreshStats();
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_BTN_START_AI)
                ShellExecuteW(hwnd, L"open", L"sc.exe", L"start aisvc", NULL, SW_HIDE);
            else if (LOWORD(wParam) == IDC_BTN_OLLAMA)
                ShellExecuteW(hwnd, L"open", L"cmd.exe", L"/k %SystemRoot%\\arnav_ai_setup.cmd", NULL, SW_SHOWNORMAL);
            else if (LOWORD(wParam) == IDC_BTN_TASKMGR)
                ShellExecuteW(hwnd, L"open", L"taskmgr.exe", NULL, NULL, SW_SHOWNORMAL);
            break;
        case WM_DESTROY:
            KillTimer(hwnd, IDT_MON_TIMER);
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
    wc.lpszClassName = L"ArnavMonitorClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"ArnavMonitorClass", L"ArnavMonitor - System & AI Health",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE,
                                180, 140, 452, 282, NULL, NULL, hInstance, NULL);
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
