/*
 * PROJECT:     ArnavTheme Studio
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     1-Click Visual Style, Dock Preset & Spotlight Wallpaper Gallery
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_BTN_FROSTED   101
#define IDC_BTN_DARK      102
#define IDC_BTN_OCEAN     103
#define IDC_BTN_CLASSIC   104
#define IDC_WALL_LIST     105
#define IDC_BTN_APPLY_WP  106
#define IDC_BTN_DOCK_44   107
#define IDC_BTN_DOCK_52   108
#define IDC_BTN_DOCK_64   109
#define IDC_BTN_FONT_NORM 110
#define IDC_BTN_FONT_LG   111
#define IDC_BTN_FONT_XL   112
#define IDC_BTN_AUTOWP    113
#define IDC_SKIN_CYBER    114
#define IDC_SKIN_NORDIC   115
#define IDC_SKIN_EMERALD  116
#define IDC_SKIN_SOLAR    117

static HWND g_hList = NULL;
static HFONT g_hFont = NULL;

static void ApplyDockPreset(DWORD mode, DWORD pos, DWORD rad, DWORD mar, DWORD bg, DWORD fg)
{
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, NULL,
                        REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        RegSetValueExW(hKey, L"FloatingDockMode", 0, REG_DWORD, (const BYTE*)&mode, sizeof(mode));
        RegSetValueExW(hKey, L"DockPosition", 0, REG_DWORD, (const BYTE*)&pos, sizeof(pos));
        RegSetValueExW(hKey, L"DockRadius", 0, REG_DWORD, (const BYTE*)&rad, sizeof(rad));
        RegSetValueExW(hKey, L"DockMargin", 0, REG_DWORD, (const BYTE*)&mar, sizeof(mar));
        RegSetValueExW(hKey, L"DockBgColor", 0, REG_DWORD, (const BYTE*)&bg, sizeof(bg));
        RegSetValueExW(hKey, L"DockTextColor", 0, REG_DWORD, (const BYTE*)&fg, sizeof(fg));
        RegCloseKey(hKey);
    }
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ArnavOSShell", SMTO_ABORTIFHUNG, 1000, NULL);
}

static void SetThemeRegistry(LPCWSTR msstylesPath)
{
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\Microsoft\\Windows\\CurrentVersion\\ThemeManager", 0, NULL,
                        REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        WCHAR expanded[MAX_PATH];
        ExpandEnvironmentStringsW(msstylesPath, expanded, _countof(expanded));
        RegSetValueExW(hKey, L"DllName", 0, REG_SZ, (const BYTE*)expanded, (DWORD)(wcslen(expanded) + 1) * sizeof(WCHAR));
        RegSetValueExW(hKey, L"ThemeActive", 0, REG_SZ, (const BYTE*)L"1", 4);
        RegCloseKey(hKey);
    }
    SendMessageTimeoutW(HWND_BROADCAST, WM_THEMECHANGED, 0, 0, SMTO_ABORTIFHUNG, 1000, NULL);
}

static void SetDockHeightValue(DWORD dockHeight)
{
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, NULL,
                        REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        RegSetValueExW(hKey, L"DockHeight", 0, REG_DWORD, (const BYTE*)&dockHeight, sizeof(dockHeight));
        RegCloseKey(hKey);
    }
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ArnavOSShell", SMTO_ABORTIFHUNG, 1000, NULL);
}

static void SetUiFontSize(LONG fontHeight)
{
    LOGFONTW lf;
    HKEY hKey = NULL;
    ZeroMemory(&lf, sizeof(lf));
    if (SystemParametersInfoW(SPI_GETICONTITLELOGFONT, sizeof(lf), &lf, 0))
    {
        lf.lfHeight = fontHeight;
        SystemParametersInfoW(SPI_SETICONTITLELOGFONT, sizeof(lf), &lf, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
    }
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, NULL,
                        REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        DWORD scale = (DWORD)(-fontHeight);
        RegSetValueExW(hKey, L"UiFontSize", 0, REG_DWORD, (const BYTE*)&scale, sizeof(scale));
        RegCloseKey(hKey);
    }
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ArnavOSShell", SMTO_ABORTIFHUNG, 1000, NULL);
}

static void ApplyTimeOfDayWallpaper(void)
{
    SYSTEMTIME st;
    int wpIdx = 1;
    WCHAR raw[MAX_PATH], wp[MAX_PATH];
    GetLocalTime(&st);
    if (st.wHour >= 6 && st.wHour < 12)
        wpIdx = 3;
    else if (st.wHour >= 12 && st.wHour < 17)
        wpIdx = 1;
    else if (st.wHour >= 17 && st.wHour < 20)
        wpIdx = 7;
    else
        wpIdx = 9;
    _snwprintf(raw, _countof(raw) - 1, L"%%SystemRoot%%\\Web\\Wallpaper\\ArnavOS_Wallpaper_%02d.bmp", wpIdx);
    raw[_countof(raw) - 1] = L'\0';
    ExpandEnvironmentStringsW(raw, wp, _countof(wp));
    SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, wp, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
}

static void ApplyFullOsSkin(DWORD bg, DWORD fg, DWORD brd, DWORD brdW, DWORD opa, DWORD rad, DWORD gap,
                            DWORD widgetTheme, int wpIdx, LPCWSTR msstylesPath)
{
    HKEY hKey = NULL;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, NULL,
                        REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        DWORD mode = 1, pos = 0, mar = 12;
        RegSetValueExW(hKey, L"FloatingDockMode", 0, REG_DWORD, (const BYTE*)&mode, sizeof(mode));
        RegSetValueExW(hKey, L"DockPosition", 0, REG_DWORD, (const BYTE*)&pos, sizeof(pos));
        RegSetValueExW(hKey, L"DockMargin", 0, REG_DWORD, (const BYTE*)&mar, sizeof(mar));
        RegSetValueExW(hKey, L"DockBgColor", 0, REG_DWORD, (const BYTE*)&bg, sizeof(bg));
        RegSetValueExW(hKey, L"DockTextColor", 0, REG_DWORD, (const BYTE*)&fg, sizeof(fg));
        RegSetValueExW(hKey, L"DockBorderColor", 0, REG_DWORD, (const BYTE*)&brd, sizeof(brd));
        RegSetValueExW(hKey, L"DockBorderWidth", 0, REG_DWORD, (const BYTE*)&brdW, sizeof(brdW));
        RegSetValueExW(hKey, L"DockOpacity", 0, REG_DWORD, (const BYTE*)&opa, sizeof(opa));
        RegSetValueExW(hKey, L"DockRadius", 0, REG_DWORD, (const BYTE*)&rad, sizeof(rad));
        RegSetValueExW(hKey, L"DockPillGap", 0, REG_DWORD, (const BYTE*)&gap, sizeof(gap));
        RegCloseKey(hKey);
    }
    if (RegCreateKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", 0, NULL,
                        REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        RegSetValueExW(hKey, L"ThemeMode", 0, REG_DWORD, (const BYTE*)&widgetTheme, sizeof(widgetTheme));
        RegSetValueExW(hKey, L"Opacity", 0, REG_DWORD, (const BYTE*)&opa, sizeof(opa));
        RegCloseKey(hKey);
    }
    {
        WCHAR raw[MAX_PATH], wp[MAX_PATH];
        _snwprintf(raw, _countof(raw) - 1, L"%%SystemRoot%%\\Web\\Wallpaper\\ArnavOS_Wallpaper_%02d.bmp", wpIdx);
        raw[_countof(raw) - 1] = L'\0';
        ExpandEnvironmentStringsW(raw, wp, _countof(wp));
        SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, wp, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
    }
    SetThemeRegistry(msstylesPath);
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ArnavOSShell", SMTO_ABORTIFHUNG, 1000, NULL);
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)L"ArnavOSWidgets", SMTO_ABORTIFHUNG, 1000, NULL);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            {
                HWND b1 = CreateWindowW(L"BUTTON", L"Frosted Light Preset", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        14, 14, 186, 32, hwnd, (HMENU)IDC_BTN_FROSTED, NULL, NULL);
                HWND b2 = CreateWindowW(L"BUTTON", L"Dark Horizon Preset", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        210, 14, 186, 32, hwnd, (HMENU)IDC_BTN_DARK, NULL, NULL);
                HWND b3 = CreateWindowW(L"BUTTON", L"Ocean Cyan Pill", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        14, 54, 186, 32, hwnd, (HMENU)IDC_BTN_OCEAN, NULL, NULL);
                HWND b4 = CreateWindowW(L"BUTTON", L"Classic Full-Edge Bar", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        210, 54, 186, 32, hwnd, (HMENU)IDC_BTN_CLASSIC, NULL, NULL);

                g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                          WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                          14, 96, 382, 180, hwnd, (HMENU)IDC_WALL_LIST, NULL, NULL);
                for (int i = 1; i <= 12; ++i)
                {
                    WCHAR name[64];
                    _snwprintf(name, _countof(name) - 1, L"ArnavOS_Wallpaper_%02d.bmp", i);
                    name[_countof(name) - 1] = L'\0';
                    SendMessageW(g_hList, LB_ADDSTRING, 0, (LPARAM)name);
                }
                SendMessageW(g_hList, LB_SETCURSEL, 0, 0);

                HWND b5 = CreateWindowW(L"BUTTON", L"Apply Selected Wallpaper", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                        14, 284, 190, 30, hwnd, (HMENU)IDC_BTN_APPLY_WP, NULL, NULL);
                HWND bAutoWp = CreateWindowW(L"BUTTON", L"Auto Time-of-Day Wallpaper", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                             210, 284, 186, 30, hwnd, (HMENU)IDC_BTN_AUTOWP, NULL, NULL);

                HWND bH44 = CreateWindowW(L"BUTTON", L"Dock Height: 44px", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          14, 322, 122, 28, hwnd, (HMENU)IDC_BTN_DOCK_44, NULL, NULL);
                HWND bH52 = CreateWindowW(L"BUTTON", L"Dock Height: 52px", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          144, 322, 122, 28, hwnd, (HMENU)IDC_BTN_DOCK_52, NULL, NULL);
                HWND bH64 = CreateWindowW(L"BUTTON", L"Dock Height: 64px", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          274, 322, 122, 28, hwnd, (HMENU)IDC_BTN_DOCK_64, NULL, NULL);

                HWND bFN = CreateWindowW(L"BUTTON", L"Font: Normal", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         14, 358, 122, 28, hwnd, (HMENU)IDC_BTN_FONT_NORM, NULL, NULL);
                HWND bFL = CreateWindowW(L"BUTTON", L"Font: Large", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         144, 358, 122, 28, hwnd, (HMENU)IDC_BTN_FONT_LG, NULL, NULL);
                HWND bFX = CreateWindowW(L"BUTTON", L"Font: Extra Large", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         274, 358, 122, 28, hwnd, (HMENU)IDC_BTN_FONT_XL, NULL, NULL);

                HWND bS1 = CreateWindowW(L"BUTTON", L"Skin: Cyber Neon", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         14, 394, 186, 28, hwnd, (HMENU)IDC_SKIN_CYBER, NULL, NULL);
                HWND bS2 = CreateWindowW(L"BUTTON", L"Skin: Nordic Frost", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         210, 394, 186, 28, hwnd, (HMENU)IDC_SKIN_NORDIC, NULL, NULL);
                HWND bS3 = CreateWindowW(L"BUTTON", L"Skin: Emerald Glass", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         14, 428, 186, 28, hwnd, (HMENU)IDC_SKIN_EMERALD, NULL, NULL);
                HWND bS4 = CreateWindowW(L"BUTTON", L"Skin: Solar Sunset", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                         210, 428, 186, 28, hwnd, (HMENU)IDC_SKIN_SOLAR, NULL, NULL);

                HWND ctrls[] = { b1, b2, b3, b4, g_hList, b5, bAutoWp, bH44, bH52, bH64, bFN, bFL, bFX, bS1, bS2, bS3, bS4 };
                for (int i = 0; i < 17; ++i)
                    SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            break;
        case WM_COMMAND:
            if (LOWORD(wParam) == IDC_BTN_FROSTED)
            {
                ApplyDockPreset(1, 0, 16, 12, RGB(241, 245, 249), RGB(15, 23, 42));
                SetThemeRegistry(L"%SystemRoot%\\Resources\\Themes\\ArnavOS_Frosted_Light\\arnavos_frosted_light.msstyles");
            }
            else if (LOWORD(wParam) == IDC_BTN_DARK)
            {
                ApplyDockPreset(1, 0, 16, 12, RGB(15, 23, 42), RGB(241, 245, 249));
                SetThemeRegistry(L"%SystemRoot%\\Resources\\Themes\\ArnavOS_Dark_Horizon\\arnavos_dark_horizon.msstyles");
            }
            else if (LOWORD(wParam) == IDC_BTN_OCEAN)
            {
                ApplyDockPreset(2, 0, 22, 12, RGB(8, 47, 73), RGB(224, 242, 254));
            }
            else if (LOWORD(wParam) == IDC_BTN_CLASSIC)
            {
                ApplyDockPreset(0, 0, 0, 0, RGB(241, 245, 249), RGB(15, 23, 42));
            }
            else if (LOWORD(wParam) == IDC_BTN_APPLY_WP || (LOWORD(wParam) == IDC_WALL_LIST && HIWORD(wParam) == LBN_DBLCLK))
            {
                LRESULT idx = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
                if (idx != LB_ERR)
                {
                    WCHAR fname[64], raw[MAX_PATH], wp[MAX_PATH];
                    SendMessageW(g_hList, LB_GETTEXT, idx, (LPARAM)fname);
                    _snwprintf(raw, _countof(raw) - 1, L"%%SystemRoot%%\\Web\\Wallpaper\\%s", fname);
                    raw[_countof(raw) - 1] = L'\0';
                    ExpandEnvironmentStringsW(raw, wp, _countof(wp));
                    SystemParametersInfoW(SPI_SETDESKWALLPAPER, 0, wp, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
                }
            }
            else if (LOWORD(wParam) == IDC_BTN_AUTOWP)
            {
                ApplyTimeOfDayWallpaper();
            }
            else if (LOWORD(wParam) == IDC_BTN_DOCK_44)
            {
                SetDockHeightValue(44);
            }
            else if (LOWORD(wParam) == IDC_BTN_DOCK_52)
            {
                SetDockHeightValue(52);
            }
            else if (LOWORD(wParam) == IDC_BTN_DOCK_64)
            {
                SetDockHeightValue(64);
            }
            else if (LOWORD(wParam) == IDC_BTN_FONT_NORM)
            {
                SetUiFontSize(-11);
            }
            else if (LOWORD(wParam) == IDC_BTN_FONT_LG)
            {
                SetUiFontSize(-14);
            }
            else if (LOWORD(wParam) == IDC_BTN_FONT_XL)
            {
                SetUiFontSize(-17);
            }
            else if (LOWORD(wParam) == IDC_SKIN_CYBER)
            {
                ApplyFullOsSkin(RGB(12, 18, 34), RGB(224, 242, 254), RGB(56, 189, 248), 2, 226, 22, 14,
                                2, 5, L"%SystemRoot%\\Resources\\Themes\\ArnavOS_Dark_Horizon\\arnavos_dark_horizon.msstyles");
            }
            else if (LOWORD(wParam) == IDC_SKIN_NORDIC)
            {
                ApplyFullOsSkin(RGB(241, 245, 249), RGB(15, 23, 42), RGB(148, 163, 184), 1, 236, 18, 12,
                                0, 2, L"%SystemRoot%\\Resources\\Themes\\ArnavOS_Frosted_Light\\arnavos_frosted_light.msstyles");
            }
            else if (LOWORD(wParam) == IDC_SKIN_EMERALD)
            {
                ApplyFullOsSkin(RGB(6, 44, 38), RGB(209, 250, 229), RGB(52, 211, 153), 2, 224, 24, 16,
                                1, 8, L"%SystemRoot%\\Resources\\Themes\\ArnavOS_Dark_Horizon\\arnavos_dark_horizon.msstyles");
            }
            else if (LOWORD(wParam) == IDC_SKIN_SOLAR)
            {
                ApplyFullOsSkin(RGB(254, 243, 199), RGB(120, 53, 15), RGB(245, 158, 11), 2, 242, 20, 12,
                                3, 11, L"%SystemRoot%\\Resources\\Themes\\ArnavOS_Frosted_Light\\arnavos_frosted_light.msstyles");
            }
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
    wc.lpszClassName = L"ArnavThemeClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(0, L"ArnavThemeClass", L"ArnavTheme Studio - Personalization",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                150, 100, 426, 498, NULL, NULL, hInstance, NULL);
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
