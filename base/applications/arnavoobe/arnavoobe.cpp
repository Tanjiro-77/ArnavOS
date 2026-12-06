/*
 * PROJECT:     ArnavOOB (Out-of-Box Experience Wizard)
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Windows 11/12-style First-Boot Experience for ArnavOS 1.0.0
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>
#include <stdio.h>
#include <commctrl.h>
#include <strsafe.h>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "advapi32.lib")
#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

// Control IDs
#define IDC_OOB_BTN_PREV        1000
#define IDC_OOB_BTN_NEXT        1001
#define IDC_OOB_BTN_SKIP        1002

// Sidebar step buttons
#define IDC_OOB_SIDEBAR_BASE    2000
#define MAX_STEPS               6

// Step 2: Theme & Accent
#define IDC_OOB_THEME_DARK      2100
#define IDC_OOB_THEME_LIGHT     2101
#define IDC_OOB_ACCENT_BLUE     2110
#define IDC_OOB_ACCENT_CYAN     2111
#define IDC_OOB_ACCENT_EMERALD  2112
#define IDC_OOB_ACCENT_VIOLET   2113

// Step 3: Taskbar
#define IDC_OOB_TASKBAR_3PILL   2200
#define IDC_OOB_TASKBAR_COMPACT 2201
#define IDC_OOB_TASKBAR_CLASSIC 2202
#define IDC_OOB_WIN11_CENTER    2203

// Step 4: Profile
#define IDC_OOB_USER_NAME       2300

// Step 5: AI & Offline Apps
#define IDC_OOB_AI_ENABLE       2400
#define IDC_OOB_OLLAMA_LOCAL    2401

// Wizard steps
enum OOB_STEP {
    STEP_WELCOME = 1,
    STEP_LOOK_THEME = 2,
    STEP_TASKBAR_WORKSPACE = 3,
    STEP_PROFILE = 4,
    STEP_AI_OFFLINE = 5,
    STEP_READY = 6
};

static HWND g_hWnd = NULL;
static HWND g_hSidebar = NULL;
static HWND g_hContent = NULL;
static HWND g_hTitle = NULL;
static HWND g_hDesc = NULL;
static HWND g_hBtnPrev = NULL;
static HWND g_hBtnNext = NULL;
static HWND g_hBtnSkip = NULL;

static HFONT g_hFontTitle = NULL;      // Segoe UI -22
static HFONT g_hFontBody = NULL;       // Segoe UI -14
static HFONT g_hFontSidebar = NULL;    // Segoe UI -13
static HFONT g_hFontSidebarActive = NULL; // Segoe UI -13 Bold
static HBRUSH g_hBgBrushDark = NULL;
static HBRUSH g_hBgBrushLight = NULL;
static HBRUSH g_hBgBrushSidebar = NULL;
static HBRUSH g_hBgBrushContent = NULL;

static HWND g_StepCtrls[32] = {0};
static int g_StepCtrlCount = 0;

static int g_CurrentStep = STEP_WELCOME;
static BOOL g_ThemeDark = TRUE;
static int g_TaskbarMode = 1;  // 1 = 3-Pill Floating, 2 = Compact Pill, 0 = Classic Edge
static BOOL g_Win11Center = TRUE;
static WCHAR g_UserName[64] = L"";
static int g_AccentIndex = 0;  // 0=Blue, 1=Cyan, 2=Emerald, 3=Violet
static BOOL g_AIEnabled = TRUE;
static BOOL g_OllamaLocal = FALSE;

// Accent colors (Win11 Blue, Cyan, Emerald, Violet)
static const COLORREF g_AccentColors[4] = {
    RGB(0x00, 0x78, 0xD4),  // Blue #0078D4
    RGB(0x38, 0xBD, 0xF8),  // Cyan #38BDF8
    RGB(0x10, 0xB9, 0x81),  // Emerald #10B981
    RGB(0xA8, 0x55, 0xF7)   // Violet #A855F7
};

static const WCHAR* g_AccentNames[4] = {
    L"Windows Blue",
    L"Arctic Cyan",
    L"Emerald Green",
    L"Violet Dream"
};

// Sidebar step info
struct SIDEBAR_STEP {
    int stepId;
    const WCHAR* shortName;
    const WCHAR* longName;
};

static const SIDEBAR_STEP g_SidebarSteps[MAX_STEPS] = {
    {STEP_WELCOME, L"1", L"Welcome"},
    {STEP_LOOK_THEME, L"2", L"Look & Theme"},
    {STEP_TASKBAR_WORKSPACE, L"3", L"Taskbar & Workspace"},
    {STEP_PROFILE, L"4", L"Your Profile"},
    {STEP_AI_OFFLINE, L"5", L"ArnavAI & Offline Apps"},
    {STEP_READY, L"6", L"Ready!"}
};

// Forward declarations
static void DestroyStepControls();
static void CreateStepWelcome();
static void CreateStepLookTheme();
static void CreateStepTaskbarWorkspace();
static void CreateStepProfile();
static void CreateStepAIOffline();
static void CreateStepReady();
static void NavigateToStep(int step);
static void SaveAllSettings();
static void ApplyThemeToSystem(BOOL dark);
static void WriteAccentToRegistry(int accentIndex);
static void WriteTaskbarModeToRegistry(int mode, BOOL win11Center);
static void WriteProfileToRegistry();
static void WriteAISettingsToRegistry();
static void BroadcastSettingsChange();

// Registry helpers
static DWORD ReadDwordHKLM(LPCWSTR subKey, LPCWSTR name, DWORD defVal)
{
    HKEY hKey = NULL;
    DWORD val = defVal, cb = sizeof(val);
    if (RegOpenKeyExW(HKEY_LOCAL_MACHINE, subKey, 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        RegQueryValueExW(hKey, name, NULL, NULL, (LPBYTE)&val, &cb);
        RegCloseKey(hKey);
    }
    return val;
}

static DWORD ReadDwordHKCU(LPCWSTR subKey, LPCWSTR name, DWORD defVal)
{
    HKEY hKey = NULL;
    DWORD val = defVal, cb = sizeof(val);
    if (RegOpenKeyExW(HKEY_CURRENT_USER, subKey, 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        RegQueryValueExW(hKey, name, NULL, NULL, (LPBYTE)&val, &cb);
        RegCloseKey(hKey);
    }
    return val;
}

static BOOL WriteDwordHKLM(LPCWSTR subKey, LPCWSTR name, DWORD val)
{
    HKEY hKey = NULL;
    LONG result = RegCreateKeyExW(HKEY_LOCAL_MACHINE, subKey, 0, NULL,
                                  REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL);
    if (result == ERROR_SUCCESS)
    {
        result = RegSetValueExW(hKey, name, 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        RegCloseKey(hKey);
    }
    return (result == ERROR_SUCCESS);
}

static BOOL WriteDwordHKCU(LPCWSTR subKey, LPCWSTR name, DWORD val)
{
    HKEY hKey = NULL;
    LONG result = RegCreateKeyExW(HKEY_CURRENT_USER, subKey, 0, NULL,
                                  REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL);
    if (result == ERROR_SUCCESS)
    {
        result = RegSetValueExW(hKey, name, 0, REG_DWORD, (const BYTE*)&val, sizeof(val));
        RegCloseKey(hKey);
    }
    return (result == ERROR_SUCCESS);
}

static BOOL WriteStringHKLM(LPCWSTR subKey, LPCWSTR name, LPCWSTR val)
{
    HKEY hKey = NULL;
    LONG result = RegCreateKeyExW(HKEY_LOCAL_MACHINE, subKey, 0, NULL,
                                  REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL);
    if (result == ERROR_SUCCESS)
    {
        DWORD cb = (DWORD)((wcslen(val) + 1) * sizeof(WCHAR));
        result = RegSetValueExW(hKey, name, 0, REG_SZ, (const BYTE*)val, cb);
        RegCloseKey(hKey);
    }
    return (result == ERROR_SUCCESS);
}

static BOOL WriteStringHKCU(LPCWSTR subKey, LPCWSTR name, LPCWSTR val)
{
    HKEY hKey = NULL;
    LONG result = RegCreateKeyExW(HKEY_CURRENT_USER, subKey, 0, NULL,
                                  REG_OPTION_NON_VOLATILE, KEY_WRITE, NULL, &hKey, NULL);
    if (result == ERROR_SUCCESS)
    {
        DWORD cb = (DWORD)((wcslen(val) + 1) * sizeof(WCHAR));
        result = RegSetValueExW(hKey, name, 0, REG_SZ, (const BYTE*)val, cb);
        RegCloseKey(hKey);
    }
    return (result == ERROR_SUCCESS);
}

static void DestroyStepControls()
{
    for (int i = 0; i < g_StepCtrlCount; i++)
    {
        if (g_StepCtrls[i])
        {
            DestroyWindow(g_StepCtrls[i]);
            g_StepCtrls[i] = NULL;
        }
    }
    g_StepCtrlCount = 0;
}

static void AddStepControl(HWND ctrl)
{
    if (g_StepCtrlCount < 32)
    {
        g_StepCtrls[g_StepCtrlCount++] = ctrl;
    }
}

static HWND CreateSidebarButton(int index, BOOL active)
{
    const SIDEBAR_STEP* step = &g_SidebarSteps[index];
    HWND btn = CreateWindowW(L"BUTTON", step->longName,
                             WS_CHILD | WS_VISIBLE | BS_OWNERDRAW,
                             0, 160 + index * 72, 280, 60,
                             g_hSidebar, (HMENU)(IDC_OOB_SIDEBAR_BASE + step->stepId),
                             GetModuleHandleW(NULL), NULL);
    return btn;
}

static void DrawSidebarButton(DRAWITEMSTRUCT* dis)
{
    if (dis->CtlID < IDC_OOB_SIDEBAR_BASE || dis->CtlID >= IDC_OOB_SIDEBAR_BASE + MAX_STEPS)
        return;

    int index = dis->CtlID - IDC_OOB_SIDEBAR_BASE;
    const SIDEBAR_STEP* step = &g_SidebarSteps[index];
    BOOL active = (step->stepId == g_CurrentStep);

    RECT rc = dis->rcItem;
    HDC hdc = dis->hDC;

    // Background
    if (active)
    {
        HBRUSH hBrush = CreateSolidBrush(RGB(0x0D, 0x11, 0x17)); // Active: near black
        FillRect(hdc, &rc, hBrush);
        DeleteObject(hBrush);

        // Accent left bar
        RECT barRc = {rc.left, rc.top, rc.left + 4, rc.bottom};
        HBRUSH hAccent = CreateSolidBrush(g_AccentColors[g_AccentIndex]);
        FillRect(hdc, &barRc, hAccent);
        DeleteObject(hAccent);
    }
    else
    {
        HBRUSH hBrush = CreateSolidBrush(RGB(0x14, 0x1A, 0x22)); // Inactive: dark slate
        FillRect(hdc, &rc, hBrush);
        DeleteObject(hBrush);
    }

    // Text
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, active ? RGB(0xF8, 0xFA, 0xFC) : RGB(0x94, 0xA3, 0xB8));

    HFONT hFont = active ? g_hFontSidebarActive : g_hFontSidebar;
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);

    WCHAR text[64];
    StringCchPrintfW(text, _countof(text), L"  %s  %s", step->shortName, step->longName);
    DrawTextW(hdc, text, -1, &rc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);

    SelectObject(hdc, hOldFont);
}

static void CreateStepWelcome()
{
    // Title
    HWND title = CreateWindowW(L"STATIC", L"Welcome to ArnavOS 1.0.0",
                               WS_CHILD | WS_VISIBLE | SS_LEFT,
                               40, 40, 500, 48,
                               g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(title, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
    AddStepControl(title);

    // Description
    HWND desc = CreateWindowW(L"STATIC",
                              L"ArnavOS is a modern, AI-integrated operating system built on the ReactOS kernel.\n"
                              L"Designed for developers, creators, and power users who want a beautiful,\n"
                              L"fast, and intelligent desktop experience.\n\n"
                              L"This short setup will personalize your ArnavOS in just a few steps.",
                              WS_CHILD | WS_VISIBLE | SS_LEFT,
                              40, 100, 500, 140,
                              g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(desc, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(desc);

    // Version badge
    HWND badge = CreateWindowW(L"STATIC", L"ArnavOS 1.0.0-release  •  Dark Horizon Edition",
                               WS_CHILD | WS_VISIBLE | SS_LEFT,
                               40, 260, 400, 28,
                               g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(badge, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    // Make it accent color
    SetWindowLongPtrW(badge, GWLP_USERDATA, (LONG_PTR)g_AccentColors[g_AccentIndex]);
    AddStepControl(badge);

    // Feature highlights
    const WCHAR* features[] = {
        L"✦  Windows 12-style 3-Pill Floating Taskbar",
        L"✦  Local Ollama AI (ArnavAI) + Cloud Fallback",
        L"✦  Snap Layouts, Mission Control, QuickLook",
        L"✦  Frosted Light & Dark Horizon Themes",
        L"✦  Native Win32 Apps: Browser, Paint, Music, Calendar, Vault"
    };
    for (int i = 0; i < 5; i++)
    {
        HWND feat = CreateWindowW(L"STATIC", features[i],
                                  WS_CHILD | WS_VISIBLE | SS_LEFT,
                                  40, 300 + i * 28, 480, 24,
                                  g_hContent, NULL, GetModuleHandleW(NULL), NULL);
        SendMessageW(feat, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
        AddStepControl(feat);
    }
}

static void CreateStepLookTheme()
{
    // Title
    HWND title = CreateWindowW(L"STATIC", L"Choose Your Look",
                               WS_CHILD | WS_VISIBLE | SS_LEFT,
                               40, 40, 500, 48,
                               g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(title, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
    AddStepControl(title);

    // Theme selection
    HWND themeLabel = CreateWindowW(L"STATIC", L"Theme",
                                    WS_CHILD | WS_VISIBLE | SS_LEFT,
                                    40, 100, 200, 24,
                                    g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(themeLabel, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(themeLabel);

    HWND darkBtn = CreateWindowW(L"BUTTON", L"Dark Horizon  (Deep slate, cyan accents, easy on eyes)",
                                 WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | BS_LEFT,
                                 60, 135, 460, 32,
                                 g_hContent, (HMENU)IDC_OOB_THEME_DARK, GetModuleHandleW(NULL), NULL);
    SendMessageW(darkBtn, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    if (g_ThemeDark) CheckDlgButton(g_hContent, IDC_OOB_THEME_DARK, BST_CHECKED);
    AddStepControl(darkBtn);

    HWND lightBtn = CreateWindowW(L"BUTTON", L"Frosted Light  (Translucent mica, warm neutrals, vibrant)",
                                  WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | BS_LEFT,
                                  60, 175, 460, 32,
                                  g_hContent, (HMENU)IDC_OOB_THEME_LIGHT, GetModuleHandleW(NULL), NULL);
    SendMessageW(lightBtn, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    if (!g_ThemeDark) CheckDlgButton(g_hContent, IDC_OOB_THEME_LIGHT, BST_CHECKED);
    AddStepControl(lightBtn);

    // Accent selection
    HWND accentLabel = CreateWindowW(L"STATIC", L"Accent Color",
                                     WS_CHILD | WS_VISIBLE | SS_LEFT,
                                     40, 230, 200, 24,
                                     g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(accentLabel, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(accentLabel);

    for (int i = 0; i < 4; i++)
    {
        int x = 60 + (i % 2) * 240;
        int y = 265 + (i / 2) * 50;

        HWND accentBtn = CreateWindowW(L"BUTTON", g_AccentNames[i],
                                       WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | BS_LEFT,
                                       x, y, 220, 40,
                                       g_hContent, (HMENU)(IDC_OOB_ACCENT_BLUE + i), GetModuleHandleW(NULL), NULL);
        SendMessageW(accentBtn, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
        if (i == g_AccentIndex) CheckDlgButton(g_hContent, IDC_OOB_ACCENT_BLUE + i, BST_CHECKED);
        // Store accent color for owner-draw
        SetWindowLongPtrW(accentBtn, GWLP_USERDATA, (LONG_PTR)g_AccentColors[i]);
        AddStepControl(accentBtn);
    }

    // Live preview box
    HWND previewLabel = CreateWindowW(L"STATIC", L"Live Preview",
                                      WS_CHILD | WS_VISIBLE | SS_LEFT,
                                      40, 380, 200, 24,
                                      g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(previewLabel, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(previewLabel);

    HWND preview = CreateWindowW(L"STATIC", L"",
                                 WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | WS_BORDER,
                                 40, 410, 480, 100,
                                 g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SetWindowLongPtrW(preview, GWLP_USERDATA, (LONG_PTR)MAKEWPARAM(g_ThemeDark, g_AccentIndex));
    AddStepControl(preview);
}

static void DrawThemePreview(DRAWITEMSTRUCT* dis)
{
    RECT rc = dis->rcItem;
    HDC hdc = dis->hDC;

    WPARAM data = (WPARAM)GetWindowLongPtrW(dis->hwndItem, GWLP_USERDATA);
    BOOL dark = (BOOL)LOWORD(data);
    int accentIdx = HIWORD(data);

    COLORREF bg = dark ? RGB(0x0F, 0x17, 0x2A) : RGB(0xF8, 0xFA, 0xFC);
    COLORREF cardBg = dark ? RGB(0x14, 0x1A, 0x22) : RGB(0xFF, 0xFF, 0xFF);
    COLORREF border = dark ? RGB(0x1E, 0x29, 0x3B) : RGB(0xE2, 0xE8, 0xF0);
    COLORREF text = dark ? RGB(0xF1, 0xF5, 0xF9) : RGB(0x0F, 0x17, 0x2A);
    COLORREF accent = g_AccentColors[accentIdx];

    // Background
    HBRUSH hBg = CreateSolidBrush(bg);
    FillRect(hdc, &rc, hBg);
    DeleteObject(hBg);

    // Card
    RECT card = {rc.left + 16, rc.top + 16, rc.right - 16, rc.bottom - 16};
    HBRUSH hCard = CreateSolidBrush(cardBg);
    FillRect(hdc, &card, hCard);
    DeleteObject(hCard);

    // Border
    HPEN hPen = CreatePen(PS_SOLID, 1, border);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    RoundRect(hdc, card.left, card.top, card.right, card.bottom, 12, 12);
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);

    // Accent bar at top of card
    RECT bar = {card.left, card.top, card.right, card.top + 4};
    HBRUSH hAccent = CreateSolidBrush(accent);
    FillRect(hdc, &bar, hAccent);
    DeleteObject(hAccent);

    // Sample text
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, text);
    HFONT hFont = CreateFontW(16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    DrawTextW(hdc, L"Sample window title", -1, &card, DT_LEFT | DT_TOP | DT_SINGLELINE);
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);

    // Sample button
    RECT btn = {card.left + 16, card.top + 40, card.left + 160, card.top + 72};
    HBRUSH hBtn = CreateSolidBrush(accent);
    FillRect(hdc, &btn, hBtn);
    DeleteObject(hBtn);
    SetTextColor(hdc, RGB(0xFF, 0xFF, 0xFF));
    DrawTextW(hdc, L"Button", -1, &btn, DT_CENTER | DT_VCENTER | DT_SINGLELINE);
}

static void DrawAccentRadioButton(DRAWITEMSTRUCT* dis)
{
    RECT rc = dis->rcItem;
    HDC hdc = dis->hDC;
    BOOL checked = (dis->itemState & ODS_CHECKED);
    COLORREF accent = (COLORREF)GetWindowLongPtrW(dis->hwndItem, GWLP_USERDATA);
    COLORREF bg = g_ThemeDark ? RGB(0x0F, 0x17, 0x2A) : RGB(0xF8, 0xFA, 0xFC);
    COLORREF text = g_ThemeDark ? RGB(0xF1, 0xF5, 0xF9) : RGB(0x0F, 0x17, 0x2A);

    // Background
    HBRUSH hBg = CreateSolidBrush(bg);
    FillRect(hdc, &rc, hBg);
    DeleteObject(hBg);

    // Radio circle
    int cx = rc.left + 12;
    int cy = rc.top + (rc.bottom - rc.top) / 2;
    int r = 10;

    HPEN hPen = CreatePen(PS_SOLID, 2, checked ? accent : (g_ThemeDark ? RGB(0x47, 0x55, 0x69) : RGB(0x94, 0xA3, 0xB8)));
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    Ellipse(hdc, cx - r, cy - r, cx + r, cy + r);
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);

    if (checked)
    {
        // Inner dot
        HBRUSH hDot = CreateSolidBrush(accent);
        HBRUSH hOldBrush2 = (HBRUSH)SelectObject(hdc, hDot);
        HPEN hPen2 = CreatePen(PS_NULL, 0, 0);
        HPEN hOldPen2 = (HPEN)SelectObject(hdc, hPen2);
        Ellipse(hdc, cx - 5, cy - 5, cx + 5, cy + 5);
        SelectObject(hdc, hOldBrush2);
        SelectObject(hdc, hOldPen2);
        DeleteObject(hDot);
        DeleteObject(hPen2);
    }

    // Label
    WCHAR textBuf[128];
    GetWindowTextW(dis->hwndItem, textBuf, _countof(textBuf));
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, text);
    HFONT hFont = g_hFontBody;
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    RECT textRc = {rc.left + 32, rc.top, rc.right, rc.bottom};
    DrawTextW(hdc, textBuf, -1, &textRc, DT_LEFT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, hOldFont);
}

static void CreateStepTaskbarWorkspace()
{
    // Title
    HWND title = CreateWindowW(L"STATIC", L"Taskbar & Workspace",
                               WS_CHILD | WS_VISIBLE | SS_LEFT,
                               40, 40, 500, 48,
                               g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(title, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
    AddStepControl(title);

    HWND desc = CreateWindowW(L"STATIC",
                              L"Choose how your taskbar behaves. The Windows 12 3-Pill design floats\n"
                              L"above the desktop with centered icons — modern, clean, and distraction-free.",
                              WS_CHILD | WS_VISIBLE | SS_LEFT,
                              40, 100, 500, 48,
                              g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(desc, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(desc);

    // Taskbar mode
    HWND modeLabel = CreateWindowW(L"STATIC", L"Taskbar Style",
                                   WS_CHILD | WS_VISIBLE | SS_LEFT,
                                   40, 160, 200, 24,
                                   g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(modeLabel, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(modeLabel);

    HWND pill3Btn = CreateWindowW(L"BUTTON", L"3-Pill Floating  (Windows 12 style — centered, rounded, translucent)",
                                  WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | BS_LEFT,
                                  60, 195, 480, 32,
                                  g_hContent, (HMENU)IDC_OOB_TASKBAR_3PILL, GetModuleHandleW(NULL), NULL);
    SendMessageW(pill3Btn, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    if (g_TaskbarMode == 1) CheckDlgButton(g_hContent, IDC_OOB_TASKBAR_3PILL, BST_CHECKED);
    AddStepControl(pill3Btn);

    HWND compactBtn = CreateWindowW(L"BUTTON", L"Compact Pill  (Slimmer, minimal, still centered)",
                                    WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | BS_LEFT,
                                    60, 235, 480, 32,
                                    g_hContent, (HMENU)IDC_OOB_TASKBAR_COMPACT, GetModuleHandleW(NULL), NULL);
    SendMessageW(compactBtn, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    if (g_TaskbarMode == 2) CheckDlgButton(g_hContent, IDC_OOB_TASKBAR_COMPACT, BST_CHECKED);
    AddStepControl(compactBtn);

    HWND classicBtn = CreateWindowW(L"BUTTON", L"Classic Edge  (Traditional bottom bar, left-aligned Start)",
                                    WS_CHILD | WS_VISIBLE | BS_AUTORADIOBUTTON | BS_LEFT,
                                    60, 275, 480, 32,
                                    g_hContent, (HMENU)IDC_OOB_TASKBAR_CLASSIC, GetModuleHandleW(NULL), NULL);
    SendMessageW(classicBtn, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    if (g_TaskbarMode == 0) CheckDlgButton(g_hContent, IDC_OOB_TASKBAR_CLASSIC, BST_CHECKED);
    AddStepControl(classicBtn);

    // Win11 Center toggle
    HWND centerBtn = CreateWindowW(L"BUTTON", L"Center Start & Icons (Windows 11 style)",
                                   WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | BS_LEFT,
                                   60, 330, 400, 28,
                                   g_hContent, (HMENU)IDC_OOB_WIN11_CENTER, GetModuleHandleW(NULL), NULL);
    SendMessageW(centerBtn, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    if (g_Win11Center) CheckDlgButton(g_hContent, IDC_OOB_WIN11_CENTER, BST_CHECKED);
    EnableWindow(centerBtn, g_TaskbarMode != 0);
    AddStepControl(centerBtn);

    // Preview
    HWND previewLabel = CreateWindowW(L"STATIC", L"Preview",
                                      WS_CHILD | WS_VISIBLE | SS_LEFT,
                                      40, 380, 200, 24,
                                      g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(previewLabel, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(previewLabel);

    HWND preview = CreateWindowW(L"STATIC", L"",
                                 WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | WS_BORDER,
                                 40, 410, 480, 90,
                                 g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SetWindowLongPtrW(preview, GWLP_USERDATA, (LONG_PTR)g_TaskbarMode);
    AddStepControl(preview);
}

static void DrawTaskbarPreview(DRAWITEMSTRUCT* dis)
{
    RECT rc = dis->rcItem;
    HDC hdc = dis->hDC;
    int mode = (int)GetWindowLongPtrW(dis->hwndItem, GWLP_USERDATA);

    COLORREF bg = g_ThemeDark ? RGB(0x0F, 0x17, 0x2A) : RGB(0xF8, 0xFA, 0xFC);
    COLORREF pillBg = g_ThemeDark ? RGB(0x14, 0x1A, 0x22) : RGB(0xFF, 0xFF, 0xFF);
    COLORREF border = g_ThemeDark ? RGB(0x1E, 0x29, 0x3B) : RGB(0xE2, 0xE8, 0xF0);
    COLORREF text = g_ThemeDark ? RGB(0xF1, 0xF5, 0xF9) : RGB(0x0F, 0x17, 0x2A);
    COLORREF accent = g_AccentColors[g_AccentIndex];

    // Background
    HBRUSH hBg = CreateSolidBrush(bg);
    FillRect(hdc, &rc, hBg);
    DeleteObject(hBg);

    // Taskbar area at bottom
    int barHeight = (mode == 2) ? 40 : 52;
    int barWidth = (mode == 0) ? (rc.right - rc.left - 32) : 720;
    int barLeft = (mode == 0) ? rc.left + 16 : (rc.left + (rc.right - rc.left - barWidth) / 2);
    int barTop = rc.bottom - barHeight - 16;

    RECT bar = {barLeft, barTop, barLeft + barWidth, barTop + barHeight};

    // Pill background
    HBRUSH hPill = CreateSolidBrush(pillBg);
    FillRect(hdc, &bar, hPill);
    DeleteObject(hPill);

    // Border
    HPEN hPen = CreatePen(PS_SOLID, 1, border);
    HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
    HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
    int radius = (mode == 2) ? 20 : 24;
    RoundRect(hdc, bar.left, bar.top, bar.right, bar.bottom, radius, radius);
    SelectObject(hdc, hOldBrush);
    SelectObject(hdc, hOldPen);
    DeleteObject(hPen);

    // Start button (left or center)
    int startSize = (mode == 2) ? 28 : 36;
    int startLeft, startTop = barTop + (barHeight - startSize) / 2;

    if (mode == 0 || !g_Win11Center)
    {
        startLeft = barLeft + 12;
    }
    else
    {
        startLeft = barLeft + (barWidth - startSize * 5) / 2; // Center group of 5
    }

    RECT startBtn = {startLeft, startTop, startLeft + startSize, startTop + startSize};
    HBRUSH hStart = CreateSolidBrush(accent);
    FillRect(hdc, &startBtn, hStart);
    DeleteObject(hStart);

    // Simple white window icon
    HPEN hWhitePen = CreatePen(PS_SOLID, 2, RGB(0xFF, 0xFF, 0xFF));
    HPEN hOldPen2 = (HPEN)SelectObject(hdc, hWhitePen);
    MoveToEx(hdc, startBtn.left + 8, startBtn.top + startSize / 2, NULL);
    LineTo(hdc, startBtn.right - 8, startBtn.top + startSize / 2);
    MoveToEx(hdc, startBtn.left + startSize / 2, startBtn.top + 8, NULL);
    LineTo(hdc, startBtn.left + startSize / 2, startBtn.bottom - 8);
    SelectObject(hdc, hOldPen2);
    DeleteObject(hWhitePen);

    // Pinned apps (3 pills style)
    if (mode != 0)
    {
        int pillW = 44;
        int pillH = (mode == 2) ? 28 : 36;
        int gap = 8;
        int groupW = 3 * pillW + 2 * gap;
        int groupLeft = barLeft + (barWidth - groupW) / 2 + startSize + 16;
        int pillTop = barTop + (barHeight - pillH) / 2;

        for (int i = 0; i < 3; i++)
        {
            RECT pill = {groupLeft + i * (pillW + gap), pillTop,
                         groupLeft + i * (pillW + gap) + pillW, pillTop + pillH};
            HBRUSH hApp = CreateSolidBrush(g_ThemeDark ? RGB(0x1E, 0x29, 0x3B) : RGB(0xF1, 0xF5, 0xF9));
            FillRect(hdc, &pill, hApp);
            DeleteObject(hApp);

            HPEN hPen2 = CreatePen(PS_SOLID, 1, border);
            HPEN hOldPen3 = (HPEN)SelectObject(hdc, hPen2);
            HBRUSH hOldBrush2 = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            RoundRect(hdc, pill.left, pill.top, pill.right, pill.bottom, 12, 12);
            SelectObject(hdc, hOldBrush2);
            SelectObject(hdc, hOldPen3);
            DeleteObject(hPen2);
        }
    }

    // System tray (right)
    int trayLeft = bar.right - 120;
    RECT tray = {trayLeft, barTop + 8, bar.right - 16, bar.bottom - 8};
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, text);
    HFONT hFont = CreateFontW(11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                              CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hFont);
    DrawTextW(hdc, L"🔋  📶  🔉  12:00", -1, &tray, DT_RIGHT | DT_VCENTER | DT_SINGLELINE);
    SelectObject(hdc, hOldFont);
    DeleteObject(hFont);
}

static void CreateStepProfile()
{
    // Title
    HWND title = CreateWindowW(L"STATIC", L"Your Profile",
                               WS_CHILD | WS_VISIBLE | SS_LEFT,
                               40, 40, 500, 48,
                               g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(title, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
    AddStepControl(title);

    HWND desc = CreateWindowW(L"STATIC",
                              L"Tell us who you are. This name appears on the lock screen,\n"
                              L"in widgets, and personalizes your ArnavOS experience.",
                              WS_CHILD | WS_VISIBLE | SS_LEFT,
                              40, 100, 500, 48,
                              g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(desc, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(desc);

    // Name input
    HWND nameLabel = CreateWindowW(L"STATIC", L"Your Name",
                                   WS_CHILD | WS_VISIBLE | SS_LEFT,
                                   40, 170, 150, 24,
                                   g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(nameLabel, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(nameLabel);

    HWND nameEdit = CreateWindowW(L"EDIT", g_UserName,
                                  WS_CHILD | WS_VISIBLE | WS_BORDER | ES_AUTOHSCROLL,
                                  40, 200, 400, 36,
                                  g_hContent, (HMENU)IDC_OOB_USER_NAME, GetModuleHandleW(NULL), NULL);
    SendMessageW(nameEdit, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(nameEdit);

    // Placeholder text
    if (wcslen(g_UserName) == 0)
    {
        SendMessageW(nameEdit, EM_SETCUEBANNER, TRUE, (LPARAM)L"Enter your name...");
    }

    // Preview of lock screen
    HWND previewLabel = CreateWindowW(L"STATIC", L"Lock Screen Preview",
                                      WS_CHILD | WS_VISIBLE | SS_LEFT,
                                      40, 260, 200, 24,
                                      g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(previewLabel, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(previewLabel);

    HWND preview = CreateWindowW(L"STATIC", L"",
                                 WS_CHILD | WS_VISIBLE | SS_OWNERDRAW | WS_BORDER,
                                 40, 290, 480, 180,
                                 g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    AddStepControl(preview);
}

static void DrawProfilePreview(DRAWITEMSTRUCT* dis)
{
    RECT rc = dis->rcItem;
    HDC hdc = dis->hDC;

    COLORREF bg = g_ThemeDark ? RGB(0x02, 0x06, 0x17) : RGB(0xF8, 0xFA, 0xFC);
    COLORREF text = g_ThemeDark ? RGB(0xF8, 0xFA, 0xFC) : RGB(0x0F, 0x17, 0x2A);
    COLORREF accent = g_AccentColors[g_AccentIndex];

    // Full dark background (lock screen style)
    HBRUSH hBg = CreateSolidBrush(bg);
    FillRect(hdc, &rc, hBg);
    DeleteObject(hBg);

    // Time
    SetBkMode(hdc, TRANSPARENT);
    SetTextColor(hdc, text);
    HFONT hTimeFont = CreateFontW(72, 0, 0, 0, FW_LIGHT, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT hOldFont = (HFONT)SelectObject(hdc, hTimeFont);
    RECT timeRc = {rc.left + 40, rc.top + 40, rc.right - 40, rc.top + 140};
    DrawTextW(hdc, L"12:34", -1, &timeRc, DT_LEFT | DT_TOP | DT_SINGLELINE);
    SelectObject(hdc, hOldFont);
    DeleteObject(hTimeFont);

    // Date
    HFONT hDateFont = CreateFontW(20, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT hOldFont2 = (HFONT)SelectObject(hdc, hDateFont);
    RECT dateRc = {rc.left + 40, rc.top + 130, rc.right - 40, rc.top + 160};
    DrawTextW(hdc, L"Saturday, December 6, 2026", -1, &dateRc, DT_LEFT | DT_TOP | DT_SINGLELINE);
    SelectObject(hdc, hOldFont2);
    DeleteObject(hDateFont);

    // Welcome banner with user name
    WCHAR welcomeText[128];
    if (wcslen(g_UserName) > 0)
    {
        StringCchPrintfW(welcomeText, _countof(welcomeText), L"Welcome, %s", g_UserName);
    }
    else
    {
        StringCchCopyW(welcomeText, _countof(welcomeText), L"Welcome to ArnavOS");
    }

    HFONT hWelcomeFont = CreateFontW(24, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                     DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                     CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
    HFONT hOldFont3 = (HFONT)SelectObject(hdc, hWelcomeFont);
    SetTextColor(hdc, accent);
    RECT welcomeRc = {rc.left + 40, rc.top + 180, rc.right - 40, rc.top + 220};
    DrawTextW(hdc, welcomeText, -1, &welcomeRc, DT_LEFT | DT_TOP | DT_SINGLELINE);
    SelectObject(hdc, hOldFont3);
    DeleteObject(hWelcomeFont);

    // Accent line
    RECT line = {rc.left + 40, rc.top + 220, rc.left + 40 + 120, rc.top + 224};
    HBRUSH hLine = CreateSolidBrush(accent);
    FillRect(hdc, &line, hLine);
    DeleteObject(hLine);
}

static void CreateStepAIOffline()
{
    // Title
    HWND title = CreateWindowW(L"STATIC", L"ArnavAI & Offline Apps",
                               WS_CHILD | WS_VISIBLE | SS_LEFT,
                               40, 40, 500, 48,
                               g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(title, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
    AddStepControl(title);

    HWND desc = CreateWindowW(L"STATIC",
                              L"ArnavAI runs locally via Ollama for complete privacy — no data leaves your device.\n"
                              L"Enable cloud fallback for more powerful models when online.",
                              WS_CHILD | WS_VISIBLE | SS_LEFT,
                              40, 100, 500, 48,
                              g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(desc, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(desc);

    // AI Enable
    HWND aiBtn = CreateWindowW(L"BUTTON", L"Enable ArnavAI (local inference via Ollama, cloud fallback when online)",
                               WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | BS_LEFT,
                               60, 160, 500, 32,
                               g_hContent, (HMENU)IDC_OOB_AI_ENABLE, GetModuleHandleW(NULL), NULL);
    SendMessageW(aiBtn, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    if (g_AIEnabled) CheckDlgButton(g_hContent, IDC_OOB_AI_ENABLE, BST_CHECKED);
    AddStepControl(aiBtn);

    // Ollama Local
    HWND ollamaBtn = CreateWindowW(L"BUTTON", L"Prefer fully offline — use bundled GGUF model on install media (no internet ever)",
                                   WS_CHILD | WS_VISIBLE | BS_AUTOCHECKBOX | BS_LEFT,
                                   60, 210, 500, 32,
                                   g_hContent, (HMENU)IDC_OOB_OLLAMA_LOCAL, GetModuleHandleW(NULL), NULL);
    SendMessageW(ollamaBtn, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    if (g_OllamaLocal) CheckDlgButton(g_hContent, IDC_OOB_OLLAMA_LOCAL, BST_CHECKED);
    EnableWindow(ollamaBtn, g_AIEnabled);
    AddStepControl(ollamaBtn);

    // Offline apps info
    HWND offlineLabel = CreateWindowW(L"STATIC", L"Included Offline Apps",
                                      WS_CHILD | WS_VISIBLE | SS_LEFT,
                                      40, 270, 300, 24,
                                      g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(offlineLabel, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(offlineLabel);

    const WCHAR* apps[] = {
        L"🌐  ArnavBrowser — Lightweight web browser + AI page summarizer",
        L"🎨  ArnavPaint — Modern paint studio + AI art prompts",
        L"🎵  ArnavMusic — Audio player, soundboard & tone studio",
        L"📅  ArnavCalendar — Monthly planner + AI schedule coach",
        L"🔐  ArnavPass — Security vault, password generator & file hasher",
        L"📁  ArnavFiles — File explorer with QuickLook & snap layouts",
        L"🚀  ArnavLauncher — Start menu with integrated search",
        L"📊  ArnavMonitor — System resources & AI insights",
        L"✂  ArnavSnap — Window tiling & snap assist (Win11 style)",
        L"⚙  ArnavSettings — Complete system preferences"
    };

    for (int i = 0; i < 10; i++)
    {
        HWND app = CreateWindowW(L"STATIC", apps[i],
                                 WS_CHILD | WS_VISIBLE | SS_LEFT,
                                 60, 305 + i * 24, 480, 22,
                                 g_hContent, NULL, GetModuleHandleW(NULL), NULL);
        SendMessageW(app, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
        AddStepControl(app);
    }
}

static void CreateStepReady()
{
    // Title
    HWND title = CreateWindowW(L"STATIC", L"You're All Set!",
                               WS_CHILD | WS_VISIBLE | SS_LEFT,
                               40, 40, 500, 48,
                               g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(title, WM_SETFONT, (WPARAM)g_hFontTitle, TRUE);
    AddStepControl(title);

    HWND desc = CreateWindowW(L"STATIC",
                              L"ArnavOS 1.0.0 is ready to go. Your preferences have been saved:\n\n"
                              L"  • Theme: %s\n"
                              L"  • Accent: %s\n"
                              L"  • Taskbar: %s\n"
                              L"  • Start Centered: %s\n"
                              L"  • Your Name: %s\n"
                              L"  • ArnavAI: %s\n"
                              L"  • Offline Only: %s",
                              WS_CHILD | WS_VISIBLE | SS_LEFT,
                              40, 110, 500, 200,
                              g_hContent, NULL, GetModuleHandleW(NULL), NULL);
    SendMessageW(desc, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);
    AddStepControl(desc);

    // We'll update the text in NavigateToStep
    SetWindowLongPtrW(desc, GWLP_USERDATA, 1); // Mark as summary control
}

static void UpdateReadySummary()
{
    HWND summary = NULL;
    for (int i = 0; i < g_StepCtrlCount; i++)
    {
        if (GetWindowLongPtrW(g_StepCtrls[i], GWLP_USERDATA) == 1)
        {
            summary = g_StepCtrls[i];
            break;
        }
    }

    if (summary)
    {
        WCHAR text[1024];
        const WCHAR* themeStr = g_ThemeDark ? L"Dark Horizon" : L"Frosted Light";
        const WCHAR* taskbarStr = (g_TaskbarMode == 1) ? L"3-Pill Floating" :
                                  (g_TaskbarMode == 2) ? L"Compact Pill" : L"Classic Edge";
        const WCHAR* centerStr = g_Win11Center ? L"Yes" : L"No";
        const WCHAR* aiStr = g_AIEnabled ? L"Enabled" : L"Disabled";
        const WCHAR* offlineStr = g_OllamaLocal ? L"Yes" : L"No";

        StringCchPrintfW(text, _countof(text),
                         L"ArnavOS 1.0.0 is ready to go. Your preferences have been saved:\n\n"
                         L"  • Theme: %s\n"
                         L"  • Accent: %s\n"
                         L"  • Taskbar: %s\n"
                         L"  • Start Centered: %s\n"
                         L"  • Your Name: %s\n"
                         L"  • ArnavAI: %s\n"
                         L"  • Offline Only: %s",
                         themeStr, g_AccentNames[g_AccentIndex], taskbarStr,
                         centerStr, wcslen(g_UserName) > 0 ? g_UserName : L"(not set)",
                         aiStr, offlineStr);

        SetWindowTextW(summary, text);
    }
}

static void NavigateToStep(int step)
{
    if (step < STEP_WELCOME || step > STEP_READY) return;

    // Save current step data
    if (g_CurrentStep == STEP_LOOK_THEME)
    {
        g_ThemeDark = (IsDlgButtonChecked(g_hContent, IDC_OOB_THEME_DARK) == BST_CHECKED);
        for (int i = 0; i < 4; i++)
        {
            if (IsDlgButtonChecked(g_hContent, IDC_OOB_ACCENT_BLUE + i) == BST_CHECKED)
            {
                g_AccentIndex = i;
                break;
            }
        }
    }
    else if (g_CurrentStep == STEP_TASKBAR_WORKSPACE)
    {
        if (IsDlgButtonChecked(g_hContent, IDC_OOB_TASKBAR_3PILL) == BST_CHECKED) g_TaskbarMode = 1;
        else if (IsDlgButtonChecked(g_hContent, IDC_OOB_TASKBAR_COMPACT) == BST_CHECKED) g_TaskbarMode = 2;
        else if (IsDlgButtonChecked(g_hContent, IDC_OOB_TASKBAR_CLASSIC) == BST_CHECKED) g_TaskbarMode = 0;
        g_Win11Center = (IsDlgButtonChecked(g_hContent, IDC_OOB_WIN11_CENTER) == BST_CHECKED);
    }
    else if (g_CurrentStep == STEP_PROFILE)
    {
        GetWindowTextW(GetDlgItem(g_hContent, IDC_OOB_USER_NAME), g_UserName, _countof(g_UserName));
    }
    else if (g_CurrentStep == STEP_AI_OFFLINE)
    {
        g_AIEnabled = (IsDlgButtonChecked(g_hContent, IDC_OOB_AI_ENABLE) == BST_CHECKED);
        g_OllamaLocal = (IsDlgButtonChecked(g_hContent, IDC_OOB_OLLAMA_LOCAL) == BST_CHECKED);
    }

    g_CurrentStep = step;
    DestroyStepControls();

    // Update sidebar buttons (force repaint)
    for (int i = 0; i < MAX_STEPS; i++)
    {
        HWND btn = GetDlgItem(g_hSidebar, IDC_OOB_SIDEBAR_BASE + g_SidebarSteps[i].stepId);
        if (btn) InvalidateRect(btn, NULL, TRUE);
    }

    // Create new step controls
    switch (step)
    {
        case STEP_WELCOME: CreateStepWelcome(); break;
        case STEP_LOOK_THEME: CreateStepLookTheme(); break;
        case STEP_TASKBAR_WORKSPACE: CreateStepTaskbarWorkspace(); break;
        case STEP_PROFILE: CreateStepProfile(); break;
        case STEP_AI_OFFLINE: CreateStepAIOffline(); break;
        case STEP_READY:
            CreateStepReady();
            UpdateReadySummary();
            break;
    }

    // Update navigation buttons
    EnableWindow(g_hBtnPrev, step > STEP_WELCOME);
    EnableWindow(g_hBtnSkip, step < STEP_READY);
    SetWindowTextW(g_hBtnNext, step < STEP_READY ? L"Next →" : L"Finish");

    // Apply live theme preview
    if (step == STEP_LOOK_THEME || step == STEP_PROFILE || step == STEP_TASKBAR_WORKSPACE)
    {
        // Force preview redraw
        for (int i = 0; i < g_StepCtrlCount; i++)
        {
            InvalidateRect(g_StepCtrls[i], NULL, TRUE);
        }
    }
}

static void SaveAllSettings()
{
    // Theme
    WriteDwordHKLM(L"SOFTWARE\\ArnavOS", L"ThemeDark", g_ThemeDark ? 1 : 0);
    WriteDwordHKCU(L"Software\\ArnavOS\\Shell", L"ThemeDark", g_ThemeDark ? 1 : 0);
    WriteDwordHKCU(L"Software\\ArnavOS\\Widgets", L"ThemeMode", g_ThemeDark ? 1 : 0);

    // Accent
    WriteAccentToRegistry(g_AccentIndex);

    // Taskbar
    WriteTaskbarModeToRegistry(g_TaskbarMode, g_Win11Center);

    // Profile
    WriteProfileToRegistry();

    // AI
    WriteAISettingsToRegistry();

    // Broadcast changes
    BroadcastSettingsChange();
}

static void WriteAccentToRegistry(int accentIndex)
{
    COLORREF accent = g_AccentColors[accentIndex];
    DWORD r = GetRValue(accent);
    DWORD g = GetGValue(accent);
    DWORD b = GetBValue(accent);

    // Store as RGB DWORD (0x00BBGGRR)
    DWORD rgb = (b << 16) | (g << 8) | r;
    WriteDwordHKLM(L"SOFTWARE\\ArnavOS", L"AccentColor", rgb);
    WriteDwordHKCU(L"Software\\ArnavOS\\Shell", L"AccentColor", rgb);
    WriteDwordHKCU(L"Software\\ArnavOS\\Widgets", L"AccentColor", rgb);
}

static void WriteTaskbarModeToRegistry(int mode, BOOL win11Center)
{
    // FloatingDockMode: 1 = 3-Pill Floating, 2 = Compact Pill, 0 = Classic Edge
    WriteDwordHKLM(L"SOFTWARE\\ArnavOS", L"FloatingDockMode", (DWORD)mode);
    WriteDwordHKCU(L"Software\\ArnavOS\\Shell", L"FloatingDockMode", (DWORD)mode);
    WriteDwordHKLM(L"SOFTWARE\\ArnavOS", L"DockWin11Center", win11Center ? 1 : 0);
    WriteDwordHKCU(L"Software\\ArnavOS\\Shell", L"DockWin11Center", win11Center ? 1 : 0);
}

static void WriteProfileToRegistry()
{
    if (wcslen(g_UserName) > 0)
    {
        WriteStringHKLM(L"SOFTWARE\\ArnavOS\\LockScreen", L"BannerText", g_UserName);
        WriteStringHKCU(L"Software\\ArnavOS\\Widgets", L"OwnerName", g_UserName);
    }
}

static void WriteAISettingsToRegistry()
{
    WriteDwordHKLM(L"SOFTWARE\\ArnavOS", L"AIEnabled", g_AIEnabled ? 1 : 0);
    WriteDwordHKLM(L"SOFTWARE\\ArnavOS", L"OllamaLocalOnly", g_OllamaLocal ? 1 : 0);
    WriteDwordHKCU(L"Software\\ArnavOS\\AI", L"Enabled", g_AIEnabled ? 1 : 0);
    WriteDwordHKCU(L"Software\\ArnavOS\\AI", L"OfflineOnly", g_OllamaLocal ? 1 : 0);
}

static void BroadcastSettingsChange()
{
    // Broadcast to all top-level windows
    SendMessageTimeoutW(HWND_BROADCAST, WM_SETTINGCHANGE, 0,
                        (LPARAM)L"ArnavOS", SMTO_ABORTIFHUNG, 1000, NULL);
    SendMessageTimeoutW(HWND_BROADCAST, WM_THEMECHANGED, 0, 0,
                        SMTO_ABORTIFHUNG, 1000, NULL);
}

static void LoadSavedSettings()
{
    // Load from registry (HKCU first, then HKLM)
    DWORD val = ReadDwordHKCU(L"Software\\ArnavOS\\Shell", L"ThemeDark", 0xFFFFFFFF);
    if (val != 0xFFFFFFFF) g_ThemeDark = (val != 0);
    else
    {
        val = ReadDwordHKLM(L"SOFTWARE\\ArnavOS", L"ThemeDark", 1);
        g_ThemeDark = (val != 0);
    }

    val = ReadDwordHKCU(L"Software\\ArnavOS\\Shell", L"AccentColor", 0xFFFFFFFF);
    if (val != 0xFFFFFFFF)
    {
        // Find matching accent
        for (int i = 0; i < 4; i++)
        {
            COLORREF accent = g_AccentColors[i];
            DWORD rgb = (GetBValue(accent) << 16) | (GetGValue(accent) << 8) | GetRValue(accent);
            if (rgb == val) { g_AccentIndex = i; break; }
        }
    }

    val = ReadDwordHKCU(L"Software\\ArnavOS\\Shell", L"FloatingDockMode", 0xFFFFFFFF);
    if (val != 0xFFFFFFFF) g_TaskbarMode = (int)val;
    else
    {
        val = ReadDwordHKLM(L"SOFTWARE\\ArnavOS", L"FloatingDockMode", 1);
        g_TaskbarMode = (int)val;
    }

    val = ReadDwordHKCU(L"Software\\ArnavOS\\Shell", L"DockWin11Center", 0xFFFFFFFF);
    if (val != 0xFFFFFFFF) g_Win11Center = (val != 0);
    else
    {
        val = ReadDwordHKLM(L"SOFTWARE\\ArnavOS", L"DockWin11Center", 1);
        g_Win11Center = (val != 0);
    }

    // Load user name
    HKEY hKey = NULL;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, L"Software\\ArnavOS\\Widgets", 0, KEY_READ, &hKey) == ERROR_SUCCESS)
    {
        WCHAR buf[64];
        DWORD cb = sizeof(buf);
        if (RegQueryValueExW(hKey, L"OwnerName", NULL, NULL, (LPBYTE)buf, &cb) == ERROR_SUCCESS)
        {
            StringCchCopyW(g_UserName, _countof(g_UserName), buf);
        }
        RegCloseKey(hKey);
    }

    // Load AI settings
    val = ReadDwordHKCU(L"Software\\ArnavOS\\AI", L"Enabled", 0xFFFFFFFF);
    if (val != 0xFFFFFFFF) g_AIEnabled = (val != 0);
    else
    {
        val = ReadDwordHKLM(L"SOFTWARE\\ArnavOS", L"AIEnabled", 1);
        g_AIEnabled = (val != 0);
    }

    val = ReadDwordHKCU(L"Software\\ArnavOS\\AI", L"OfflineOnly", 0xFFFFFFFF);
    if (val != 0xFFFFFFFF) g_OllamaLocal = (val != 0);
    else
    {
        val = ReadDwordHKLM(L"SOFTWARE\\ArnavOS", L"OllamaLocalOnly", 0);
        g_OllamaLocal = (val != 0);
    }
}

LRESULT CALLBACK ContentWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    // Handle custom drawing for previews
    if (msg == WM_DRAWITEM)
    {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;
        if (dis->CtlType == ODT_STATIC)
        {
            // Check if it's a preview control
            LONG_PTR data = GetWindowLongPtrW(dis->hwndItem, GWLP_USERDATA);
            if (data != 0)
            {
                // Determine which preview by step
                if (g_CurrentStep == STEP_LOOK_THEME)
                    DrawThemePreview(dis);
                else if (g_CurrentStep == STEP_TASKBAR_WORKSPACE)
                    DrawTaskbarPreview(dis);
                else if (g_CurrentStep == STEP_PROFILE)
                    DrawProfilePreview(dis);
                return TRUE;
            }
        }
        else if (dis->CtlType == ODT_BUTTON)
        {
            // Accent radio buttons
            if (dis->CtlID >= IDC_OOB_ACCENT_BLUE && dis->CtlID <= IDC_OOB_ACCENT_VIOLET)
            {
                DrawAccentRadioButton(dis);
                return TRUE;
            }
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK SidebarWndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    if (msg == WM_DRAWITEM)
    {
        DRAWITEMSTRUCT* dis = (DRAWITEMSTRUCT*)lParam;
        if (dis->CtlType == ODT_BUTTON && dis->CtlID >= IDC_OOB_SIDEBAR_BASE)
        {
            DrawSidebarButton(dis);
            return TRUE;
        }
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            InitCommonControls();

            // Fonts
            g_hFontTitle = CreateFontW(22, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFontBody = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFontSidebar = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFontSidebarActive = CreateFontW(13, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                               DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                               CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            // Brushes
            g_hBgBrushDark = CreateSolidBrush(RGB(0x0F, 0x17, 0x2A));      // Deep slate
            g_hBgBrushLight = CreateSolidBrush(RGB(0xF8, 0xFA, 0xFC));     // Mica light
            g_hBgBrushSidebar = CreateSolidBrush(RGB(0x0D, 0x11, 0x17));   // Near black
            g_hBgBrushContent = CreateSolidBrush(RGB(0x0F, 0x17, 0x2A));   // Deep slate

            // Window size: 880x580
            int w = 880;
            int h = 580;
            int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
            int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

            // Sidebar (280px wide)
            WNDCLASSW wcSidebar = {0};
            wcSidebar.lpfnWndProc = SidebarWndProc;
            wcSidebar.hInstance = GetModuleHandleW(NULL);
            wcSidebar.hCursor = LoadCursor(NULL, IDC_ARROW);
            wcSidebar.hbrBackground = g_hBgBrushSidebar;
            wcSidebar.lpszClassName = L"ArnavOOBSidebar";
            RegisterClassW(&wcSidebar);

            g_hSidebar = CreateWindowExW(0, L"ArnavOOBSidebar", L"",
                                         WS_CHILD | WS_VISIBLE,
                                         0, 0, 280, h, hwnd, NULL, GetModuleHandleW(NULL), NULL);

            // Sidebar content - Logo & Steps
            HWND logo = CreateWindowW(L"STATIC", L"ArnavOS 1.0.0",
                                      WS_CHILD | WS_VISIBLE | SS_CENTER | SS_OWNERDRAW,
                                      0, 32, 280, 48,
                                      g_hSidebar, NULL, GetModuleHandleW(NULL), NULL);
            HFONT hLogoFont = CreateFontW(20, 0, 0, 0, FW_BOLD, FALSE, FALSE, FALSE,
                                          DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                          CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            SendMessageW(logo, WM_SETFONT, (WPARAM)hLogoFont, TRUE);
            // Color handled via WM_CTLCOLORSTATIC

            HWND tagline = CreateWindowW(L"STATIC", L"Dark Horizon Edition",
                                         WS_CHILD | WS_VISIBLE | SS_CENTER | SS_OWNERDRAW,
                                         0, 80, 280, 24,
                                         g_hSidebar, NULL, GetModuleHandleW(NULL), NULL);
            HFONT hTagFont = CreateFontW(11, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                         DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                         CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            SendMessageW(tagline, WM_SETFONT, (WPARAM)hTagFont, TRUE);
            // Color handled via WM_CTLCOLORSTATIC

            // Separator line
            HWND sep = CreateWindowW(L"STATIC", L"",
                                     WS_CHILD | WS_VISIBLE | SS_ETCHEDHORZ,
                                     24, 120, 232, 2,
                                     g_hSidebar, NULL, GetModuleHandleW(NULL), NULL);

            // Step buttons
            for (int i = 0; i < MAX_STEPS; i++)
            {
                CreateSidebarButton(i, g_SidebarSteps[i].stepId == STEP_WELCOME);
            }

            // Content area (600px wide)
            WNDCLASSW wcContent = {0};
            wcContent.lpfnWndProc = ContentWndProc;
            wcContent.hInstance = GetModuleHandleW(NULL);
            wcContent.hCursor = LoadCursor(NULL, IDC_ARROW);
            wcContent.hbrBackground = g_ThemeDark ? g_hBgBrushDark : g_hBgBrushLight;
            wcContent.lpszClassName = L"ArnavOOBContent";
            RegisterClassW(&wcContent);

            g_hContent = CreateWindowExW(0, L"ArnavOOBContent", L"",
                                         WS_CHILD | WS_VISIBLE,
                                         280, 0, w - 280, h, hwnd, NULL, GetModuleHandleW(NULL), NULL);

            // Navigation buttons (bottom of content area)
            g_hBtnPrev = CreateWindowW(L"BUTTON", L"← Back",
                                       WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       40, h - 60, 100, 36,
                                       g_hContent, (HMENU)IDC_OOB_BTN_PREV, GetModuleHandleW(NULL), NULL);
            SendMessageW(g_hBtnPrev, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);

            g_hBtnSkip = CreateWindowW(L"BUTTON", L"Skip",
                                       WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       (w - 280) - 220, h - 60, 100, 36,
                                       g_hContent, (HMENU)IDC_OOB_BTN_SKIP, GetModuleHandleW(NULL), NULL);
            SendMessageW(g_hBtnSkip, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);

            g_hBtnNext = CreateWindowW(L"BUTTON", L"Next →",
                                       WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON | BS_DEFPUSHBUTTON,
                                       (w - 280) - 100, h - 60, 100, 36,
                                       g_hContent, (HMENU)IDC_OOB_BTN_NEXT, GetModuleHandleW(NULL), NULL);
            SendMessageW(g_hBtnNext, WM_SETFONT, (WPARAM)g_hFontBody, TRUE);

            // Style the Next button with accent
            SetWindowLongPtrW(g_hBtnNext, GWLP_USERDATA, 1); // Mark for owner-draw

            // Load saved settings
            LoadSavedSettings();

            // Start at welcome
            NavigateToStep(STEP_WELCOME);
            break;
        }

        case WM_COMMAND:
        {
            WORD id = LOWORD(wParam);
            WORD code = HIWORD(wParam);

            if (id >= IDC_OOB_SIDEBAR_BASE && id < IDC_OOB_SIDEBAR_BASE + MAX_STEPS && code == BN_CLICKED)
            {
                int step = g_SidebarSteps[id - IDC_OOB_SIDEBAR_BASE].stepId;
                if (step != g_CurrentStep)
                    NavigateToStep(step);
                break;
            }

            switch (id)
            {
                case IDC_OOB_BTN_PREV:
                    if (g_CurrentStep > STEP_WELCOME)
                        NavigateToStep(g_CurrentStep - 1);
                    break;

                case IDC_OOB_BTN_SKIP:
                    if (g_CurrentStep < STEP_READY)
                        NavigateToStep(g_CurrentStep + 1);
                    break;

                case IDC_OOB_BTN_NEXT:
                {
                    if (g_CurrentStep < STEP_READY)
                    {
                        NavigateToStep(g_CurrentStep + 1);
                    }
                    else
                    {
                        // Finish - save all and exit
                        SaveAllSettings();

                        MessageBoxW(hwnd, L"Welcome to ArnavOS 1.0.0!\n\nYour personalized experience is ready.",
                                    L"Setup Complete", MB_OK | MB_ICONINFORMATION);
                        DestroyWindow(hwnd);
                    }
                    break;
                }

                case IDC_OOB_THEME_DARK:
                case IDC_OOB_THEME_LIGHT:
                    // Radio buttons auto-handle, just refresh preview
                    for (int i = 0; i < g_StepCtrlCount; i++)
                        InvalidateRect(g_StepCtrls[i], NULL, TRUE);
                    break;

                case IDC_OOB_ACCENT_BLUE:
                case IDC_OOB_ACCENT_CYAN:
                case IDC_OOB_ACCENT_EMERALD:
                case IDC_OOB_ACCENT_VIOLET:
                    for (int i = 0; i < g_StepCtrlCount; i++)
                        InvalidateRect(g_StepCtrls[i], NULL, TRUE);
                    break;

                case IDC_OOB_TASKBAR_3PILL:
                case IDC_OOB_TASKBAR_COMPACT:
                case IDC_OOB_TASKBAR_CLASSIC:
                    // Enable/disable Win11 center checkbox
                    EnableWindow(GetDlgItem(g_hContent, IDC_OOB_WIN11_CENTER),
                                 (id == IDC_OOB_TASKBAR_3PILL || id == IDC_OOB_TASKBAR_COMPACT));
                    for (int i = 0; i < g_StepCtrlCount; i++)
                        InvalidateRect(g_StepCtrls[i], NULL, TRUE);
                    break;

                case IDC_OOB_WIN11_CENTER:
                    for (int i = 0; i < g_StepCtrlCount; i++)
                        InvalidateRect(g_StepCtrls[i], NULL, TRUE);
                    break;

                case IDC_OOB_AI_ENABLE:
                    EnableWindow(GetDlgItem(g_hContent, IDC_OOB_OLLAMA_LOCAL),
                                 (IsDlgButtonChecked(g_hContent, IDC_OOB_AI_ENABLE) == BST_CHECKED));
                    break;
            }
            break;
        }

        case WM_CTLCOLORSTATIC:
        {
            HDC hdc = (HDC)wParam;
            HWND ctrl = (HWND)lParam;

            // Check if it's our content area static text
            if (GetParent(ctrl) == g_hContent || GetParent(ctrl) == g_hSidebar)
            {
                SetBkMode(hdc, TRANSPARENT);
                BOOL dark = g_ThemeDark;
                if (GetParent(ctrl) == g_hSidebar) dark = TRUE;
                SetTextColor(hdc, dark ? RGB(0xF1, 0xF5, 0xF9) : RGB(0x0F, 0x17, 0x2A));
                return (LRESULT)(dark ? g_hBgBrushDark : g_hBgBrushLight);
            }
            return DefWindowProcW(hwnd, msg, wParam, lParam);
        }

        case WM_CTLCOLOREDIT:
        {
            HDC hdc = (HDC)wParam;
            SetBkMode(hdc, TRANSPARENT);
            SetTextColor(hdc, g_ThemeDark ? RGB(0xF1, 0xF5, 0xF9) : RGB(0x0F, 0x17, 0x2A));
            SetBkColor(hdc, g_ThemeDark ? RGB(0x14, 0x1A, 0x22) : RGB(0xFF, 0xFF, 0xFF));
            return (LRESULT)(g_ThemeDark ? g_hBgBrushDark : g_hBgBrushLight);
        }

        case WM_DESTROY:
            // Cleanup
            if (g_hFontTitle) DeleteObject(g_hFontTitle);
            if (g_hFontBody) DeleteObject(g_hFontBody);
            if (g_hFontSidebar) DeleteObject(g_hFontSidebar);
            if (g_hFontSidebarActive) DeleteObject(g_hFontSidebarActive);
            if (g_hBgBrushDark) DeleteObject(g_hBgBrushDark);
            if (g_hBgBrushLight) DeleteObject(g_hBgBrushLight);
            if (g_hBgBrushSidebar) DeleteObject(g_hBgBrushSidebar);
            if (g_hBgBrushContent) DeleteObject(g_hBgBrushContent);
            PostQuitMessage(0);
            break;

        default:
            return DefWindowProcW(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI wWinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPWSTR lpCmdLine, int nCmdShow)
{
    UNREFERENCED_PARAMETER(hPrevInstance);
    UNREFERENCED_PARAMETER(lpCmdLine);

    WNDCLASSW wc = {0};
    wc.lpfnWndProc = WndProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = CreateSolidBrush(RGB(0x0F, 0x17, 0x2A));
    wc.lpszClassName = L"ArnavOOBClass";
    wc.style = CS_HREDRAW | CS_VREDRAW;
    RegisterClassW(&wc);

    int w = 880;
    int h = 580;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = (GetSystemMetrics(SM_CYSCREEN) - h) / 2;

    g_hWnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"ArnavOOBClass", L"ArnavOS 1.0.0 Setup",
                             WS_POPUP | WS_CLIPCHILDREN,
                             x, y, w, h, NULL, NULL, hInstance, NULL);
    if (g_hWnd)
    {
        HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, h + 1, 16, 16);
        if (rgn) SetWindowRgn(g_hWnd, rgn, TRUE);
    }

    ShowWindow(g_hWnd, nCmdShow);
    UpdateWindow(g_hWnd);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0))
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return (int)msg.wParam;
}