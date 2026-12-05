/*
 * PROJECT:     ArnavOS Settings
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Windows + macOS style System Settings for ArnavOS
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_NAV_SYSTEM      101
#define IDC_NAV_NETWORK     102
#define IDC_NAV_THEMES      103
#define IDC_NAV_AI          104
#define IDC_ACTION_PRIMARY  201
#define IDC_ACTION_SECOND   202

static int g_CurrentTab = 0;
static HWND g_hTitle = NULL;
static HWND g_hBody = NULL;
static HWND g_hBtnPrimary = NULL;
static HWND g_hBtnSecond = NULL;
static HFONT g_hFontTitle = NULL;
static HFONT g_hFontBody = NULL;

static void UpdateTabContent(HWND hwnd)
{
    WCHAR buf[1024];
    MEMORYSTATUSEX ms;
    SYSTEM_INFO si;

    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    GetSystemInfo(&si);

    if (g_CurrentTab == 0)
    {
        ULONGLONG ramMB = ms.ullTotalPhys / (1024ULL * 1024ULL);
        SetWindowTextW(g_hTitle, L"System & About ArnavOS");
        _snwprintf(buf, _countof(buf) - 1,
                   L"OS Name: ArnavOS 1.0.0-release\r\n"
                   L"Publisher: Arnav Khari (Copyright 2026)\r\n"
                   L"CPU Logical Cores: %lu\r\n"
                   L"Installed RAM: %llu MB (%lu%% in use)\r\n"
                   L"Compatibility: NT Win32 (.exe / .msi supported)",
                   si.dwNumberOfProcessors, ramMB, ms.dwMemoryLoad);
        buf[_countof(buf) - 1] = L'\0';
        SetWindowTextW(g_hBody, buf);
        SetWindowTextW(g_hBtnPrimary, L"System Properties (sysdm.cpl)");
        SetWindowTextW(g_hBtnSecond, L"About ArnavOS (winver)");
        ShowWindow(g_hBtnPrimary, SW_SHOW);
        ShowWindow(g_hBtnSecond, SW_SHOW);
    }
    else if (g_CurrentTab == 1)
    {
        SetWindowTextW(g_hTitle, L"Network & Wi-Fi");
        SetWindowTextW(g_hBody,
                       L"WLAN AutoConfig (WlanSvc): Enabled\r\n"
                       L"Manage Wi-Fi adapters, Ethernet, IP/DNS, and proxy settings.");
        SetWindowTextW(g_hBtnPrimary, L"Open Network Connections");
        SetWindowTextW(g_hBtnSecond, L"Internet Options");
        ShowWindow(g_hBtnPrimary, SW_SHOW);
        ShowWindow(g_hBtnSecond, SW_SHOW);
    }
    else if (g_CurrentTab == 2)
    {
        SetWindowTextW(g_hTitle, L"Personalization & Themes");
        SetWindowTextW(g_hBody,
                       L"Available Visual Styles:\r\n"
                       L" - ArnavOS Frosted Light (Default)\r\n"
                       L" - ArnavOS Dark Horizon\r\n\r\n"
                       L"Wallpapers: 12 Spotlight images in Web\\Wallpaper.");
        SetWindowTextW(g_hBtnPrimary, L"Appearance & Themes");
        SetWindowTextW(g_hBtnSecond, L"Next Spotlight Wallpaper");
        ShowWindow(g_hBtnPrimary, SW_SHOW);
        ShowWindow(g_hBtnSecond, SW_SHOW);
    }
    else
    {
        ULONGLONG ramGB = ms.ullTotalPhys / (1024ULL * 1024ULL * 1024ULL);
        LPCWSTR model = (ramGB >= 16) ? L"llama3.1:8b" : ((ramGB >= 7) ? L"llama3.2:3b" : L"qwen2.5:1.5b");
        SetWindowTextW(g_hTitle, L"ArnavAI & Ollama");
        _snwprintf(buf, _countof(buf) - 1,
                   L"AI Service: aisvc (\\\\.\\pipe\\ArnavAI)\r\n"
                   L"Endpoint: http://localhost:11434/api/generate\r\n"
                   L"Auto-Selected Model for %llu GB RAM: %s\r\n"
                   L"Global Hotkey: Win + Space (ArnavAI Copilot)",
                   ramGB, model);
        buf[_countof(buf) - 1] = L'\0';
        SetWindowTextW(g_hBody, buf);
        SetWindowTextW(g_hBtnPrimary, L"Launch ArnavAI Copilot");
        SetWindowTextW(g_hBtnSecond, L"Run Ollama Setup");
        ShowWindow(g_hBtnPrimary, SW_SHOW);
        ShowWindow(g_hBtnSecond, SW_SHOW);
    }
    InvalidateRect(hwnd, NULL, TRUE);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            g_hFontTitle = CreateFontW(22, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            g_hFontBody = CreateFontW(15, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");

            CreateWindowW(L"BUTTON", L"System & About", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                          16, 24, 150, 34, hwnd, (HMENU)IDC_NAV_SYSTEM, NULL, NULL);
            CreateWindowW(L"BUTTON", L"Network & Wi-Fi", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                          16, 66, 150, 34, hwnd, (HMENU)IDC_NAV_NETWORK, NULL, NULL);
            CreateWindowW(L"BUTTON", L"Themes & Display", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                          16, 108, 150, 34, hwnd, (HMENU)IDC_NAV_THEMES, NULL, NULL);
            CreateWindowW(L"BUTTON", L"ArnavAI & Ollama", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                          16, 150, 150, 34, hwnd, (HMENU)IDC_NAV_AI, NULL, NULL);

            g_hTitle = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                     192, 24, 460, 30, hwnd, NULL, NULL, NULL);
            g_hBody = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                    192, 66, 460, 170, hwnd, NULL, NULL, NULL);
            g_hBtnPrimary = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          192, 250, 210, 34, hwnd, (HMENU)IDC_ACTION_PRIMARY, NULL, NULL);
            g_hBtnSecond = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         414, 250, 210, 34, hwnd, (HMENU)IDC_ACTION_SECOND, NULL, NULL);

            SendMessageW(g_hTitle, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
            SendMessageW(g_hBody, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
            UpdateTabContent(hwnd);
            break;
        }
        case WM_COMMAND:
        {
            WORD id = LOWORD(wParam);
            if (id >= IDC_NAV_SYSTEM && id <= IDC_NAV_AI)
            {
                g_CurrentTab = id - IDC_NAV_SYSTEM;
                UpdateTabContent(hwnd);
            }
            else if (id == IDC_ACTION_PRIMARY)
            {
                if (g_CurrentTab == 0)
                    ShellExecuteW(hwnd, L"open", L"control.exe", L"sysdm.cpl", NULL, SW_SHOWNORMAL);
                else if (g_CurrentTab == 1)
                    ShellExecuteW(hwnd, L"open", L"control.exe", L"ncpa.cpl", NULL, SW_SHOWNORMAL);
                else if (g_CurrentTab == 2)
                    ShellExecuteW(hwnd, L"open", L"control.exe", L"desk.cpl", NULL, SW_SHOWNORMAL);
                else
                    ShellExecuteW(hwnd, L"open", L"arnav_ai.exe", NULL, NULL, SW_SHOWNORMAL);
            }
            else if (id == IDC_ACTION_SECOND)
            {
                if (g_CurrentTab == 0)
                    ShellExecuteW(hwnd, L"open", L"winver.exe", NULL, NULL, SW_SHOWNORMAL);
                else if (g_CurrentTab == 1)
                    ShellExecuteW(hwnd, L"open", L"control.exe", L"inetcpl.cpl", NULL, SW_SHOWNORMAL);
                else if (g_CurrentTab == 2)
                {
                    static int wpIdx = 1;
                    WCHAR wpPath[MAX_PATH], rawPath[MAX_PATH];
                    wpIdx = (wpIdx % 12) + 1;
                    _snwprintf(rawPath, _countof(rawPath) - 1,
                               L"%%SystemRoot%%\\Web\\Wallpaper\\ArnavOS_Wallpaper_%02d.bmp", wpIdx);
                    rawPath[_countof(rawPath) - 1] = L'\0';
                    ExpandEnvironmentStringsW(rawPath, wpPath, _countof(wpPath));
                    SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, wpPath, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
                }
                else
                    ShellExecuteW(hwnd, L"open", L"cmd.exe", L"/c %SystemRoot%\\arnav_ai_setup.cmd", NULL, SW_SHOWNORMAL);
            }
            break;
        }
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT sidebar = { 0, 0, 180, 420 };
            HBRUSH hSide = CreateSolidBrush(RGB(238, 242, 247));
            FillRect(hdc, &sidebar, hSide);
            DeleteObject(hSide);
            EndPaint(hwnd, &ps);
            break;
        }
        case WM_DESTROY:
            if (g_hFontTitle) DeleteObject(g_hFontTitle);
            if (g_hFontBody) DeleteObject(g_hFontBody);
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
    wc.lpszClassName = L"ArnavSettingsClass";

    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(
        0,
        L"ArnavSettingsClass",
        L"ArnavOS Settings",
        WS_OVERLAPPEDWINDOW | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 680, 380,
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
