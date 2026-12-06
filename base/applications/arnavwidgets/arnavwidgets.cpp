/*
 * PROJECT:     ArnavOS Desktop Essentials & Productivity Cards
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Windows 12-style grouped Essentials + AI/Productivity desktop cards
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_HEADER_TXT   100
#define IDC_APP_BASE     200
#define IDC_NEXT_WALL    300
#define IDC_WF_CODE      301
#define IDC_WF_AI        302
#define IDC_WF_QUICK     303
#define IDC_CYCLE_THEME  304
#define IDT_REFRESH      1

typedef struct _TILE_ITEM
{
    LPCWSTR label;
    LPCWSTR exe;
    LPCWSTR args;
} TILE_ITEM;

static const TILE_ITEM g_Tiles[12] = {
    /* Essentials (left 2x3) */
    { L"Files",       L"arnavfiles.exe",    NULL },
    { L"Settings",    L"arnavsettings.exe", NULL },
    { L"ArnavStore",  L"rapps.exe",         NULL },
    { L"Calc",        L"calc.exe",          NULL },
    { L"Paint",       L"mspaint.exe",       NULL },
    { L"Network",     L"control.exe",       L"ncpa.cpl" },
    /* AI & Productivity (right 2x3) */
    { L"ArnavAI",     L"arnav_ai.exe",      NULL },
    { L"ArnavNotes",  L"arnavnotes.exe",    NULL },
    { L"Launcher",    L"arnavlauncher.exe", NULL },
    { L"Monitor",     L"arnavmonitor.exe",  NULL },
    { L"Terminal",    L"arnavterminal.exe", NULL },
    { L"Notepad",     L"notepad.exe",       NULL }
};

static HWND g_hHeader = NULL;
static HFONT g_hFont = NULL;
static HFONT g_hTitleFont = NULL;
static HBRUSH g_hBgBrush = NULL;
static int g_WallpaperIndex = 1;
static DWORD g_WidgetTheme = 0;
static DWORD g_WidgetOpacity = 244;
static WCHAR g_OwnerName[48] = L"Arnav";
static COLORREF g_BgColor = RGB(255, 255, 255);
static COLORREF g_CardColor = RGB(244, 247, 252);
static COLORREF g_TextColor = RGB(15, 23, 42);

static void LoadWidgetPreferences(HWND hwnd)
{
    HKEY hKey = NULL;
    g_WidgetTheme = 0;
    g_WidgetOpacity = 244;
    lstrcpynW(g_OwnerName, L"Arnav", _countof(g_OwnerName));

    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        DWORD val = 0, cb = sizeof(val);
        if (RegQueryValueExW(hKey, L"ThemeMode", NULL, NULL, (LPBYTE)&val, &cb) == ERROR_SUCCESS && val <= 3)
            g_WidgetTheme = val;
        cb = sizeof(val);
        if (RegQueryValueExW(hKey, L"Opacity", NULL, NULL, (LPBYTE)&val, &cb) == ERROR_SUCCESS && val >= 160 && val <= 255)
            g_WidgetOpacity = val;
        cb = sizeof(g_OwnerName);
        RegQueryValueExW(hKey, L"OwnerName", NULL, NULL, (LPBYTE)g_OwnerName, &cb);
        g_OwnerName[_countof(g_OwnerName) - 1] = L'\0';
        RegCloseKey(hKey);
    }

    if (g_WidgetTheme == 1)
    {
        g_BgColor = RGB(18, 24, 38);
        g_CardColor = RGB(30, 41, 59);
        g_TextColor = RGB(241, 245, 249);
    }
    else if (g_WidgetTheme == 2)
    {
        g_BgColor = RGB(8, 47, 73);
        g_CardColor = RGB(12, 74, 110);
        g_TextColor = RGB(224, 242, 254);
    }
    else if (g_WidgetTheme == 3)
    {
        g_BgColor = RGB(254, 243, 199);
        g_CardColor = RGB(253, 230, 138);
        g_TextColor = RGB(120, 53, 15);
    }
    else
    {
        g_BgColor = RGB(250, 252, 255);
        g_CardColor = RGB(238, 242, 247);
        g_TextColor = RGB(15, 23, 42);
    }

    if (g_hBgBrush) DeleteObject(g_hBgBrush);
    g_hBgBrush = CreateSolidBrush(g_BgColor);

    if (hwnd)
    {
        typedef BOOL (WINAPI *PFN_SLWA)(HWND, COLORREF, BYTE, DWORD);
        LONG_PTR ex = GetWindowLongPtrW(hwnd, GWL_EXSTYLE);
        if (g_WidgetOpacity < 255)
        {
            SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex | 0x00080000L);
            HMODULE hUser = GetModuleHandleW(L"user32.dll");
            PFN_SLWA pfn = hUser ? (PFN_SLWA)GetProcAddress(hUser, "SetLayeredWindowAttributes") : NULL;
            if (pfn) pfn(hwnd, 0, (BYTE)g_WidgetOpacity, 0x00000002L);
        }
        else if (ex & 0x00080000L)
        {
            SetWindowLongPtrW(hwnd, GWL_EXSTYLE, ex & ~0x00080000L);
        }
        InvalidateRect(hwnd, NULL, TRUE);
    }
}

