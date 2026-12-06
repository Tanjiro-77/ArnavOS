/*
 * PROJECT:     ArnavSpaces
 * LICENSE:     LGPL-2.1-or-later (https://spdx.org/licenses/LGPL-2.1-or-later)
 * PURPOSE:     macOS Mission Control / Stage Manager + Windows 11 Virtual Desktops
 * COPYRIGHT:   Copyright 2026 Arnav Khari
 */

#include <windows.h>
#include <stdio.h>

#define IDC_WIN_LIST     101
#define IDC_WS_1         102
#define IDC_WS_2         103
#define IDC_WS_3         104
#define IDC_BTN_FOCUS    105
#define IDC_BTN_MOVEWS   106
#define IDC_BTN_EXPOSE   107
#define IDC_BTN_STAGE    108
#define IDC_BTN_REFRESH  109
#define IDC_LBL_WS       110

#define MAX_MANAGED_WINS 48

typedef struct _MANAGED_WIN
{
    HWND hwnd;
    int workspace;
    WCHAR title[96];
} MANAGED_WIN;

static MANAGED_WIN g_Wins[MAX_MANAGED_WINS];
static int g_Count = 0;
static int g_ActiveWs = 0;
static HWND g_Self = NULL;
static HWND g_hList = NULL;
static HWND g_hLbl = NULL;
static HFONT g_hFont = NULL;
static HFONT g_hTitleFont = NULL;

static int FindKnownWorkspace(HWND hwnd)
{
    for (int i = 0; i < g_Count; ++i)
    {
        if (g_Wins[i].hwnd == hwnd)
            return g_Wins[i].workspace;
    }
    return g_ActiveWs;
}

static BOOL CALLBACK EnumSpacesProc(HWND hwnd, LPARAM lParam)
{
    if (hwnd == g_Self) return TRUE;
    if (GetWindowLongW(hwnd, GWL_EXSTYLE) & WS_EX_TOOLWINDOW) return TRUE;
    WCHAR cls[48] = {0}, title[96] = {0};
    GetClassNameW(hwnd, cls, _countof(cls));
    if (wcscmp(cls, L"Shell_TrayWnd") == 0 || wcscmp(cls, L"Progman") == 0 || wcscmp(cls, L"WorkerW") == 0)
        return TRUE;
    if (GetWindowTextW(hwnd, title, _countof(title)) <= 0)
        return TRUE;
    if (!IsWindowVisible(hwnd))
    {
        BOOL knownHidden = FALSE;
        for (int i = 0; i < g_Count; ++i)
        {
            if (g_Wins[i].hwnd == hwnd && g_Wins[i].workspace != g_ActiveWs)
            {
                knownHidden = TRUE;
                break;
            }
        }
        if (!knownHidden) return TRUE;
    }
    MANAGED_WIN* temp = (MANAGED_WIN*)lParam;
    int* pIdx = (int*)GetWindowLongPtrW(g_Self, GWLP_USERDATA);
    if (pIdx && *pIdx < MAX_MANAGED_WINS)
    {
        temp[*pIdx].hwnd = hwnd;
        temp[*pIdx].workspace = FindKnownWorkspace(hwnd);
        lstrcpynW(temp[*pIdx].title, title, _countof(temp[*pIdx].title));
        (*pIdx)++;
    }
    return TRUE;
}

static void RefreshWindowList(void)
{
    MANAGED_WIN next[MAX_MANAGED_WINS];
    int nextCount = 0;
    SetWindowLongPtrW(g_Self, GWLP_USERDATA, (LONG_PTR)&nextCount);
    EnumWindows(EnumSpacesProc, (LPARAM)next);
    g_Count = nextCount;
    for (int i = 0; i < g_Count; ++i)
        g_Wins[i] = next[i];

    SendMessageW(g_hList, LB_RESETCONTENT, 0, 0);
    for (int i = 0; i < g_Count; ++i)
    {
        WCHAR line[128];
        _snwprintf(line, _countof(line) - 1, L"[Desktop %d] %s", g_Wins[i].workspace + 1, g_Wins[i].title);
        line[_countof(line) - 1] = L'\0';
        SendMessageW(g_hList, LB_ADDSTRING, 0, (LPARAM)line);
    }

    WCHAR hdr[96];
    _snwprintf(hdr, _countof(hdr) - 1,
               L"Active Virtual Desktop: Desktop %d  |  Managed Windows: %d", g_ActiveWs + 1, g_Count);
    hdr[_countof(hdr) - 1] = L'\0';
    SetWindowTextW(g_hLbl, hdr);
}

static void SwitchWorkspace(int ws)
{
    g_ActiveWs = ws;
    for (int i = 0; i < g_Count; ++i)
    {
        if (IsWindow(g_Wins[i].hwnd))
            ShowWindow(g_Wins[i].hwnd, (g_Wins[i].workspace == ws) ? SW_SHOW : SW_HIDE);
    }
    RefreshWindowList();
}

