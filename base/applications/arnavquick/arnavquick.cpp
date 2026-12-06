/*
 * PROJECT:     ArnavQuick
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Windows 11-style Quick Settings Action Center Flyout for ArnavOS
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_QS_WIFI       101
#define IDC_QS_DOCK       102
#define IDC_QS_ALIGN      103
#define IDC_QS_NIGHT      104
#define IDC_QS_WALL       105
#define IDC_QS_AI         106
#define IDC_QS_SNAP       107
#define IDC_QS_SOUND      108
#define IDC_QS_SETTINGS   109
#define IDC_QS_CLOSE      110
#define IDC_QS_STATUS     111

static HWND g_hStatus = NULL;
static HFONT g_hFont = NULL;
static HFONT g_hTitleFont = NULL;
static HBRUSH g_hBgBrush = NULL;
static int g_WpIdx = 1;
static BOOL g_NightMode = FALSE;

static DWORD ReadDword(LPCWSTR name, DWORD defVal)
{
    HKEY hKey = NULL;
    DWORD val = defVal, cb = sizeof(val);
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        RegQueryValueExW(hKey, name, NULL, NULL, (LPBYTE)&val, &cb);
        RegCloseKey(hKey);
    }
    return val;
}

static void WriteDword(LPCWSTR name, DWORD val)
{
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, NULL,
                        REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        RegSetValueExW(hKey, name, 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        RegCloseKey(hKey);
    }
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ArnavOSShell",
                        SMTO_ABORTIFHUNG, 1000, NULL);
}

static void RefreshStatus(void)
{
    DWORD mode = ReadDword(L"FloatingDockMode", 1);
    DWORD center = ReadDword(L"DockWin11Center", 1);
    MEMORYSTATUSEX ms;
    WCHAR buf[256];
    LPCWSTR m = (mode == 1) ? L"3-Pill" : ((mode == 2) ? L"Compact" : L"Edge");

    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);

    _snwprintf(buf, _countof(buf) - 1,
               L"Taskbar: %s (%s) | RAM: %lu%% | Night: %s",
               m, center ? L"Win11 Center" : L"Left", ms.dwMemoryLoad, g_NightMode ? L"On" : L"Off");
    buf[_countof(buf) - 1] = L'\0';
    SetWindowTextW(g_hStatus, buf);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            g_hTitleFont = CreateFontW(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFont = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hBgBrush = CreateSolidBrush(RGB(244, 247, 252));

            HWND hHdr = CreateWindowW(L"STATIC", L"Quick Settings", WS_CHILD | WS_VISIBLE,
                                      16, 12, 200, 22, hwnd, NULL, NULL, NULL);
            HWND bClose = CreateWindowW(L"BUTTON", L"X", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        322, 10, 26, 24, hwnd, (HMENU)IDC_QS_CLOSE, NULL, NULL);
            SendMessageW(hHdr, WM_SETFONT, (WPARAM)g_hTitleFont, TRUE);
            SendMessageW(bClose, WM_SETFONT, (WPARAM)g_hFont, TRUE);

            LPCWSTR labels[9] = {
                L"Wi-Fi / Network", L"Taskbar Mode", L"Win11 Align",
                L"Night Theme",     L"Wallpaper",    L"ArnavAI",
                L"Snap Layouts",    L"Volume",       L"All Settings"
            };
            for (int i = 0; i < 9; ++i)
            {
                int col = i % 3;
                int row = i / 3;
                HWND b = CreateWindowW(L"BUTTON", labels[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       16 + col * 112, 44 + row * 48, 104, 40,
                                       hwnd, (HMENU)(INT_PTR)(IDC_QS_WIFI + i), NULL, NULL);
                SendMessageW(b, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            g_hStatus = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                      16, 194, 330, 22, hwnd, (HMENU)IDC_QS_STATUS, NULL, NULL);
            SendMessageW(g_hStatus, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            RefreshStatus();
            break;
        }
        case WM_ERASEBKGND:
        {
            RECT rc;
            GetClientRect(hwnd, &rc);
            FillRect((HDC)wParam, &rc, g_hBgBrush);
            return 1;
        }
        case WM_CTLCOLORSTATIC:
            SetBkMode((HDC)wParam, TRANSPARENT);
            SetTextColor((HDC)wParam, RGB(15, 23, 42));
            return (LRESULT)g_hBgBrush;
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            HPEN hPen = CreatePen(PS_SOLID, 1, RGB(203, 213, 225));
            HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
            HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            RoundRect(hdc, 0, 0, rc.right - 1, rc.bottom - 1, 14, 14);
            SelectObject(hdc, hOldBrush);
            SelectObject(hdc, hOldPen);
            DeleteObject(hPen);
            EndPaint(hwnd, &ps);
            break;
        }
        case WM_COMMAND:
            switch (LOWORD(wParam))
            {
                case IDC_QS_WIFI:
                    ShellExecuteW(hwnd, L"open", L"control.exe", L"ncpa.cpl", NULL, SW_SHOWNORMAL);
                    break;
                case IDC_QS_DOCK:
                    WriteDword(L"FloatingDockMode", (ReadDword(L"FloatingDockMode", 1) + 1) % 3);
                    RefreshStatus();
                    break;
                case IDC_QS_ALIGN:
                    WriteDword(L"DockWin11Center", ReadDword(L"DockWin11Center", 1) ? 0 : 1);
                    RefreshStatus();
                    break;
                case IDC_QS_NIGHT:
                    g_NightMode = !g_NightMode;
                    WriteDword(L"DockBgColor", g_NightMode ? RGB(24, 24, 27) : RGB(241, 245, 249));
                    WriteDword(L"DockTextColor", g_NightMode ? RGB(244, 244, 245) : RGB(15, 23, 42));
                    RefreshStatus();
                    break;
                case IDC_QS_WALL:
                {
                    WCHAR raw[MAX_PATH], path[MAX_PATH];
                    g_WpIdx = (g_WpIdx % 12) + 1;
                    _snwprintf(raw, _countof(raw) - 1, L"%%SystemRoot%%\\Web\\Wallpaper\\ArnavOS_Wallpaper_%02d.bmp", g_WpIdx);
                    raw[_countof(raw) - 1] = L'\0';
                    ExpandEnvironmentStringsW(raw, path, _countof(path));
                    SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, path, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
                    break;
                }
                case IDC_QS_AI:
                    ShellExecuteW(hwnd, L"open", L"arnav_ai.exe", NULL, NULL, SW_SHOWNORMAL);
                    break;
                case IDC_QS_SNAP:
                    ShellExecuteW(hwnd, L"open", L"arnavsnap.exe", NULL, NULL, SW_SHOWNORMAL);
                    break;
                case IDC_QS_SOUND:
                    ShellExecuteW(hwnd, L"open", L"sndvol32.exe", NULL, NULL, SW_SHOWNORMAL);
                    break;
                case IDC_QS_SETTINGS:
                    ShellExecuteW(hwnd, L"open", L"arnavsettings.exe", NULL, NULL, SW_SHOWNORMAL);
                    break;
                case IDC_QS_CLOSE:
                    PostQuitMessage(0);
                    break;
            }
            break;
        case WM_DESTROY:
            if (g_hBgBrush) DeleteObject(g_hBgBrush);
            if (g_hTitleFont) DeleteObject(g_hTitleFont);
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
    wc.hbrBackground = CreateSolidBrush(RGB(244, 247, 252));
    wc.lpszClassName = L"ArnavQuickClass";
    RegisterClassW(&wc);

    int w = 362;
    int h = 228;
    int x = GetSystemMetrics(SM_CXSCREEN) - w - 16;
    int y = GetSystemMetrics(SM_CYSCREEN) - h - 76;
    if (x < 20) x = 20;
    if (y < 20) y = 20;

    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"ArnavQuickClass", L"ArnavOS Quick Settings",
                                WS_POPUP | WS_VISIBLE,
                                x, y, w, h, NULL, NULL, hInstance, NULL);
    if (hwnd)
    {
        HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, h + 1, 14, 14);
        if (rgn) SetWindowRgn(hwnd, rgn, TRUE);
    }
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
