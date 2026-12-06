/*
 * PROJECT:     ArnavOS Settings
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Windows 12-style Deep OS, Taskbar, Widget & AI Customization Center
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>

#define IDC_NAV_BASE        101
#define IDC_NAV_COUNT       8

#define IDC_ACTION_1        201
#define IDC_ACTION_2        202
#define IDC_ACTION_3        203
#define IDC_ACTION_4        204
#define IDC_ACTION_5        205
#define IDC_ACTION_6        206
#define IDC_ACTION_7        207
#define IDC_ACTION_8        208

#define IDC_CUSTOM_EDIT     250
#define IDC_CUSTOM_APPLY    251

static int g_CurrentTab = 0;
static HWND g_hTitle = NULL;
static HWND g_hBody = NULL;
static HWND g_hCustomEdit = NULL;
static HWND g_hCustomApply = NULL;
static HWND g_hBtn[8] = { NULL, NULL, NULL, NULL, NULL, NULL, NULL, NULL };
static HFONT g_hFontTitle = NULL;
static HFONT g_hFontBody = NULL;
static HBRUSH g_hSideBrush = NULL;

static DWORD ReadRegDword(HKEY root, LPCWSTR subkey, LPCWSTR name, DWORD defVal)
{
    HKEY hKey = NULL;
    DWORD val = defVal, cb = sizeof(val);
    if (RegOpenKeyExW(root, subkey, 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        RegQueryValueExW(hKey, name, NULL, NULL, (LPBYTE)&val, &cb);
        RegCloseKey(hKey);
    }
    return val;
}

static void WriteRegDword(HKEY root, LPCWSTR subkey, LPCWSTR name, DWORD val, LPCWSTR notifyTag)
{
    HKEY hKey = NULL;
    if (RegCreateKeyExW(root, subkey, 0, NULL, REG_OPTION_NON_VOLATILE,
                        KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        RegSetValueExW(hKey, name, 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        RegCloseKey(hKey);
    }
    if (notifyTag)
        SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)notifyTag, SMTO_ABORTIFHUNG, 1000, NULL);
}

static void WriteRegSz(HKEY root, LPCWSTR subkey, LPCWSTR name, LPCWSTR val, LPCWSTR notifyTag)
{
    HKEY hKey = NULL;
    if (RegCreateKeyExW(root, subkey, 0, NULL, REG_OPTION_NON_VOLATILE,
                        KEY_WRITE, NULL, &hKey, NULL) == ERROR_SUCCESS)
    {
        RegSetValueExW(hKey, name, 0, REG_SZ, (const BYTE*)val, (DWORD)(wcslen(val) + 1) * sizeof(WCHAR));
        RegCloseKey(hKey);
    }
    if (notifyTag)
        SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0, (LPARAM)notifyTag, SMTO_ABORTIFHUNG, 1000, NULL);
}

static DWORD ReadShellDword(LPCWSTR name, DWORD defVal)
{
    return ReadRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", name, defVal);
}

static void WriteShellDword(LPCWSTR name, DWORD val)
{
    WriteRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", name, val, L"ArnavOSShell");
}

static void SetActionButton(int idx, LPCWSTR text)
{
    if (text && text[0])
    {
        SetWindowTextW(g_hBtn[idx], text);
        ShowWindow(g_hBtn[idx], SW_SHOW);
    }
    else
    {
        ShowWindow(g_hBtn[idx], SW_HIDE);
    }
}

static void ExportThemeProfile(HWND hwnd)
{
    WCHAR outPath[MAX_PATH];
    ExpandEnvironmentStringsW(L"%USERPROFILE%\\Desktop\\ArnavOS_Custom_Profile.reg", outPath, _countof(outPath));
    FILE* f = _wfopen(outPath, L"wb");
    if (!f)
    {
        MessageBoxW(hwnd, L"Could not write profile to Desktop.", L"ArnavOS Settings", MB_OK | MB_ICONERROR);
        return;
    }
    DWORD mode = ReadShellDword(L"FloatingDockMode", 1);
    DWORD rad = ReadShellDword(L"DockRadius", 16);
    DWORD gap = ReadShellDword(L"DockPillGap", 12);
    DWORD opa = ReadShellDword(L"DockOpacity", 244);
    DWORD bg = ReadShellDword(L"DockBgColor", RGB(241, 245, 249));
    DWORD fg = ReadShellDword(L"DockTextColor", RGB(15, 23, 42));
    DWORD brd = ReadShellDword(L"DockBorderColor", RGB(148, 163, 184));
    DWORD wTheme = ReadRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"ThemeMode", 0);
    fprintf(f,
            "Windows Registry Editor Version 5.00\r\n\r\n"
            "[HKEY_CURRENT_USER\\Software\\ArnavOS\\Shell]\r\n"
            "\"FloatingDockMode\"=dword:%08lx\r\n"
            "\"DockRadius\"=dword:%08lx\r\n"
            "\"DockPillGap\"=dword:%08lx\r\n"
            "\"DockOpacity\"=dword:%08lx\r\n"
            "\"DockBgColor\"=dword:%08lx\r\n"
            "\"DockTextColor\"=dword:%08lx\r\n"
            "\"DockBorderColor\"=dword:%08lx\r\n\r\n"
            "[HKEY_CURRENT_USER\\Software\\ArnavOS\\Widgets]\r\n"
            "\"ThemeMode\"=dword:%08lx\r\n",
            mode, rad, gap, opa, bg, fg, brd, wTheme);
    fclose(f);
    MessageBoxW(hwnd, outPath, L"Exported ArnavOS Theme Profile", MB_OK | MB_ICONINFORMATION);
}

static void ResetAllCustomizations(void)
{
    WriteShellDword(L"FloatingDockMode", 1);
    WriteShellDword(L"DockWidth", 720);
    WriteShellDword(L"DockHeight", 52);
    WriteShellDword(L"DockRadius", 16);
    WriteShellDword(L"DockMargin", 12);
    WriteShellDword(L"DockPosition", 0);
    WriteShellDword(L"DockPillGap", 12);
    WriteShellDword(L"DockBorderWidth", 1);
    WriteShellDword(L"DockBorderColor", RGB(148, 163, 184));
    WriteShellDword(L"DockOpacity", 244);
    WriteShellDword(L"DockBgColor", RGB(241, 245, 249));
    WriteShellDword(L"DockTextColor", RGB(15, 23, 42));
    WriteShellDword(L"DockShowClock", 1);
    WriteShellDword(L"DockShowSearch", 1);
    WriteShellDword(L"DockClock24h", 0);
    WriteShellDword(L"DockClockSeconds", 0);
    WriteRegSz(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", L"DockSearchText", L"Search or ask ArnavAI...", L"ArnavOSShell");
    WriteRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"ThemeMode", 0, NULL);
    WriteRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"Opacity", 244, L"ArnavOSWidgets");
}

static void UpdateTabContent(HWND hwnd)
{
    WCHAR buf[1024];
    MEMORYSTATUSEX ms;
    SYSTEM_INFO si;

    ZeroMemory(&ms, sizeof(ms));
    ms.dwLength = sizeof(ms);
    GlobalMemoryStatusEx(&ms);
    GetSystemInfo(&si);

    ShowWindow(g_hCustomEdit, SW_HIDE);
    ShowWindow(g_hCustomApply, SW_HIDE);

    if (g_CurrentTab == 0)
    {
        ULONGLONG ramMB = ms.ullTotalPhys / (1024ULL * 1024ULL);
        SetWindowTextW(g_hTitle, L"System & About ArnavOS");
        _snwprintf(buf, _countof(buf) - 1,
                   L"OS Name: ArnavOS 1.0.0-release\r\n"
                   L"Publisher: Arnav Khari (Copyright 2026)\r\n"
                   L"CPU Logical Cores: %lu | RAM: %llu MB (%lu%% used)\r\n"
                   L"Win32 Compatibility: NT 0x600 (.exe / .msi supported)",
                   si.dwNumberOfProcessors, ramMB, ms.dwMemoryLoad);
        buf[_countof(buf) - 1] = L'\0';
        SetWindowTextW(g_hBody, buf);
        SetActionButton(0, L"System Properties");
        SetActionButton(1, L"About ArnavOS (winver)");
        SetActionButton(2, L"ArnavMonitor (Health)");
        SetActionButton(3, L"ArnavDoctor (Troubleshooter)");
        SetActionButton(4, L"Device Manager");
        SetActionButton(5, L"Task Manager");
        SetActionButton(6, NULL);
        SetActionButton(7, NULL);
    }
    else if (g_CurrentTab == 1)
    {
        DWORD mode = ReadShellDword(L"FloatingDockMode", 1);
        DWORD pos = ReadShellDword(L"DockPosition", 0);
        DWORD rad = ReadShellDword(L"DockRadius", 16);
        DWORD ht = ReadShellDword(L"DockHeight", 52);
        DWORD mar = ReadShellDword(L"DockMargin", 12);
        DWORD clk = ReadShellDword(L"DockShowClock", 1);
        DWORD sch = ReadShellDword(L"DockShowSearch", 1);
        LPCWSTR modeStr = (mode == 1) ? L"3-Pill Floating" : ((mode == 2) ? L"Compact Pill" : L"Edge");
        SetWindowTextW(g_hTitle, L"Taskbar Layout & Pills");
        _snwprintf(buf, _countof(buf) - 1,
                   L"Mode: %s | Edge: %s | Height: %lupx | Radius: %lupx | Margin: %lupx\r\n"
                   L"Left Clock Pill: %s | Center Search Pill: %s\r\n"
                   L"Every click updates the live ArnavOS Floating Taskbar:",
                   modeStr, pos ? L"Top" : L"Bottom", ht, rad, mar,
                   clk ? L"Shown" : L"Hidden", sch ? L"Shown" : L"Hidden");
        buf[_countof(buf) - 1] = L'\0';
        SetWindowTextW(g_hBody, buf);
        SetActionButton(0, L"Mode: Floating / Compact / Edge");
        SetActionButton(1, L"Position: Bottom / Top");
        SetActionButton(2, L"Corners: 0px / 16px / 26px");
        SetActionButton(3, L"Height: 44px / 52px / 64px");
        SetActionButton(4, L"Margin: 0px / 12px / 24px");
        SetActionButton(5, L"Toggle Left Clock Pill");
        SetActionButton(6, L"Toggle Center Search Pill");
        SetActionButton(7, L"Cycle Pill Color Tint");
    }
    else if (g_CurrentTab == 2)
    {
        DWORD gap = ReadShellDword(L"DockPillGap", 12);
        DWORD opa = ReadShellDword(L"DockOpacity", 244);
        DWORD bw = ReadShellDword(L"DockBorderWidth", 1);
        DWORD c24 = ReadShellDword(L"DockClock24h", 0);
        DWORD sec = ReadShellDword(L"DockClockSeconds", 0);
        DWORD w11 = ReadShellDword(L"DockWin11Center", 1);
        DWORD pins = ReadShellDword(L"DockShowPins", 1);
        WCHAR srchTxt[64] = L"Search or ask ArnavAI...";
        HKEY hk = NULL;
        if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", 0, KEY_READ, &hk) == ERROR_SUCCESS)
        {
            DWORD cb = sizeof(srchTxt);
            RegQueryValueExW(hk, L"DockSearchText", NULL, NULL, (LPBYTE)srchTxt, &cb);
            srchTxt[63] = L'\0';
            RegCloseKey(hk);
        }
        SetWindowTextW(g_hTitle, L"Taskbar Glass, Borders & Win11 Align");
        _snwprintf(buf, _countof(buf) - 1,
                   L"Pill Gap: %lupx | Opacity: %lu/255 | Border: %lupx | Clock: %s%s\r\n"
                   L"Win11 Align: %s | Taskbar Pinned Apps: %s\r\n"
                   L"Customize search bar text below and click Apply:",
                   gap, opa, bw, c24 ? L"24h" : L"12h", sec ? L"+s" : L"",
                   w11 ? L"Centered" : L"Left", pins ? L"Shown" : L"Hidden");
        buf[_countof(buf) - 1] = L'\0';
        SetWindowTextW(g_hBody, buf);
        SetWindowTextW(g_hCustomEdit, srchTxt);
        SetWindowTextW(g_hCustomApply, L"Apply Text");
        ShowWindow(g_hCustomEdit, SW_SHOW);
        ShowWindow(g_hCustomApply, SW_SHOW);

        SetActionButton(0, L"Pill Gap: 6px / 12px / 24px");
        SetActionButton(1, L"Glass Opacity: 100% / 90% / 75%");
        SetActionButton(2, L"Border Width: 0px / 1px / 2px");
        SetActionButton(3, L"Cycle Border Glow Color");
        SetActionButton(4, L"Clock Format: 12h / 24h");
        SetActionButton(5, L"Toggle Clock Seconds");
        SetActionButton(6, L"Win11 Align: Center / Left");
        SetActionButton(7, L"Toggle Taskbar Pinned Apps");
    }
    else if (g_CurrentTab == 3)
    {
        DWORD wt = ReadRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"ThemeMode", 0);
        DWORD wo = ReadRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"Opacity", 244);
        LPCWSTR wStr = (wt == 1) ? L"Dark Obsidian" : ((wt == 2) ? L"Cyber Cyan" : ((wt == 3) ? L"Sunset Warm" : L"Frosted Light"));
        SetWindowTextW(g_hTitle, L"Desktop, Widgets & Wallpapers");
        _snwprintf(buf, _countof(buf) - 1,
                   L"Widget Card Theme: %s | Opacity: %lu/255\r\n"
                   L"12 Spotlight wallpapers ready in Web\\Wallpaper.\r\n"
                   L"Edit Widget Owner greeting below and click Apply:",
                   wStr, wo);
        buf[_countof(buf) - 1] = L'\0';
        SetWindowTextW(g_hBody, buf);
        SetWindowTextW(g_hCustomEdit, L"Arnav");
        SetWindowTextW(g_hCustomApply, L"Set Owner");
        ShowWindow(g_hCustomEdit, SW_SHOW);
        ShowWindow(g_hCustomApply, SW_SHOW);

        SetActionButton(0, L"Cycle Widget Style");
        SetActionButton(1, L"Widget Glass: 100% / 88% / 75%");
        SetActionButton(2, L"Next Spotlight Wallpaper");
        SetActionButton(3, L"Window Titlebar: Compact / Tall");
        SetActionButton(4, L"Launch ArnavWidgets");
        SetActionButton(5, L"Launch ArnavDropzone");
        SetActionButton(6, L"Open ArnavTheme Studio");
        SetActionButton(7, L"Classic Display (desk.cpl)");
    }
    else if (g_CurrentTab == 4)
    {
        SetWindowTextW(g_hTitle, L"Visual Effects, Input & Lock Screen");
        SetWindowTextW(g_hBody,
                       L"Fine-tune ClearType text rendering, drop shadows, animations, cursor speed,\r\n"
                       L"and customize the ArnavOS LogonUI Lock Screen banner below:");
        SetWindowTextW(g_hCustomEdit, L"ArnavOS 1.0.0-release");
        SetWindowTextW(g_hCustomApply, L"Set Banner");
        ShowWindow(g_hCustomEdit, SW_SHOW);
        ShowWindow(g_hCustomApply, SW_SHOW);

        SetActionButton(0, L"Enable ClearType Smoothing");
        SetActionButton(1, L"Toggle Menu Drop Shadows");
        SetActionButton(2, L"Mouse Speed: Standard / Fast");
        SetActionButton(3, L"Lock Screen Clock: 12h / 24h");
        SetActionButton(4, L"Cycle Lock Screen Accent Color");
        SetActionButton(5, L"Mouse & Pointers (main.cpl)");
        SetActionButton(6, L"Keyboard Settings");
        SetActionButton(7, L"Sound & Audio (mmsys.cpl)");
    }
    else if (g_CurrentTab == 5)
    {
        SetWindowTextW(g_hTitle, L"Network & Wi-Fi");
        SetWindowTextW(g_hBody,
                       L"WLAN AutoConfig (WlanSvc): Enabled at boot\r\n"
                       L"Manage Wi-Fi adapters, Ethernet, IP/DNS, and proxy settings.");
        SetActionButton(0, L"Open Network Connections");
        SetActionButton(1, L"Internet Options");
        SetActionButton(2, L"Network Diagnostics (ipconfig)");
        SetActionButton(3, L"Launch ArnavDoctor Diagnostics");
        SetActionButton(4, NULL);
        SetActionButton(5, NULL);
        SetActionButton(6, NULL);
        SetActionButton(7, NULL);
    }
    else if (g_CurrentTab == 6)
    {
        ULONGLONG ramGB = ms.ullTotalPhys / (1024ULL * 1024ULL * 1024ULL);
        LPCWSTR model = (ramGB >= 16) ? L"llama3.1:8b" : ((ramGB >= 7) ? L"llama3.2:3b" : L"qwen2.5:1.5b");
        SetWindowTextW(g_hTitle, L"ArnavAI & Ollama Engine");
        _snwprintf(buf, _countof(buf) - 1,
                   L"Service: aisvc (\\\\.\\pipe\\ArnavAI)\r\n"
                   L"Ollama Endpoint: http://localhost:11434/api/generate\r\n"
                   L"Hardware-Selected Model (%llu GB RAM): %s\r\n"
                   L"Hotkeys: Win+Space / Win+A | Launcher: Ctrl+Shift+Space",
                   ramGB, model);
        buf[_countof(buf) - 1] = L'\0';
        SetWindowTextW(g_hBody, buf);
        SetActionButton(0, L"Open ArnavAI Copilot");
        SetActionButton(1, L"Auto-Install Ollama");
        SetActionButton(2, L"Open AI Terminal (cmd)");
        SetActionButton(3, L"Open ArnavSearch (AI Find)");
        SetActionButton(4, L"Open ArnavNotes (AI)");
        SetActionButton(5, L"Open ArnavStudio (Code AI)");
        SetActionButton(6, NULL);
        SetActionButton(7, NULL);
    }
    else
    {
        SetWindowTextW(g_hTitle, L"Customization Profiles & ArnavOS Apps");
        SetWindowTextW(g_hBody,
                       L"Back up your taskbar/widget customization profile to Desktop, reset defaults,\r\n"
                       L"or jump directly to ArnavOS built-in apps:");
        SetActionButton(0, L"Export Profile (.reg to Desktop)");
        SetActionButton(1, L"Reset Customizations to Default");
        SetActionButton(2, L"Open ArnavStore");
        SetActionButton(3, L"Open ArnavFiles");
        SetActionButton(4, L"Open ArnavCalc (AI Math)");
        SetActionButton(5, L"Open ArnavLauncher");
        SetActionButton(6, L"Open ArnavClip (AI Clip)");
        SetActionButton(7, L"Open ArnavQuick Control");
    }
    InvalidateRect(hwnd, NULL, TRUE);
}

static void HandleCustomApply(HWND hwnd)
{
    WCHAR txt[128];
    GetWindowTextW(g_hCustomEdit, txt, _countof(txt));
    if (!txt[0]) return;

    if (g_CurrentTab == 2)
        WriteRegSz(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Shell", L"DockSearchText", txt, L"ArnavOSShell");
    else if (g_CurrentTab == 3)
        WriteRegSz(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"OwnerName", txt, L"ArnavOSWidgets");
    else if (g_CurrentTab == 4)
        WriteRegSz(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ArnavOS\\LockScreen", L"BannerText", txt, NULL);

    UpdateTabContent(hwnd);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            g_hFontTitle = CreateFontW(21, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            g_hFontBody = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Tahoma");
            g_hSideBrush = CreateSolidBrush(RGB(238, 242, 247));

            LPCWSTR navNames[IDC_NAV_COUNT] = {
                L"System & About",
                L"Taskbar & Pills",
                L"Glass, Borders & Clock",
                L"Desktop & Widgets",
                L"Visual & Lock Screen",
                L"Network & Wi-Fi",
                L"ArnavAI & Ollama",
                L"Profiles & Apps"
            };
            for (int i = 0; i < IDC_NAV_COUNT; ++i)
            {
                HWND nb = CreateWindowW(L"BUTTON", navNames[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        14, 16 + i * 44, 174, 36, hwnd, (HMENU)(INT_PTR)(IDC_NAV_BASE + i), NULL, NULL);
                SendMessageW(nb, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
            }

            g_hTitle = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                     208, 16, 486, 28, hwnd, NULL, NULL, NULL);
            g_hBody = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                    208, 52, 486, 86, hwnd, NULL, NULL, NULL);

            g_hCustomEdit = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                            WS_CHILD | ES_AUTOHSCROLL,
                                            208, 146, 356, 28, hwnd, (HMENU)IDC_CUSTOM_EDIT, NULL, NULL);
            g_hCustomApply = CreateWindowW(L"BUTTON", L"Apply",
                                           WS_CHILD | BS_PUSHBUTTON,
                                           572, 146, 122, 28, hwnd, (HMENU)IDC_CUSTOM_APPLY, NULL, NULL);

            for (int i = 0; i < 8; ++i)
            {
                int col = i % 2;
                int row = i / 2;
                g_hBtn[i] = CreateWindowW(L"BUTTON", L"", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          208 + col * 248, 186 + row * 44, 236, 36,
                                          hwnd, (HMENU)(INT_PTR)(IDC_ACTION_1 + i), NULL, NULL);
                SendMessageW(g_hBtn[i], WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
            }

            SendMessageW(g_hTitle, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
            SendMessageW(g_hBody, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
            SendMessageW(g_hCustomEdit, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
            SendMessageW(g_hCustomApply, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
            UpdateTabContent(hwnd);
            break;
        }
        case WM_COMMAND:
        {
            WORD id = LOWORD(wParam);
            if (id >= IDC_NAV_BASE && id < IDC_NAV_BASE + IDC_NAV_COUNT)
            {
                g_CurrentTab = id - IDC_NAV_BASE;
                UpdateTabContent(hwnd);
            }
            else if (id == IDC_CUSTOM_APPLY)
            {
                HandleCustomApply(hwnd);
            }
            else if (id >= IDC_ACTION_1 && id <= IDC_ACTION_8)
            {
                int act = id - IDC_ACTION_1;
                if (g_CurrentTab == 0)
                {
                    if (act == 0) ShellExecuteW(hwnd, L"open", L"control.exe", L"sysdm.cpl", NULL, SW_SHOWNORMAL);
                    else if (act == 1) ShellExecuteW(hwnd, L"open", L"winver.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 2) ShellExecuteW(hwnd, L"open", L"arnavmonitor.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 3) ShellExecuteW(hwnd, L"open", L"arnavdoctor.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 4) ShellExecuteW(hwnd, L"open", L"mmc.exe", L"devmgmt.msc", NULL, SW_SHOWNORMAL);
                    else ShellExecuteW(hwnd, L"open", L"taskmgr.exe", NULL, NULL, SW_SHOWNORMAL);
                }
                else if (g_CurrentTab == 1)
                {
                    if (act == 0) WriteShellDword(L"FloatingDockMode", (ReadShellDword(L"FloatingDockMode", 1) + 1) % 3);
                    else if (act == 1) WriteShellDword(L"DockPosition", ReadShellDword(L"DockPosition", 0) ? 0 : 1);
                    else if (act == 2)
                    {
                        DWORD cur = ReadShellDword(L"DockRadius", 16);
                        WriteShellDword(L"DockRadius", (cur == 0) ? 16 : ((cur == 16) ? 26 : 0));
                    }
                    else if (act == 3)
                    {
                        DWORD cur = ReadShellDword(L"DockHeight", 52);
                        WriteShellDword(L"DockHeight", (cur == 44) ? 52 : ((cur == 52) ? 64 : 44));
                    }
                    else if (act == 4)
                    {
                        DWORD cur = ReadShellDword(L"DockMargin", 12);
                        WriteShellDword(L"DockMargin", (cur == 0) ? 12 : ((cur == 12) ? 24 : 0));
                    }
                    else if (act == 5) WriteShellDword(L"DockShowClock", ReadShellDword(L"DockShowClock", 1) ? 0 : 1);
                    else if (act == 6) WriteShellDword(L"DockShowSearch", ReadShellDword(L"DockShowSearch", 1) ? 0 : 1);
                    else
                    {
                        static int tintIdx = 0;
                        DWORD bgList[4] = { RGB(241, 245, 249), RGB(15, 23, 42), RGB(8, 47, 73), RGB(254, 243, 199) };
                        DWORD fgList[4] = { RGB(15, 23, 42), RGB(241, 245, 249), RGB(224, 242, 254), RGB(120, 53, 15) };
                        tintIdx = (tintIdx + 1) % 4;
                        WriteShellDword(L"DockBgColor", bgList[tintIdx]);
                        WriteShellDword(L"DockTextColor", fgList[tintIdx]);
                    }
                    UpdateTabContent(hwnd);
                }
                else if (g_CurrentTab == 2)
                {
                    if (act == 0)
                    {
                        DWORD cur = ReadShellDword(L"DockPillGap", 12);
                        WriteShellDword(L"DockPillGap", (cur <= 6) ? 12 : ((cur <= 12) ? 24 : 6));
                    }
                    else if (act == 1)
                    {
                        DWORD cur = ReadShellDword(L"DockOpacity", 244);
                        WriteShellDword(L"DockOpacity", (cur >= 250) ? 228 : ((cur >= 210) ? 190 : 255));
                    }
                    else if (act == 2)
                    {
                        DWORD cur = ReadShellDword(L"DockBorderWidth", 1);
                        WriteShellDword(L"DockBorderWidth", (cur + 1) % 3);
                    }
                    else if (act == 3)
                    {
                        static int bIdx = 0;
                        DWORD brds[5] = { RGB(56, 189, 248), RGB(16, 185, 129), RGB(168, 85, 247), RGB(245, 158, 11), RGB(148, 163, 184) };
                        bIdx = (bIdx + 1) % 5;
                        WriteShellDword(L"DockBorderColor", brds[bIdx]);
                    }
                    else if (act == 4) WriteShellDword(L"DockClock24h", ReadShellDword(L"DockClock24h", 0) ? 0 : 1);
                    else if (act == 5) WriteShellDword(L"DockClockSeconds", ReadShellDword(L"DockClockSeconds", 0) ? 0 : 1);
                    else if (act == 6) WriteShellDword(L"DockWin11Center", ReadShellDword(L"DockWin11Center", 1) ? 0 : 1);
                    else WriteShellDword(L"DockShowPins", ReadShellDword(L"DockShowPins", 1) ? 0 : 1);
                    UpdateTabContent(hwnd);
                }
                else if (g_CurrentTab == 3)
                {
                    if (act == 0)
                    {
                        DWORD cur = ReadRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"ThemeMode", 0);
                        WriteRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"ThemeMode", (cur + 1) % 4, L"ArnavOSWidgets");
                    }
                    else if (act == 1)
                    {
                        DWORD cur = ReadRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"Opacity", 244);
                        DWORD next = (cur >= 250) ? 224 : ((cur >= 210) ? 190 : 255);
                        WriteRegDword(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", L"Opacity", next, L"ArnavOSWidgets");
                    }
                    else if (act == 2)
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
                    else if (act == 3)
                    {
                        NONCLIENTMETRICSW ncm;
                        ZeroMemory(&ncm, sizeof(ncm));
                        ncm.cbSize = sizeof(ncm);
                        if (SystemParametersInfoW(SPI_GETNONCLIENTMETRICS, sizeof(ncm), &ncm, 0))
                        {
                            ncm.iCaptionHeight = (ncm.iCaptionHeight > 22) ? 20 : 26;
                            ncm.iScrollWidth = (ncm.iScrollWidth > 16) ? 15 : 18;
                            SystemParametersInfoW(SPI_SETNONCLIENTMETRICS, sizeof(ncm), &ncm, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
                        }
                    }
                    else if (act == 4) ShellExecuteW(hwnd, L"open", L"arnavwidgets.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 5) ShellExecuteW(hwnd, L"open", L"arnavdropzone.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 6) ShellExecuteW(hwnd, L"open", L"arnavtheme.exe", NULL, NULL, SW_SHOWNORMAL);
                    else ShellExecuteW(hwnd, L"open", L"control.exe", L"desk.cpl", NULL, SW_SHOWNORMAL);
                    UpdateTabContent(hwnd);
                }
                else if (g_CurrentTab == 4)
                {
                    if (act == 0)
                    {
                        SystemParametersInfoW(0x004B, TRUE, NULL, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
                    }
                    else if (act == 1)
                    {
                        static BOOL bShadow = TRUE;
                        bShadow = !bShadow;
                        SystemParametersInfoW(0x1025, 0, (PVOID)(INT_PTR)bShadow, SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
                    }
                    else if (act == 2)
                    {
                        static BOOL bFast = FALSE;
                        bFast = !bFast;
                        SystemParametersInfoW(0x0071, 0, (PVOID)(INT_PTR)(bFast ? 15 : 10), SPIF_UPDATEINIFILE | SPIF_SENDCHANGE);
                    }
                    else if (act == 3)
                    {
                        DWORD cur = ReadRegDword(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ArnavOS\\LockScreen", L"Clock24h", 1);
                        WriteRegDword(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ArnavOS\\LockScreen", L"Clock24h", cur ? 0 : 1, NULL);
                    }
                    else if (act == 4)
                    {
                        static int lIdx = 0;
                        DWORD cols[4] = { RGB(56, 189, 248), RGB(168, 85, 247), RGB(52, 211, 153), RGB(251, 191, 36) };
                        lIdx = (lIdx + 1) % 4;
                        WriteRegDword(HKEY_LOCAL_MACHINE, L"SOFTWARE\\ArnavOS\\LockScreen", L"AccentColor", cols[lIdx], NULL);
                    }
                    else if (act == 5) ShellExecuteW(hwnd, L"open", L"control.exe", L"main.cpl", NULL, SW_SHOWNORMAL);
                    else if (act == 6) ShellExecuteW(hwnd, L"open", L"control.exe", L"main.cpl,@1", NULL, SW_SHOWNORMAL);
                    else ShellExecuteW(hwnd, L"open", L"control.exe", L"mmsys.cpl", NULL, SW_SHOWNORMAL);
                }
                else if (g_CurrentTab == 5)
                {
                    if (act == 0) ShellExecuteW(hwnd, L"open", L"control.exe", L"ncpa.cpl", NULL, SW_SHOWNORMAL);
                    else if (act == 1) ShellExecuteW(hwnd, L"open", L"control.exe", L"inetcpl.cpl", NULL, SW_SHOWNORMAL);
                    else if (act == 2) ShellExecuteW(hwnd, L"open", L"cmd.exe", L"/k ipconfig /all", NULL, SW_SHOWNORMAL);
                    else ShellExecuteW(hwnd, L"open", L"arnavdoctor.exe", NULL, NULL, SW_SHOWNORMAL);
                }
                else if (g_CurrentTab == 6)
                {
                    if (act == 0) ShellExecuteW(hwnd, L"open", L"arnav_ai.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 1) ShellExecuteW(hwnd, L"open", L"cmd.exe", L"/k %SystemRoot%\\arnav_ai_setup.cmd", NULL, SW_SHOWNORMAL);
                    else if (act == 2) ShellExecuteW(hwnd, L"open", L"cmd.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 3) ShellExecuteW(hwnd, L"open", L"arnavsearch.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 4) ShellExecuteW(hwnd, L"open", L"arnavnotes.exe", NULL, NULL, SW_SHOWNORMAL);
                    else ShellExecuteW(hwnd, L"open", L"arnavstudio.exe", NULL, NULL, SW_SHOWNORMAL);
                }
                else
                {
                    if (act == 0) ExportThemeProfile(hwnd);
                    else if (act == 1)
                    {
                        ResetAllCustomizations();
                        MessageBoxW(hwnd, L"Restored ArnavOS customization defaults.", L"ArnavOS Settings", MB_OK | MB_ICONINFORMATION);
                        UpdateTabContent(hwnd);
                    }
                    else if (act == 2) ShellExecuteW(hwnd, L"open", L"rapps.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 3) ShellExecuteW(hwnd, L"open", L"arnavfiles.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 4) ShellExecuteW(hwnd, L"open", L"arnavcalc.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 5) ShellExecuteW(hwnd, L"open", L"arnavlauncher.exe", NULL, NULL, SW_SHOWNORMAL);
                    else if (act == 6) ShellExecuteW(hwnd, L"open", L"arnavclip.exe", NULL, NULL, SW_SHOWNORMAL);
                    else ShellExecuteW(hwnd, L"open", L"arnavquick.exe", NULL, NULL, SW_SHOWNORMAL);
                }
            }
            break;
        }
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT sidebar = { 0, 0, 198, 410 };
            FillRect(hdc, &sidebar, g_hSideBrush);
            EndPaint(hwnd, &ps);
            break;
        }
        case WM_DESTROY:
            if (g_hSideBrush) DeleteObject(g_hSideBrush);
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
        L"ArnavOS Settings & Personalization",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, 720, 412,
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