static void RefreshHeader(void)
{
    SYSTEMTIME st;
    MEMORYSTATUSEX ms;
    WCHAR buf[160];

    GetLocalTime(&st);
    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);

    _snwprintf(buf, _countof(buf) - 1,
               L"%s  |  %02u:%02u  |  %04u-%02u-%02u  |  RAM %lu%%",
               g_OwnerName, st.wHour, st.wMinute, st.wYear, st.wMonth, st.wDay, ms.dwMemoryLoad);
    buf[_countof(buf) - 1] = L'\0';
    SetWindowTextW(g_hHeader, buf);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            g_hTitleFont = CreateFontW(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            g_hFont = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");

            g_hHeader = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                      16, 10, 460, 22, hwnd, (HMENU)IDC_HEADER_TXT, NULL, NULL);
            HWND hEss = CreateWindowW(L"STATIC", L"Essentials", WS_CHILD | WS_VISIBLE,
                                      18, 40, 180, 20, hwnd, NULL, NULL, NULL);
            HWND hProd = CreateWindowW(L"STATIC", L"AI & Productivity", WS_CHILD | WS_VISIBLE,
                                       256, 40, 200, 20, hwnd, NULL, NULL, NULL);

            SendMessageW(g_hHeader, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(hEss, WM_SETFONT, (WPARAM)g_hTitleFont, TRUE);
            SendMessageW(hProd, WM_SETFONT, (WPARAM)g_hTitleFont, TRUE);

            /* Left card: 2 cols x 3 rows */
            for (int i = 0; i < 6; ++i)
            {
                int col = i % 2;
                int row = i / 2;
                HWND hb = CreateWindowW(L"BUTTON", g_Tiles[i].label, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        18 + col * 104, 66 + row * 48, 96, 40,
                                        hwnd, (HMENU)(INT_PTR)(IDC_APP_BASE + i), NULL, NULL);
                SendMessageW(hb, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }

            /* Right card: 2 cols x 3 rows */
            for (int i = 6; i < 12; ++i)
            {
                int j = i - 6;
                int col = j % 2;
                int row = j / 2;
                HWND hb = CreateWindowW(L"BUTTON", g_Tiles[i].label, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        256 + col * 104, 66 + row * 48, 96, 40,
                                        hwnd, (HMENU)(INT_PTR)(IDC_APP_BASE + i), NULL, NULL);
                SendMessageW(hb, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }

            HWND hWall = CreateWindowW(L"BUTTON", L"Next Wall",
                                       WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       18, 222, 82, 28, hwnd, (HMENU)IDC_NEXT_WALL, NULL, NULL);
            HWND hThemeBtn = CreateWindowW(L"BUTTON", L"Style",
                                           WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                           106, 222, 64, 28, hwnd, (HMENU)IDC_CYCLE_THEME, NULL, NULL);
            HWND hWf1 = CreateWindowW(L"BUTTON", L"Code Mode",
                                      WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      176, 222, 92, 28, hwnd, (HMENU)IDC_WF_CODE, NULL, NULL);
            HWND hWf2 = CreateWindowW(L"BUTTON", L"AI Mode",
                                      WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      274, 222, 84, 28, hwnd, (HMENU)IDC_WF_AI, NULL, NULL);
            HWND hWf3 = CreateWindowW(L"BUTTON", L"Quick Ctrl",
                                      WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      364, 222, 94, 28, hwnd, (HMENU)IDC_WF_QUICK, NULL, NULL);
            SendMessageW(hWall, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(hThemeBtn, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(hWf1, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(hWf2, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(hWf3, WM_SETFONT, (WPARAM)g_hFont, TRUE);

            LoadWidgetPreferences(hwnd);
            RefreshHeader();
            SetTimer(hwnd, IDT_REFRESH, 1000, NULL);
            break;
        }
        case WM_ERASEBKGND:
        {
            RECT rc;
            GetClientRect(hwnd, &rc);
            if (!g_hBgBrush) g_hBgBrush = CreateSolidBrush(g_BgColor);
            FillRect((HDC)wParam, &rc, g_hBgBrush);
            return 1;
        }
        case WM_CTLCOLORSTATIC:
        {
            SetTextColor((HDC)wParam, g_TextColor);
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)(g_hBgBrush ? g_hBgBrush : GetStockObject(NULL_BRUSH));
        }
        case WM_SETTINGCHANGE:
            if (!lParam || wcscmp((LPCWSTR)lParam, L"ArnavOSWidgets") == 0)
            {
                LoadWidgetPreferences(hwnd);
                RefreshHeader();
            }
            break;
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rLeft = { 10, 34, 230, 214 };
            RECT rRight = { 248, 34, 468, 214 };
            HBRUSH hCard = CreateSolidBrush(g_CardColor);
            FillRect(hdc, &rLeft, hCard);
            FillRect(hdc, &rRight, hCard);
            DeleteObject(hCard);
            EndPaint(hwnd, &ps);
            break;
        }
        case WM_TIMER:
            if (wParam == IDT_REFRESH) RefreshHeader();
            break;
        case WM_COMMAND:
        {
            WORD id = LOWORD(wParam);
            if (id >= IDC_APP_BASE && id < IDC_APP_BASE + 12)
            {
                int idx = id - IDC_APP_BASE;
                ShellExecuteW(hwnd, L"open", g_Tiles[idx].exe, g_Tiles[idx].args, NULL, SW_SHOWNORMAL);
            }
            else if (id == IDC_WF_CODE)
            {
                ShellExecuteW(hwnd, L"open", L"arnavterminal.exe", NULL, NULL, SW_SHOWNORMAL);
                ShellExecuteW(hwnd, L"open", L"arnavnotes.exe", NULL, NULL, SW_SHOWNORMAL);
                ShellExecuteW(hwnd, L"open", L"arnavfiles.exe", NULL, NULL, SW_SHOWNORMAL);
            }
            else if (id == IDC_WF_AI)
            {
                ShellExecuteW(hwnd, L"open", L"arnav_ai.exe", NULL, NULL, SW_SHOWNORMAL);
                ShellExecuteW(hwnd, L"open", L"arnavclip.exe", NULL, NULL, SW_SHOWNORMAL);
            }
            else if (id == IDC_WF_QUICK)
            {
                ShellExecuteW(hwnd, L"open", L"arnavquick.exe", NULL, NULL, SW_SHOWNORMAL);
            }
            else if (id == IDC_CYCLE_THEME)
            {
                HKEY hKey = NULL;
                DWORD nextTheme = (g_WidgetTheme + 1) % 4;
                if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", 0, NULL,
                                    REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
                {
                    RegSetValueExW(hKey, L"ThemeMode", 0, REG_DWORD, (const BYTE*)&nextTheme, sizeof(nextTheme));
                    RegCloseKey(hKey);
                }
                LoadWidgetPreferences(hwnd);
            }
            else if (id == IDC_NEXT_WALL)
            {
                WCHAR rawPath[MAX_PATH], wpPath[MAX_PATH];
                g_WallpaperIndex = (g_WallpaperIndex % 12) + 1;
                _snwprintf(rawPath, _countof(rawPath) - 1,
                           L"%%SystemRoot%%\\Web\\Wallpaper\\ArnavOS_Wallpaper_%02d.bmp", g_WallpaperIndex);
                rawPath[_countof(rawPath) - 1] = L'\0';
                ExpandEnvironmentStringsW(rawPath, wpPath, _countof(wpPath));
                SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, wpPath, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
            }
            break;
        }
        case WM_DESTROY:
            KillTimer(hwnd, IDT_REFRESH);
            if (g_hBgBrush) DeleteObject(g_hBgBrush);
            if (g_hFont) DeleteObject(g_hFont);
            if (g_hTitleFont) DeleteObject(g_hTitleFont);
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

    int x = (GetSystemMetrics(SM_CXSCREEN) - 492) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - 296) / 2;
    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, L"ArnavWidgetsClass",
                                L"ArnavOS Essentials & AI Productivity",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                x, y, 492, 296, NULL, NULL, hInstance, NULL);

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