static void RunMissionControlExpose(void)
{
    RECT wa;
    HWND vis[16];
    int vCount = 0;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    for (int i = 0; i < g_Count && vCount < 16; ++i)
    {
        if (g_Wins[i].workspace == g_ActiveWs && IsWindow(g_Wins[i].hwnd))
            vis[vCount++] = g_Wins[i].hwnd;
    }
    if (vCount == 0) return;

    int cols = (vCount <= 1) ? 1 : ((vCount <= 4) ? 2 : 3);
    int rows = (vCount + cols - 1) / cols;
    int cw = (wa.right - wa.left) / cols;
    int ch = (wa.bottom - wa.top) / rows;
    for (int i = 0; i < vCount; ++i)
    {
        ShowWindow(vis[i], SW_RESTORE);
        SetWindowPos(vis[i], NULL, wa.left + (i % cols) * cw + 6, wa.top + (i / cols) * ch + 6,
                     cw - 12, ch - 12, SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

static void RunStageManager(void)
{
    LRESULT sel = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
    int targetIdx = (sel != LB_ERR) ? (int)sel : 0;
    if (targetIdx < 0 || targetIdx >= g_Count) return;

    RECT wa;
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &wa, 0);
    int W = wa.right - wa.left;
    int H = wa.bottom - wa.top;
    int stageW = (W * 74) / 100;

    for (int i = 0; i < g_Count; ++i)
    {
        if (g_Wins[i].workspace != g_ActiveWs || !IsWindow(g_Wins[i].hwnd))
            continue;
        if (i == targetIdx)
        {
            ShowWindow(g_Wins[i].hwnd, SW_RESTORE);
            SetWindowPos(g_Wins[i].hwnd, HWND_TOP, wa.left + (W - stageW) - 12, wa.top + 12,
                         stageW, H - 24, SWP_SHOWWINDOW);
        }
        else
        {
            ShowWindow(g_Wins[i].hwnd, SW_MINIMIZE);
        }
    }
}

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
        case WM_CREATE:
        {
            g_Self = hwnd;
            g_hTitleFont = CreateFontW(16, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE,
                                       DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                       CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");
            g_hFont = CreateFontW(13, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
                                  DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
                                  CLEARTYPE_QUALITY, DEFAULT_PITCH | FF_SWISS, L"Segoe UI");

            g_hLbl = CreateWindowW(L"STATIC", L"", WS_CHILD | WS_VISIBLE,
                                   14, 12, 540, 22, hwnd, (HMENU)IDC_LBL_WS, NULL, NULL);
            SendMessageW(g_hLbl, WM_SETFONT, (WPARAM)g_hTitleFont, TRUE);

            LPCWSTR wsNames[3] = { L"Desktop 1 (Main)", L"Desktop 2 (Code)", L"Desktop 3 (AI)" };
            for (int i = 0; i < 3; ++i)
            {
                HWND bw = CreateWindowW(L"BUTTON", wsNames[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        14 + i * 182, 40, 174, 32,
                                        hwnd, (HMENU)(INT_PTR)(IDC_WS_1 + i), NULL, NULL);
                SendMessageW(bw, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }

            g_hList = CreateWindowExW(WS_EX_CLIENTEDGE, L"LISTBOX", NULL,
                                      WS_CHILD | WS_VISIBLE | WS_VSCROLL | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT,
                                      14, 82, 540, 200, hwnd, (HMENU)IDC_WIN_LIST, NULL, NULL);
            SendMessageW(g_hList, WM_SETFONT, (WPARAM)g_hFont, TRUE);

            LPCWSTR actNames[5] = { L"Switch / Focus", L"Move to Next Desktop", L"Mission Control", L"Stage Manager", L"Refresh" };
            for (int i = 0; i < 5; ++i)
            {
                HWND ba = CreateWindowW(L"BUTTON", actNames[i], WS_CHILD | WS_VISIBLE | BS_PUSHBUTTON,
                                        14 + i * 109, 290, 102, 30,
                                        hwnd, (HMENU)(INT_PTR)(IDC_BTN_FOCUS + i), NULL, NULL);
                SendMessageW(ba, WM_SETFONT, (WPARAM)g_hFont, TRUE);
            }
            RefreshWindowList();
            break;
        }
        case WM_COMMAND:
        {
            WORD id = LOWORD(wParam);
            LRESULT sel = SendMessageW(g_hList, LB_GETCURSEL, 0, 0);
            if (id >= IDC_WS_1 && id <= IDC_WS_3)
            {
                SwitchWorkspace(id - IDC_WS_1);
            }
            else if ((id == IDC_BTN_FOCUS || (id == IDC_WIN_LIST && HIWORD(wParam) == LBN_DBLCLK)) && sel != LB_ERR && sel < g_Count)
            {
                if (g_Wins[sel].workspace != g_ActiveWs)
                    SwitchWorkspace(g_Wins[sel].workspace);
                ShowWindow(g_Wins[sel].hwnd, SW_RESTORE);
                SetForegroundWindow(g_Wins[sel].hwnd);
            }
            else if (id == IDC_BTN_MOVEWS && sel != LB_ERR && sel < g_Count)
            {
                g_Wins[sel].workspace = (g_Wins[sel].workspace + 1) % 3;
                ShowWindow(g_Wins[sel].hwnd, (g_Wins[sel].workspace == g_ActiveWs) ? SW_SHOW : SW_HIDE);
                RefreshWindowList();
            }
            else if (id == IDC_BTN_EXPOSE)
            {
                RunMissionControlExpose();
            }
            else if (id == IDC_BTN_STAGE)
            {
                RunStageManager();
            }
            else if (id == IDC_BTN_REFRESH)
            {
                RefreshWindowList();
            }
            break;
        }
        case WM_DESTROY:
            for (int i = 0; i < g_Count; ++i)
            {
                if (IsWindow(g_Wins[i].hwnd))
                    ShowWindow(g_Wins[i].hwnd, SW_SHOW);
            }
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
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ArnavSpacesClass";
    RegisterClassW(&wc);

    HWND hwnd = CreateWindowExW(WS_EX_TOOLWINDOW, L"ArnavSpacesClass",
                                L"ArnavSpaces - Mission Control & Virtual Desktops",
                                WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
                                120, 100, 582, 366, NULL, NULL, hInstance, NULL);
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
