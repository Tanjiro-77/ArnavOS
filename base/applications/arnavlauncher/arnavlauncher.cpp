/*
 * PROJECT:     ArnavLauncher (Windows 11 Start & Search Menu)
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     Windows 11-style Centered Start Menu, Pinned Grid & ArnavAI Search Hub
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <shellapi.h>

#define IDC_SEARCH_EDIT   101
#define IDC_APP_LIST      102
#define IDC_LAUNCH_BTN    103
#define IDC_AI_BTN        104
#define IDC_ALLAPPS_BTN   105
#define IDC_PWR_SLEEP     106
#define IDC_PWR_RESTART   107
#define IDC_PWR_SHUTDOWN  108
#define IDC_CLOSE_START   109
#define IDC_PIN_BASE      200
#define IDC_HOTKEY_SPOT   1

typedef LPCWSTR (*PFN_AIQUERY)(LPCWSTR lpPrompt);

typedef struct _APP_ENTRY
{
    LPCWSTR label;
    LPCWSTR exe;
    LPCWSTR args;
} APP_ENTRY;

static const APP_ENTRY g_Pins[12] = {
    { L"Files",       L"arnavfiles.exe",    NULL },
    { L"Settings",    L"arnavsettings.exe", NULL },
    { L"ArnavAI",     L"arnav_ai.exe",      NULL },
    { L"Terminal",    L"arnavterminal.exe", NULL },
    { L"ArnavNotes",  L"arnavnotes.exe",    NULL },
    { L"ArnavStore",  L"rapps.exe",         NULL },
    { L"ArnavCalc",   L"arnavcalc.exe",     NULL },
    { L"ArnavDoctor", L"arnavdoctor.exe",   NULL },
    { L"Monitor",     L"arnavmonitor.exe",  NULL },
    { L"Themes",      L"arnavtheme.exe",    NULL },
    { L"Snap Layout", L"arnavsnap.exe",     NULL },
    { L"Quick Ctrl",  L"arnavquick.exe",    NULL }
};

static const APP_ENTRY g_Apps[] = {
    { L"ArnavOS Settings",      L"arnavsettings.exe", NULL },
    { L"ArnavAI Copilot",       L"arnav_ai.exe",      NULL },
    { L"ArnavNotes (AI)",       L"arnavnotes.exe",    NULL },
    { L"ArnavMonitor",          L"arnavmonitor.exe",  NULL },
    { L"ArnavWidgets",          L"arnavwidgets.exe",  NULL },
    { L"ArnavDropzone",         L"arnavdropzone.exe", NULL },
    { L"ArnavStore (Apps)",     L"rapps.exe",         NULL },
    { L"ArnavFiles (Win11)",    L"arnavfiles.exe",    NULL },
    { L"ArnavTerminal (AI)",    L"arnavterminal.exe", NULL },
    { L"ArnavQuick Settings",   L"arnavquick.exe",    NULL },
    { L"ArnavClip (AI Clip)",   L"arnavclip.exe",     NULL },
    { L"ArnavNotify (Focus)",   L"arnavnotify.exe",   NULL },
    { L"ArnavSnap (Layouts)",   L"arnavsnap.exe",     NULL },
    { L"ArnavStudio (Code AI)", L"arnavstudio.exe",   NULL },
    { L"ArnavSearch (AI Find)", L"arnavsearch.exe",   NULL },
    { L"ArnavTheme Studio",     L"arnavtheme.exe",    NULL },
    { L"ArnavDoctor (AI Fix)",  L"arnavdoctor.exe",   NULL },
    { L"ArnavCalc (AI Math)",   L"arnavcalc.exe",     NULL },
    { L"ArnavSpaces (Desktops)",L"arnavspaces.exe",   NULL },
    { L"ArnavShot (Snip Tool)", L"arnavshot.exe",     NULL },
    { L"ArnavClock (Timer)",    L"arnavclock.exe",    NULL },
    { L"ArnavBackup (Snapshot)",L"arnavbackup.exe",   NULL },
    { L"File Explorer",         L"filebrowser.exe",   NULL },
    { L"Command Prompt (cmd)",  L"cmd.exe",           NULL },
    { L"Task Manager",          L"taskmgr.exe",       NULL },
    { L"Notepad",               L"notepad.exe",       NULL },
    { L"Paint",                 L"mspaint.exe",       NULL },
    { L"Classic Calculator",    L"calc.exe",          NULL },
    { L"Registry Editor",       L"regedit.exe",       NULL },
    { L"Network Connections",   L"control.exe",       L"ncpa.cpl" },
    { L"Display & Themes",      L"control.exe",       L"desk.cpl" },
    { L"Device Manager",        L"mmc.exe",           L"devmgmt.msc" }
};

static HWND g_hSearch = NULL;
static HWND g_hList = NULL;
static HFONT g_hFont = NULL;
static HFONT g_hBoldFont = NULL;
static HBRUSH g_hBgBrush = NULL;

static void PopulateList(LPCWSTR filter)
{
    SendMessageW(g_hList, LB_RESETCONTENT, 0, 0);
    WCHAR lowerFilter[128] = {0};
    if (filter)
    {
        lstrcpynW(lowerFilter, filter, _countof(lowerFilter));
        CharLowerW(lowerFilter);
    }

    for (int i = 0; i < (int)(sizeof(g_Apps) / sizeof(g_Apps[0])); ++i)
    {
        WCHAR lowerLabel[128];
        lstrcpynW(lowerLabel, g_Apps[i].label, _countof(lowerLabel));
        CharLowerW(lowerLabel);
        if (!lowerFilter[0] || wcsstr(lowerLabel, lowerFilter))
        {
            LRESULT idx = SendMessageW(g_hList, LB_ADDSTRING, 0, (LPARAM)g_Apps[i].label);
            SendMessageW(g_hList, LB_SETITEMDATA, idx, (LPARAM)i);
        }
    }
    if (SendMessageW(g_hList, LB_GETCOUNT, 0, 0) > 0)
        SendMessageW(g_hList, LB_SETCURSEL, 0, 0);
}

static void LaunchSelected(HWND hwnd)
{
    LRESULT sel = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
    if (sel == LB_ERR) return;
    int appIdx = (int)SendMessageW(g_hList, LB_GETITEMDATA, sel, 0);
    if (appIdx >= 0 && appIdx < (int)(sizeof(g_Apps) / sizeof(g_Apps[0])))
    {
        ShellExecuteW(hwnd, L"open", g_Apps[appIdx].exe, g_Apps[appIdx].args, NULL, SW_SHOWNORMAL);
        ShowWindow(hwnd, SW_HIDE);
    }
}

static void AskAiFromLauncher(HWND hwnd)
{
    WCHAR query[512];
    GetWindowTextW(g_hSearch, query, _countof(query));
    if (!query[0]) return;
    HMODULE hAi = LoadLibraryW(L"aiapi.dll");
    if (hAi)
    {
        PFN_AIQUERY pfn = (PFN_AIQUERY)GetProcAddress(hAi, "AiQuery");
        LPCWSTR ans = pfn ? pfn(query) : NULL;
        MessageBoxW(hwnd, ans ? ans : L"No response from ArnavAI.", L"ArnavOS Start Search AI", MB_OK | MB_ICONINFORMATION);
        FreeLibrary(hAi);
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            RegisterHotKey(hwnd, IDC_HOTKEY_SPOT, MOD_CONTROL | MOD_SHIFT, VK_SPACE);
            g_hFont = CreateFontW(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hBoldFont = CreateFontW(15, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                      DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                      CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hBgBrush = CreateSolidBrush(RGB(245, 247, 252));

            g_hSearch = CreateWindowExW(WS_EX_CLIENTEDGE, L"EDIT", L"",
                                        WS_CHILD | WS_VISIBLE | ES_AUTOHSCROLL,
                                        20, 18, 412, 30, hwnd, (HMENU)IDC_SEARCH_EDIT, NULL, NULL);
            SendMessageW(g_hSearch, 0x1501, TRUE, (LPARAM)L"Search for apps, settings, or ask ArnavAI...");

            HWND bAi = CreateWindowW(L"BUTTON", L"Ask AI", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                     440, 18, 96, 30, hwnd, (HMENU)IDC_AI_BTN, NULL, NULL);

            HWND hPinHdr = CreateWindowW(L"STATIC", L"Pinned", WS_CHILD | WS_VISIBLE,
                                         20, 58, 180, 22, hwnd, NULL, NULL, NULL);
            HWND bAll = CreateWindowW(L"BUTTON", L"All apps >", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                      446, 56, 90, 24, hwnd, (HMENU)IDC_ALLAPPS_BTN, NULL, NULL);

            for (int i = 0; i < 12; ++i)
            {
                int col = i % 4;
                int row = i / 4;
                HWND hp = CreateWindowW(L"BUTTON", g_Pins[i].label, WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        20 + col * 130, 86 + row * 46, 122, 38,
                                        hwnd, (HMENU)(INT_PTR)(IDC_PIN_BASE + i), NULL, NULL);
                SendMessageW(hp, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }

            HWND hRecHdr = CreateWindowW(L"STATIC", L"Recommended & All Apps", WS_CHILD | WS_VISIBLE,
                                         20, 230, 240, 22, hwnd, NULL, NULL, NULL);
            g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                      WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                      20, 256, 516, 166, hwnd, (HMENU)IDC_APP_LIST, NULL, NULL);

            HWND bLaunch = CreateWindowW(L"BUTTON", L"Open Selected", WS_CHILD | WS_VISIBLE | BS_DEFPUSHBUTTON,
                                         416, 428, 120, 26, hwnd, (HMENU)IDC_LAUNCH_BTN, NULL, NULL);

            HWND hUser = CreateWindowW(L"STATIC", L"Arnav Khari  |  ArnavOS", WS_CHILD | WS_VISIBLE,
                                       20, 474, 210, 24, hwnd, NULL, NULL, NULL);
            HWND bSleep = CreateWindowW(L"BUTTON", L"Sleep", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        278, 470, 66, 28, hwnd, (HMENU)IDC_PWR_SLEEP, NULL, NULL);
            HWND bRestart = CreateWindowW(L"BUTTON", L"Restart", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                          350, 470, 74, 28, hwnd, (HMENU)IDC_PWR_RESTART, NULL, NULL);
            HWND bShut = CreateWindowW(L"BUTTON", L"Shut down", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                       430, 470, 86, 28, hwnd, (HMENU)IDC_PWR_SHUTDOWN, NULL, NULL);
            HWND bClose = CreateWindowW(L"BUTTON", L"X", WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        520, 470, 24, 28, hwnd, (HMENU)IDC_CLOSE_START, NULL, NULL);

            HWND ctrls[] = { g_hSearch, bAi, bAll, g_hList, bLaunch, hUser, bSleep, bRestart, bShut, bClose };
            for (int i = 0; i < 10; ++i)
                SendMessageW(ctrls[i], WM_SETFONT, (WPARAM)g_hFont, TRUE);
            SendMessageW(hPinHdr, WM_SETFONT, (WPARAM)g_hBoldFont, TRUE);
            SendMessageW(hRecHdr, WM_SETFONT, (WPARAM)g_hBoldFont, TRUE);

            PopulateList(NULL);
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
            SetTextColor((HDC)wParam, RGB(24, 28, 36));
            return (LRESULT)g_hBgBrush;
        case WM_PAINT:
        {
            PAINTSTRUCT ps;
            HDC hdc = BeginPaint(hwnd, &ps);
            RECT rc;
            GetClientRect(hwnd, &rc);
            RECT rFooter = { 0, rc.bottom - 52, rc.right, rc.bottom };
            HBRUSH hFoot = CreateSolidBrush(RGB(233, 238, 246));
            FillRect(hdc, &rFooter, hFoot);
            DeleteObject(hFoot);
            HPEN hPen = CreatePen(PS_SOLID, 1, RGB(203, 213, 225));
            HPEN hOldPen = (HPEN)SelectObject(hdc, hPen);
            HBRUSH hOldBrush = (HBRUSH)SelectObject(hdc, GetStockObject(NULL_BRUSH));
            RoundRect(hdc, 0, 0, rc.right - 1, rc.bottom - 1, 16, 16);
            SelectObject(hdc, hOldBrush);
            SelectObject(hdc, hOldPen);
            DeleteObject(hPen);
            EndPaint(hwnd, &ps);
            break;
        }
        case WM_HOTKEY:
            if (wParam == IDC_HOTKEY_SPOT)
            {
                if (IsWindowVisible(hwnd))
                    ShowWindow(hwnd, SW_HIDE);
                else
                {
                    ShowWindow(hwnd, SW_SHOW);
                    SetForegroundWindow(hwnd);
                    SetFocus(g_hSearch);
                }
            }
            break;
        case WM_COMMAND:
        {
            WORD id = LOWORD(wParam);
            if (id == IDC_SEARCH_EDIT && HIWORD(wParam) == EN_CHANGE)
            {
                WCHAR q[128];
                GetWindowTextW(g_hSearch, q, _countof(q));
                PopulateList(q);
            }
            else if (id >= IDC_PIN_BASE && id < IDC_PIN_BASE + 12)
            {
                int idx = id - IDC_PIN_BASE;
                ShellExecuteW(hwnd, L"open", g_Pins[idx].exe, g_Pins[idx].args, NULL, SW_SHOWNORMAL);
                ShowWindow(hwnd, SW_HIDE);
            }
            else if (id == IDC_ALLAPPS_BTN)
            {
                SetWindowTextW(g_hSearch, L"");
                PopulateList(NULL);
                SetFocus(g_hList);
            }
            else if (id == IDC_LAUNCH_BTN ||
                     (id == IDC_APP_LIST && HIWORD(wParam) == LBN_DBLCLK))
            {
                LaunchSelected(hwnd);
            }
            else if (id == IDC_AI_BTN)
            {
                AskAiFromLauncher(hwnd);
            }
            else if (id == IDC_PWR_SLEEP)
            {
                ShellExecuteW(hwnd, L"open", L"rundll32.exe", L"powrprof.dll,SetSuspendState 0,1,0", NULL, SW_HIDE);
                ShowWindow(hwnd, SW_HIDE);
            }
            else if (id == IDC_PWR_RESTART)
            {
                ShellExecuteW(hwnd, L"open", L"shutdown.exe", L"/r /t 0", NULL, SW_HIDE);
            }
            else if (id == IDC_PWR_SHUTDOWN)
            {
                ShellExecuteW(hwnd, L"open", L"shutdown.exe", L"/s /t 0", NULL, SW_HIDE);
            }
            else if (id == IDC_CLOSE_START)
            {
                ShowWindow(hwnd, SW_HIDE);
            }
            break;
        }
        case WM_CLOSE:
            ShowWindow(hwnd, SW_HIDE);
            return 0;
        case WM_DESTROY:
            UnregisterHotKey(hwnd, IDC_HOTKEY_SPOT);
            if (g_hBgBrush) DeleteObject(g_hBgBrush);
            if (g_hFont) DeleteObject(g_hFont);
            if (g_hBoldFont) DeleteObject(g_hBoldFont);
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
    wc.hbrBackground = CreateSolidBrush(RGB(245, 247, 252));
    wc.lpszClassName = L"ArnavLauncherClass";
    RegisterClassW(&wc);

    int w = 556;
    int h = 514;
    int x = (GetSystemMetrics(SM_CXSCREEN) - w) / 2;
    int y = GetSystemMetrics(SM_CYSCREEN) - h - 76;
    if (y < 20) y = 20;

    HWND hwnd = CreateWindowExW(WS_EX_TOPMOST | WS_EX_TOOLWINDOW, L"ArnavLauncherClass", L"ArnavOS Start Menu",
                                WS_POPUP,
                                x, y, w, h, NULL, NULL, hInstance, NULL);
    if (hwnd)
    {
        HRGN rgn = CreateRoundRectRgn(0, 0, w + 1, h + 1, 16, 16);
        if (rgn) SetWindowRgn(hwnd, rgn, TRUE);
    }

    if (lpCmdLine && lpCmdLine[0])
        ShowWindow(hwnd, SW_HIDE);
    else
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
